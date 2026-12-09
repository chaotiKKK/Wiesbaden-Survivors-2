# Run after a reboot, when the zombie Unreal processes are gone.
#
# Steps, each with its own log and a PASS/FAIL line:
#   1. build   WiesbadenSurvivors2Editor Win64 Development (needed for the tests)
#   2. sim     Tools/update_cycle_sim.py, 1.1.5 -> 1.1.6 against the packaged build
#   3. tests   Automation RunTests WS2.Update
#
# Without -Now it only checks the inputs. The logon task passes -Now.

param([switch]$Now)

$ErrorActionPreference = 'Stop'

$root    = 'C:\Users\HP\.codex\worktrees\ws2-gemeinsame-version\WiesbadenSurvivors2'
$engine  = 'D:\Epic-Unreal\UE_5.9'
$build   = Join-Path $engine 'Engine\Build\BatchFiles\Build.bat'
$editor  = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = Join-Path $root 'WiesbadenSurvivors2.uproject'
$install = 'D:\WS2-1.1.6-Build2\Release-1.1.6\Windows'
$apk     = 'D:\WS2-Android-1.1.6\WiesbadenSurvivors2-Android-arm64.apk'
$work    = 'D:\WS2-Update-Sim'
$state   = Join-Path $work 'update-report.json'
$outRoot = 'D:\WS2-PostReboot'

$missing = @()
foreach ($path in @($root, $build, $editor, $project, $install, $apk)) {
    if (-not (Test-Path $path)) { $missing += $path }
}
if ($missing.Count -gt 0) {
    Write-Host ('MISSING: ' + ($missing -join '; '))
    exit 2
}
if (-not $Now) {
    Write-Host 'PRECHECK_OK'
    exit 0
}

# Let the desktop settle before the editor starts.
Start-Sleep -Seconds 20

$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$out = Join-Path $outRoot $stamp
New-Item -ItemType Directory -Force -Path $out | Out-Null
$summary = Join-Path $out 'SUMMARY.txt'
$json = Join-Path $out 'summary.json'
$status = Join-Path $out 'STATUS.txt'
$steps = New-Object System.Collections.ArrayList
$tests = New-Object System.Collections.ArrayList
$started = Get-Date

function Write-Status([string]$text) {
    "$(Get-Date -Format 'HH:mm:ss') $text" | Out-File -FilePath $status -Append -Encoding ascii
}

function Add-Step([string]$name, [bool]$ok, [string]$detail) {
    [void]$steps.Add([pscustomobject]@{ step = $name; ok = $ok; detail = $detail })
    $line = ('{0} {1} {2}' -f $(if ($ok) { 'PASS' } else { 'FAIL' }), $name, $detail)
    $line | Out-File -FilePath $summary -Append -Encoding ascii
    Write-Status $line
}

