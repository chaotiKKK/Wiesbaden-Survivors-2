# Wiesbaden Survivors 2 LAN firewall helper.
#
# Runs from the extracted runtime folder (the folder that contains
# WiesbadenSurvivors2.exe). It finds the real Shipping process and creates
# inbound rules for the game and the LAN discovery broadcast:
#
#   UDP 7777  game traffic
#   TCP 7777  game traffic (fallback / diagnostics)
#   UDP 7779  LAN discovery (WS2_DISCOVER_V1 broadcast)
#
# Usage:
#   powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Setup.ps1
#   powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Setup.ps1 -CheckOnly -LanIp 192.168.1.100
#   powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Setup.ps1 -PublicLan -LanIp 192.168.1.100
#
# The normal run requests administrator rights through UAC.

[CmdletBinding()]
param(
    [switch]$CheckOnly,
    [switch]$PublicLan,
    [string]$ExePath = "",
    [string]$LanIp = "",
    [int]$GamePort = 7777,
    [int]$DiscoveryPort = 7779
)

$ErrorActionPreference = "Stop"
$Root = $PSScriptRoot
if ($LanIp) {
    $parsedIp = $null
    if (-not [Net.IPAddress]::TryParse($LanIp, [ref]$parsedIp) -or
            $parsedIp.AddressFamily -ne [Net.Sockets.AddressFamily]::InterNetwork -or
            $parsedIp.ToString() -ne $LanIp) {
        Write-Host "WS2_LAN_SETUP_FAILED: -LanIp must be a local IPv4 address."
        exit 1
    }
}

function Find-GameExe {
    $candidates = @(
        (Join-Path $Root "Windows\WiesbadenSurvivors2\Binaries\Win64\WiesbadenSurvivors2-Win64-Shipping.exe"),
        (Join-Path $Root "Windows\WiesbadenSurvivors2.exe"),
        (Join-Path $Root "WiesbadenSurvivors2.exe")
    )
    foreach ($candidate in $candidates) {
        if (Test-Path -LiteralPath $candidate) {
            return $candidate
        }
    }
    return ""
}

