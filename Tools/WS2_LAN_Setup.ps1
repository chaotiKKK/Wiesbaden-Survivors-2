# First-run helper for Wiesbaden Survivors 2 LAN co-op.
#
# It does two things that Windows will not do automatically for an unsigned
# Shipping build:
#   1. Prints the SmartScreen steps for the first launch.
#   2. Creates/repairs the inbound firewall rules for the packaged executable.
#
# Run from an elevated PowerShell, or double-click WS2_LAN_Setup.cmd and accept
# the UAC prompt:
#   powershell -ExecutionPolicy Bypass -File Tools\WS2_LAN_Setup.ps1
#
# The setup targets the actual shipping process
# (WiesbadenSurvivors2-Win64-Shipping.exe), not the short-lived launcher.
#
# For the automated resilience harness, add -IncludeResilienceProxy.  That also
# creates the UDP 7778 inbound rule for the Python impairment proxy:
#   powershell -ExecutionPolicy Bypass -File Tools\WS2_LAN_Setup.ps1 -IncludeResilienceProxy -ProxyExePath C:\Python314\python.exe

param(
    [string]$ExePath = "",
    [switch]$CheckOnly,
    [switch]$IncludeResilienceProxy,
    [int]$ProxyPort = 7778,
    [string]$ProxyExePath = ""
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
if (-not $ExePath) {
    $ExePath = Join-Path $Root "Dist\Release-0.2.0-LevelUpProof\Windows\WiesbadenSurvivors2.exe"
}

function Test-Administrator {
    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    $principal = New-Object Security.Principal.WindowsPrincipal($identity)
    return $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

Write-Host "WS2_LAN_SETUP_TARGET=$ExePath"
Write-Host ""
Write-Host "SmartScreen (first launch of an unsigned build):"
Write-Host "  1. Windows may show 'Windows protected your PC'."
Write-Host "  2. Click 'More info'."
Write-Host "  3. Click 'Run anyway'."
Write-Host "  4. If Windows Firewall asks, allow Wiesbaden Survivors 2 on private networks."
Write-Host ""

if (-not $CheckOnly -and -not (Test-Administrator)) {
    $arguments = @("-NoProfile", "-ExecutionPolicy", "Bypass", "-File", $PSCommandPath, "-ExePath", $ExePath)
    if ($CheckOnly) { $arguments += "-CheckOnly" }
    if ($IncludeResilienceProxy) {
        $arguments += "-IncludeResilienceProxy"
        $arguments += "-ProxyPort"
        $arguments += "$ProxyPort"
        if ($ProxyExePath) {
            $arguments += "-ProxyExePath"
            $arguments += $ProxyExePath
        }
    }
    Write-Host "Requesting administrator rights for the firewall change..."
    Start-Process -FilePath "powershell.exe" -Verb RunAs -ArgumentList $arguments
    exit 0
}

$fixScript = Join-Path $Root "Tools\fix_lan_firewall.ps1"
$fixParameters = @{
    ExePath = $ExePath
    ProxyPort = $ProxyPort
}
if ($CheckOnly) { $fixParameters.CheckOnly = $true }
if ($IncludeResilienceProxy) { $fixParameters.IncludeResilienceProxy = $true }
if ($ProxyExePath) { $fixParameters.ProxyExePath = $ProxyExePath }
& $fixScript @fixParameters
$fixSucceeded = $?
$exitCode = 0
if ($null -ne $LASTEXITCODE) {
    $exitCode = $LASTEXITCODE
} elseif (-not $fixSucceeded) {
    $exitCode = 1
}
if ($exitCode -ne 0) {
    Write-Host "WS2_LAN_SETUP_FAILED exit=$exitCode"
    exit $exitCode
}

Write-Host "WS2_LAN_SETUP_OK"
Write-Host "Start the game, choose LAN HOSTEN, and share the shown IPv4 address."
exit 0
