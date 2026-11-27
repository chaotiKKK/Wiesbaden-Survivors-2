# Firewall negative-control experiment for the LAN host.
#
# Run elevated.  The script:
#   1. saves the current Windows Firewall logging settings;
#   2. enables allowed/dropped logging to Build\pfirewall_probe.log;
#   3. disables (does not delete) the WS2 LAN inbound rules;
#   4. probes 192.168.1.100:7777/7778 from this machine and, when available,
#      from the other local interface address;
#   5. re-enables the rules and repeats the probe;
#   6. parses the firewall log for matching entries;
#   7. always re-enables the rules and restores the original logging settings.
#
# The probe is a local listener plus a local sender.  If Windows does not apply
# inbound filtering to this path, the probe succeeds with the rules disabled;
# that is reported as same-machine bypass, not as external-origin proof.

param(
    [string]$HostIp = "192.168.1.100",
    [string]$PythonExe = "C:\Python314\python.exe",
    [string]$ExtraSourceIp = "192.168.0.10",
    [double]$TimeoutSeconds = 1.5
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$Build = Join-Path $Root "Build"
New-Item -ItemType Directory -Force -Path $Build | Out-Null

$ProbeScript = Join-Path $Root "Tools\lan_firewall_probe.py"
$OriginalPath = Join-Path $Build "firewall_logging_original.json"
$OriginalCsv = Join-Path $Build "firewall_logging_original.csv"
$LogPath = Join-Path $Build "pfirewall_probe.log"
$RestoredPath = Join-Path $Build "firewall_logging_restored.json"
$DisabledPath = Join-Path $Build "firewall_probe_disabled.json"
$EnabledPath = Join-Path $Build "firewall_probe_enabled.json"
$LogJsonPath = Join-Path $Build "firewall_probe_log.json"
$RuleNames = @(
    "WS2 LAN UDP 7777",
    "WS2 LAN TCP 7777",
    "WS2 LAN UDP 7778 (resilience proxy)"
)
# The probe itself is Python, and this machine has pre-existing inbound
# "Python" allow rules.  Disable them during the negative phase so an ALLOW
# entry can only come from the WS2 rules or from a local-bypass path.
$PythonRuleName = "Python"

function Test-Administrator {
    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    $principal = New-Object Security.Principal.WindowsPrincipal($identity)
    return $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

if (-not (Test-Administrator)) {
    throw "This experiment must run elevated."
}
if (-not (Test-Path -LiteralPath $PythonExe -PathType Leaf)) {
    throw "Python executable not found: $PythonExe"
}
if (-not (Test-Path -LiteralPath $ProbeScript -PathType Leaf)) {
    throw "Probe script not found: $ProbeScript"
}

$original = @(Get-NetFirewallProfile | Select-Object Name, Enabled, LogAllowed, LogBlocked, LogFileName)
$original | ConvertTo-Json -Depth 4 | Set-Content -Path $OriginalPath -Encoding UTF8
$original | Export-Csv -NoTypeInformation -Path $OriginalCsv -Encoding UTF8
Write-Host "ORIGINAL_LOGGING=$OriginalPath"
Write-Host "ORIGINAL_PROFILES=$($original | ConvertTo-Json -Compress -Depth 4)"

$probeArgs = @(
    $ProbeScript,
    "--host", $HostIp,
    "--ports", "7777,7778",
    "--protocol", "both",
    "--timeout", "$TimeoutSeconds",
    "--json"
)
if ($ExtraSourceIp) {
    $probeArgs += @("--source-ips", $ExtraSourceIp)
}

try {
    Set-NetFirewallProfile -Profile Domain, Private, Public -LogAllowed True -LogBlocked True -LogFileName $LogPath
    Start-Sleep -Milliseconds 500
    Write-Host "LOGGING_ENABLED=True path=$LogPath"

    # Start from a known enabled state, then disable the project rules and the
    # pre-existing Python app rules that could otherwise allow the probe.
    Enable-NetFirewallRule -DisplayName $RuleNames
    Enable-NetFirewallRule -DisplayName $PythonRuleName -ErrorAction SilentlyContinue
    Write-Host "RULES_BEFORE_DISABLE:"
    @($RuleNames + $PythonRuleName) | ForEach-Object { Get-NetFirewallRule -DisplayName $_ -ErrorAction SilentlyContinue } | Select-Object DisplayName, Enabled | Format-Table -AutoSize | Out-String | Write-Host
    Disable-NetFirewallRule -DisplayName $RuleNames
    Disable-NetFirewallRule -DisplayName $PythonRuleName -ErrorAction SilentlyContinue
    Write-Host "RULES_DISABLED:"
    @($RuleNames + $PythonRuleName) | ForEach-Object { Get-NetFirewallRule -DisplayName $_ -ErrorAction SilentlyContinue } | Select-Object DisplayName, Enabled | Format-Table -AutoSize | Out-String | Write-Host

    $disabledText = (& $PythonExe @probeArgs | Out-String)
    Set-Content -Path $DisabledPath -Value $disabledText -Encoding UTF8
    Write-Host "PROBE_DISABLED_FILE=$DisabledPath"
    try {
        $disabled = $disabledText | ConvertFrom-Json
        foreach ($item in @($disabled.results)) {
            Write-Host ("PROBE_DISABLED {0} {1}:{2} source={3} ok={4} error={5}" -f `
                $item.protocol, $item.host, $item.port, $item.sourceIp, $item.ok, $item.error)
        }
    } catch {
        Write-Host "PROBE_DISABLED_JSON_PARSE_FAILED=$($_.Exception.Message)"
    }

    Enable-NetFirewallRule -DisplayName $RuleNames
    Enable-NetFirewallRule -DisplayName $PythonRuleName -ErrorAction SilentlyContinue
    Write-Host "RULES_ENABLED:"
    @($RuleNames + $PythonRuleName) | ForEach-Object { Get-NetFirewallRule -DisplayName $_ -ErrorAction SilentlyContinue } | Select-Object DisplayName, Enabled | Format-Table -AutoSize | Out-String | Write-Host

    $enabledText = (& $PythonExe @probeArgs | Out-String)
    Set-Content -Path $EnabledPath -Value $enabledText -Encoding UTF8
    Write-Host "PROBE_ENABLED_FILE=$EnabledPath"
    try {
        $enabled = $enabledText | ConvertFrom-Json
        foreach ($item in @($enabled.results)) {
            Write-Host ("PROBE_ENABLED {0} {1}:{2} source={3} ok={4} error={5}" -f `
                $item.protocol, $item.host, $item.port, $item.sourceIp, $item.ok, $item.error)
        }
    } catch {
        Write-Host "PROBE_ENABLED_JSON_PARSE_FAILED=$($_.Exception.Message)"
    }

    Start-Sleep -Milliseconds 1000
    # The raw log is owned by the elevated process; keep a readable copy in the
    # project tree for the evidence record.
    Get-Content -LiteralPath $LogPath -ErrorAction SilentlyContinue |
        Set-Content -Path (Join-Path $Build "pfirewall_probe_lines.log") -Encoding UTF8
    $logText = (& $PythonExe $ProbeScript "--host" $HostIp "--ports" "7777,7778" "--log-file" $LogPath "--json" | Out-String)
    Set-Content -Path $LogJsonPath -Value $logText -Encoding UTF8
    Write-Host "FIREWALL_LOG=$LogPath"
    Write-Host "FIREWALL_LOG_JSON=$LogJsonPath"
    try {
        $log = $logText | ConvertFrom-Json
        Write-Host ("FIREWALL_LOG_MATCHES entries={0} summary={1}" -f $log.entries.Count, ($log.summary | ConvertTo-Json -Compress))
        foreach ($entry in @($log.entries)) {
            Write-Host ("FIREWALL_LOG_LINE {0}" -f $entry.raw)
        }
    } catch {
        Write-Host "FIREWALL_LOG_JSON_PARSE_FAILED=$($_.Exception.Message)"
    }

    Write-Host "EXPERIMENT_OK"
}
finally {
    # Never leave the project rules or the pre-existing Python rules disabled.
    Enable-NetFirewallRule -DisplayName $RuleNames -ErrorAction SilentlyContinue
    Enable-NetFirewallRule -DisplayName $PythonRuleName -ErrorAction SilentlyContinue
    $afterRules = @(Get-NetFirewallRule -DisplayName $RuleNames | Select-Object DisplayName, Enabled)
    Write-Host "RULES_AFTER_FINALLY:"
    $afterRules | Format-Table -AutoSize | Out-String | Write-Host

    # Restore the exact logging settings captured at the start.
    # Import-Csv gives one string-valued object per profile.  ConvertFrom-Json
    # on a top-level array is collapsed to one object with array properties by
    # Windows PowerShell 5.1, which cannot be passed back as LogFileName.
    $restored = @(Import-Csv -Path $OriginalCsv)
    foreach ($profile in $restored) {
        # Set-NetFirewallProfile expects the GpoBoolean strings "True"/"False",
        # not a PowerShell [bool]. Passing [bool] throws a conversion error and
        # would leave logging enabled.
        $logAllowed = if ($profile.LogAllowed -eq "True") { "True" } else { "False" }
        $logBlocked = if ($profile.LogBlocked -eq "True") { "True" } else { "False" }
        Set-NetFirewallProfile -Profile $profile.Name `
            -LogAllowed $logAllowed `
            -LogBlocked $logBlocked `
            -LogFileName $profile.LogFileName
    }
    $now = @(Get-NetFirewallProfile | Select-Object Name, Enabled, LogAllowed, LogBlocked, LogFileName)
    $now | ConvertTo-Json -Depth 4 | Set-Content -Path $RestoredPath -Encoding UTF8
    Write-Host "RESTORED_LOGGING=$RestoredPath"
    Write-Host "RESTORED_PROFILES=$($now | ConvertTo-Json -Compress -Depth 4)"
}