function Test-Administrator {
    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    $principal = New-Object Security.Principal.WindowsPrincipal($identity)
    return $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

function Get-LanProfile {
    if ($LanIp) {
        $interface = Get-NetIPAddress -IPAddress $LanIp -AddressFamily IPv4 -ErrorAction SilentlyContinue |
            Select-Object -First 1
        if ($interface) {
            return Get-NetConnectionProfile -InterfaceIndex $interface.InterfaceIndex -ErrorAction SilentlyContinue
        }
        return $null
    }

    $route = Get-NetRoute -DestinationPrefix "0.0.0.0/0" -ErrorAction SilentlyContinue |
        Sort-Object { $_.RouteMetric + $_.InterfaceMetric } | Select-Object -First 1
    if ($route) {
        $profile = Get-NetConnectionProfile -InterfaceIndex $route.InterfaceIndex -ErrorAction SilentlyContinue
        if ($profile) {
            return $profile
        }
    }

    $local = @(Get-NetConnectionProfile -ErrorAction SilentlyContinue |
        Where-Object { $_.IPv4Connectivity -in @("LocalNetwork", "Subnet", "Internet") })
    if ($local.Count -eq 1) {
        return $local[0]
    }
    return $null
}

function Test-RuleProfile {
    param($Rule, [string]$Profile)
    $profiles = "$($Rule.Profile)" -split ",\s*"
    return ($Profile -in $profiles -or "Any" -in $profiles)
}

function Test-RulePort {
    param($Filter, $Spec, [switch]$Broad)
    if ("$($Filter.Protocol)" -notin @($Spec.Protocol, $Spec.ProtocolNumber)) {
        if (-not $Broad -or "$($Filter.Protocol)" -notin @("Any", "256")) {
            return $false
        }
    }
    if (-not $Broad) {
        return @($Filter.LocalPort).Count -eq 1 -and "$($Filter.LocalPort)" -eq "$($Spec.Port)"
    }
    foreach ($port in @($Filter.LocalPort)) {
        if ($port -eq "Any" -or $port -eq "$($Spec.Port)") {
            return $true
        }
        if ($port -match '^(\d+)-(\d+)$' -and [int]$Matches[1] -le $Spec.Port -and $Spec.Port -le [int]$Matches[2]) {
            return $true
        }
    }
    return $false
}

function Test-ExpectedRule {
    param($Spec, [string]$Profile)
    $rulesByName = Get-NetFirewallRule -PolicyStore ActiveStore -DisplayName $Spec.Name -ErrorAction SilentlyContinue
    foreach ($rule in @($rulesByName | Where-Object {
        $_.Enabled -eq "True" -and $_.Direction -eq "Inbound" -and $_.Action -eq "Allow"
    })) {
        $application = $rule | Get-NetFirewallApplicationFilter
        $ports = $rule | Get-NetFirewallPortFilter
        $address = $rule | Get-NetFirewallAddressFilter
        $interfaceMatches = $true
        if ($PublicLan) {
            $interface = $rule | Get-NetFirewallInterfaceFilter
            $interfaceMatches = @($interface.InterfaceAlias).Count -eq 1 -and
                "$($interface.InterfaceAlias)" -ieq "$($PublicInterface.InterfaceAlias)" -and
                @($address.LocalAddress).Count -eq 1 -and "$($address.LocalAddress)" -eq $LanIp -and
                "$($rule.Profile)" -eq "Public"
        }
        if ($application.Program -ieq $ExePath -and (Test-RulePort $ports $Spec) -and
                @($address.RemoteAddress).Count -eq 1 -and "$($address.RemoteAddress)" -eq "LocalSubnet" -and
                (Test-RuleProfile $rule $Profile) -and $interfaceMatches) {
            return $true
        }
    }
    return $false
}

if (-not $ExePath) {
    $ExePath = Find-GameExe
}
if (-not (Test-Path -LiteralPath $ExePath)) {
    Write-Host "WS2_LAN_SETUP_FAILED: game executable not found."
    Write-Host "Run this script from the extracted folder that contains WiesbadenSurvivors2.exe."
    Write-Host "Expected one of:"
    Write-Host "  $Root\Windows\WiesbadenSurvivors2\Binaries\Win64\WiesbadenSurvivors2-Win64-Shipping.exe"
    Write-Host "  $Root\Windows\WiesbadenSurvivors2.exe"
    exit 1
}
$ExePath = (Resolve-Path -LiteralPath $ExePath).Path
if ((Split-Path -Leaf $ExePath) -ieq "WiesbadenSurvivors2.exe") {
    $shipping = Join-Path (Split-Path -Parent $ExePath) "WiesbadenSurvivors2\Binaries\Win64\WiesbadenSurvivors2-Win64-Shipping.exe"
    if (Test-Path -LiteralPath $shipping -PathType Leaf) {
        $ExePath = (Resolve-Path -LiteralPath $shipping).Path
    }
}

$RuleProfiles = @("Private", "Domain")
$RuleSuffix = ""
$PublicInterface = $null
if ($PublicLan) {
    if (-not $LanIp -or (Split-Path -Leaf $ExePath) -ine "WiesbadenSurvivors2-Win64-Shipping.exe") {
        Write-Host "WS2_LAN_SETUP_FAILED: -PublicLan requires the local IPv4 and the Shipping executable."
        exit 1
    }
    $PublicInterface = Get-LanProfile
    if (-not $PublicInterface -or "$($PublicInterface.NetworkCategory)" -ne "Public") {
        Write-Host "WS2_LAN_SETUP_FAILED: -LanIp must identify a connected interface with the Public profile."
        exit 1
    }
    $RuleProfiles = @("Public")
    $RuleSuffix = " (public LAN)"
}

$rules = @(
    [pscustomobject]@{ Name = "WS2 LAN UDP $GamePort$RuleSuffix"; Protocol = "UDP"; ProtocolNumber = "17"; Port = $GamePort },
    [pscustomobject]@{ Name = "WS2 LAN TCP $GamePort$RuleSuffix"; Protocol = "TCP"; ProtocolNumber = "6"; Port = $GamePort },
    [pscustomobject]@{ Name = "WS2 LAN UDP $DiscoveryPort (discovery)$RuleSuffix"; Protocol = "UDP"; ProtocolNumber = "17"; Port = $DiscoveryPort }
)

Write-Host "WS2_LAN_SETUP_TARGET=$ExePath"
Write-Host "WS2_LAN_PORTS=UDP/TCP $GamePort, UDP $DiscoveryPort"
Write-Host ""
Write-Host "SmartScreen (first launch of an unsigned build):"
Write-Host "  1. Windows may show 'Windows protected your PC'."
Write-Host "  2. Click 'More info'."
Write-Host "  3. Click 'Run anyway'."
Write-Host ""

if ($CheckOnly) {
    $profile = Get-LanProfile
    if (-not $profile) {
        Write-Host "FIREWALL_CHECK_UNRESOLVED: Pass -LanIp with the IPv4 address of the LAN interface."
        exit 1
    }
    $firewallProfile = "$($profile.NetworkCategory)" -replace "^DomainAuthenticated$", "Domain"
    Write-Host "FIREWALL_CHECK_PROFILE interface=$($profile.InterfaceAlias) profile=$firewallProfile"
    if ($firewallProfile -notin $RuleProfiles) {
        Write-Host "FIREWALL_CHECK_INACTIVE_PROFILE: WS2 rules apply to Private and Domain networks."
        exit 1
    }

    $applicationFilters = @(Get-NetFirewallApplicationFilter -PolicyStore ActiveStore |
        Where-Object { $_.Program -ieq $ExePath })
    $blocks = @()
    if ($applicationFilters.Count) {
        $blocks = @($applicationFilters | Get-NetFirewallRule -ErrorAction SilentlyContinue |
            Where-Object {
                $_.Enabled -eq "True" -and $_.Direction -eq "Inbound" -and $_.Action -eq "Block" -and
                    (Test-RuleProfile $_ $firewallProfile)
            })
    }
    $missing = 0
    foreach ($spec in $rules) {
        $blocked = $blocks | Where-Object { Test-RulePort ($_ | Get-NetFirewallPortFilter) $spec -Broad } |
            Select-Object -First 1
        if ($blocked) {
            Write-Host "BLOCKED $($spec.Name) by $($blocked.DisplayName)"
            $missing++
        } elseif (Test-ExpectedRule $spec $firewallProfile) {
            Write-Host "FOUND   $($spec.Name)"
        } else {
            Write-Host "MISSING $($spec.Name) for this Shipping executable and active profile"
            $missing++
        }
    }
    if ($missing -eq 0) {
        Write-Host "FIREWALL_CHECK_OK"
        exit 0
    }
    Write-Host "FIREWALL_CHECK_MISSING count=$missing"
    exit 1
}

if (-not (Test-Administrator)) {
    $argLine = '-NoProfile -ExecutionPolicy Bypass -File "{0}" -ExePath "{1}" -GamePort {2} -DiscoveryPort {3}' -f `
        $PSCommandPath, $ExePath, $GamePort, $DiscoveryPort
    if ($LanIp) {
        $argLine += ' -LanIp "{0}"' -f $LanIp
    }
    if ($PublicLan) {
        $argLine += ' -PublicLan'
    }
    Write-Host "Requesting administrator rights for the firewall change..."
    $elevated = Start-Process -FilePath "powershell.exe" -Verb RunAs -ArgumentList $argLine -WindowStyle Hidden -Wait -PassThru
    if ($elevated.ExitCode -eq 0) {
        Write-Host "WS2_LAN_SETUP_OK"
    }
    exit $elevated.ExitCode
}

foreach ($rule in $rules) {
    if (@($RuleProfiles | Where-Object { -not (Test-ExpectedRule $rule $_) }).Count -eq 0) {
        continue
    }
    foreach ($existing in @(Get-NetFirewallRule -PolicyStore PersistentStore -DisplayName $rule.Name -ErrorAction SilentlyContinue)) {
        if (($existing | Get-NetFirewallApplicationFilter).Program -ieq $ExePath) {
            Remove-NetFirewallRule -InputObject $existing
        }
    }
    $scope = @{}
    if ($PublicLan) {
        $scope.InterfaceAlias = $PublicInterface.InterfaceAlias
        $scope.LocalAddress = $LanIp
    }
    New-NetFirewallRule `
        -DisplayName $rule.Name `
        -Description "Wiesbaden Survivors 2 LAN co-op ($($rule.Protocol) $($rule.Port))" `
        -Direction Inbound `
        -Action Allow `
        -Protocol $rule.Protocol `
        -LocalPort $rule.Port `
        -Program $ExePath `
        -Profile $RuleProfiles `
        -RemoteAddress LocalSubnet `
        -EdgeTraversalPolicy Block @scope | Out-Null
}

$missing = 0
foreach ($rule in $rules) {
    if (@($RuleProfiles | Where-Object { -not (Test-ExpectedRule $rule $_) }).Count -eq 0) {
        Write-Host "FOUND   $($rule.Name)"
    } else {
        Write-Host "MISSING $($rule.Name)"
        $missing++
    }
}
if ($missing -ne 0) {
    Write-Host "WS2_LAN_SETUP_FAILED: $missing rule(s) missing after update."
    exit 1
}
Write-Host "WS2_LAN_SETUP_OK"
Write-Host "Start the game, choose LAN HOSTEN, and share the shown IPv4 address."
exit 0