function Invoke-Step([string]$name, [string]$body, [int]$timeoutSec) {
    $script = Join-Path $out ($name + '.cmd')
    $stdout = Join-Path $out ($name + '.out.log')
    $stderr = Join-Path $out ($name + '.err.log')
    $body | Out-File -FilePath $script -Encoding ascii
    Write-Status "run $name (timeout ${timeoutSec}s)"
    $proc = Start-Process -FilePath 'cmd.exe' -ArgumentList '/c', $script `
        -RedirectStandardOutput $stdout -RedirectStandardError $stderr -PassThru -NoNewWindow
    if (-not $proc.WaitForExit($timeoutSec * 1000)) {
        & taskkill.exe /F /T /PID $proc.Id 2>$null | Out-Null
        Write-Status "timeout $name"
        return @{ code = 124; stdout = $stdout; stderr = $stderr }
    }
    # Start-Process -PassThru can leave ExitCode empty. The command files also
    # echo <STEP>_EXITCODE=, so the log line is the primary source.
    $code = $null
    try { $proc.WaitForExit(); $proc.Refresh(); $code = $proc.ExitCode } catch { $code = $null }
    return @{ code = $code; stdout = $stdout; stderr = $stderr }
}

function Get-LogExitCode([object[]]$lines) {
    foreach ($line in $lines) {
        if ($line -match '^(?:BUILD|SIM|TEST)_EXITCODE=(?<code>-?\d+)\s*$') { return [int]$Matches['code'] }
    }
    return $null
}

function Read-Log([string]$path) {
    if (-not (Test-Path $path)) { return @() }
    return @(Get-Content -Path $path -ErrorAction SilentlyContinue)
}

try {
    Write-Status "post-reboot verification started, boot $((Get-CimInstance Win32_OperatingSystem).LastBootUpTime)"

    # 1. Editor build: the WS2.Update tests need the hardened WS2Core code.
    $buildBody = @"
@echo off
cd /d "$root"
call "$build" WiesbadenSurvivors2Editor Win64 Development -Project="$project" -WaitMutex
echo BUILD_EXITCODE=%ERRORLEVEL%
exit /b %ERRORLEVEL%
"@
    $r = Invoke-Step 'build' $buildBody 3600
    $buildLines = Read-Log $r.stdout
    $buildCode = Get-LogExitCode $buildLines
    if ($null -eq $buildCode) { $buildCode = $r.code }
    $buildOk = ($buildCode -eq 0) -and ($buildLines -match 'Result: Succeeded')
    $buildTail = ($buildLines | Select-Object -Last 3) -join ' | '
    Add-Step 'build' $buildOk ("exit ${buildCode}: $buildTail")

    # 2. Simulated update 1.1.5 -> 1.1.6 with the real packaged binary.
    $simBody = @"
@echo off
cd /d "$root"
set PYTHONIOENCODING=utf-8
py -3 Tools\update_cycle_sim.py --install "$install" --apk "$apk" --work "$work" --from 1.1.5 --to 1.1.6
echo SIM_EXITCODE=%ERRORLEVEL%
exit /b %ERRORLEVEL%
"@
    # A dead sim must not let the previous report's PASS lines through.
    Remove-Item -Path $state -Force -ErrorAction SilentlyContinue
    $r = Invoke-Step 'sim' $simBody 2700
    $simLines = Read-Log $r.stdout
    $simCode = Get-LogExitCode $simLines
    if ($null -eq $simCode) { $simCode = $r.code }
    $simOk = $false
    $simSteps = 0
    if (Test-Path $state) {
        try {
            $doc = Get-Content -Raw -Path $state | ConvertFrom-Json
            $simOk = [bool]$doc.ok -and [bool]$doc.complete
            foreach ($entry in @($doc.steps)) {
                Add-Step ("sim/" + $entry.step) ([bool]$entry.ok) ([string]$entry.detail)
                $simSteps++
            }
        } catch {
            Add-Step 'sim/report' $false ("unreadable report: " + $_.Exception.Message)
        }
    } else {
        Add-Step 'sim/report' $false 'no update-report.json'
    }
    Add-Step 'sim' ($simOk -and $simCode -eq 0) ("exit ${simCode}, $simSteps steps")

    # 3. WS2.Update automation tests. A stale module would make the result
    #    meaningless, so the test step only runs after a green build.
    if ($buildOk) {
        $testBody = @"
@echo off
cd /d "$root"
"$editor" "$project" -nullrhi -unattended -NoSound -nop4 -ForceLogFlush -stdout -FullStdOutLogOutput -ExecCmds="Automation RunTests WS2.Update" -TestExit="Automation Test Queue Empty"
echo TEST_EXITCODE=%ERRORLEVEL%
exit /b %ERRORLEVEL%
"@
        $r = Invoke-Step 'tests' $testBody 2700
        $testLines = Read-Log $r.stdout
        $testCode = Get-LogExitCode $testLines
        if ($null -eq $testCode) { $testCode = $r.code }
        $seen = @{}
        foreach ($line in $testLines) {
            if ($line -match 'Result=\{(?<result>[A-Za-z]+)\}\s+Name=\{(?<name>[^}]+)\}') {
                $seen[$Matches['name']] = $Matches['result']
            }
        }
        # The log prints Name={EndpointPolicy} ... Path={WS2.Update.EndpointPolicy}.
        $expected = @('EndpointPolicy', 'NoticeState', 'PairedRelease',
            'ReleaseSelection', 'VerifiedArchive', 'VersionComparison')
        if ($seen.Count -eq 0) {
            Add-Step 'tests' $false ("no test results in the log, exit $testCode")
        } else {
            $allOk = $true
            foreach ($name in ($seen.Keys | Sort-Object)) {
                $result = $seen[$name]
                $ok = ($result -eq 'Passed') -or ($result -eq 'Success')
                if (-not $ok) { $allOk = $false }
                Add-Step ("test/" + $name) $ok $result
                [void]$tests.Add([pscustomobject]@{ name = $name; result = $result; ok = $ok })
            }
            # A filter that silently matched fewer tests must not look green.
            $missing = @($expected | Where-Object { -not $seen.ContainsKey($_) })
            foreach ($name in $missing) {
                Add-Step ("test/" + $name) $false 'missing from the log'
            }
            $detail = "$($seen.Count) tests, exit $testCode"
            if ($missing.Count -gt 0) { $detail += ", missing: " + ($missing -join ', ') }
            Add-Step 'tests' ($allOk -and $testCode -eq 0 -and $missing.Count -eq 0) $detail
        }
    } else {
        Add-Step 'tests' $false 'skipped: editor build failed'
    }

    $ok = -not ($steps | Where-Object { -not $_.ok })
    $report = [pscustomobject]@{
        started = $started.ToString('s')
        finished = (Get-Date).ToString('s')
        ok = [bool]$ok
        steps = @($steps)
        tests = @($tests)
        logs = $out
    }
    $report | ConvertTo-Json -Depth 6 | Out-File -FilePath $json -Encoding utf8
    Write-Status $(if ($ok) { 'RESULT ALL PASS' } else { 'RESULT FAIL' })
} catch {
    Add-Step 'runner' $false $_.Exception.Message
    Write-Status ('RESULT FAIL ' + $_.Exception.Message)
}
