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
#   powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Setup.ps1 -CheckOnly
#
# The normal run requests administrator rights through UAC.

[CmdletBinding()]
param(
    [switch]$CheckOnly,
    [string]$ExePath = "",
    [int]$GamePort = 7777,
    [int]$DiscoveryPort = 7779
)

$ErrorActionPreference = "Stop"
$Root = $PSScriptRoot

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

function Get-RuleState {
    param([string]$Name)
    $matches = @(Get-NetFirewallRule -DisplayName $Name -ErrorAction SilentlyContinue)
    $active = @($matches | Where-Object {
        $_.Enabled -eq "True" -and $_.Direction -eq "Inbound" -and $_.Action -eq "Allow"
    })
    return [pscustomobject]@{
        Name = $Name
        Present = ($matches.Count -gt 0)
        Active = ($active.Count -gt 0)
    }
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

$rules = @(
    [pscustomobject]@{ Name = "WS2 LAN UDP $GamePort"; Protocol = "UDP"; Port = $GamePort },
    [pscustomobject]@{ Name = "WS2 LAN TCP $GamePort"; Protocol = "TCP"; Port = $GamePort },
    [pscustomobject]@{ Name = "WS2 LAN UDP $DiscoveryPort (discovery)"; Protocol = "UDP"; Port = $DiscoveryPort }
)

Write-Host "WS2_LAN_SETUP_TARGET=$ExePath"
Write-Host "WS2_LAN_PORTS=UDP/TCP $GamePort, UDP $DiscoveryPort"
Write-Host ""
Write-Host "SmartScreen (first launch of an unsigned build):"
Write-Host "  1. Windows may show 'Windows protected your PC'."
Write-Host "  2. Click 'More info'."
Write-Host "  3. Click 'Run anyway'."
Write-Host "  4. If Windows Firewall asks, allow Wiesbaden Survivors 2 on private networks."
Write-Host ""

if ($CheckOnly) {
    $missing = 0
    foreach ($rule in $rules) {
        $state = Get-RuleState -Name $rule.Name
        if ($state.Active) {
            Write-Host "FOUND   $($rule.Name)"
        } else {
            Write-Host "MISSING $($rule.Name)"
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
    Write-Host "Requesting administrator rights for the firewall change..."
    Start-Process -FilePath "powershell.exe" -Verb RunAs -ArgumentList $argLine
    exit 0
}

foreach ($rule in $rules) {
    Get-NetFirewallRule -DisplayName $rule.Name -ErrorAction SilentlyContinue |
        Remove-NetFirewallRule -ErrorAction SilentlyContinue
    New-NetFirewallRule `
        -DisplayName $rule.Name `
        -Description "Wiesbaden Survivors 2 LAN co-op ($($rule.Protocol) $($rule.Port))" `
        -Direction Inbound `
        -Action Allow `
        -Protocol $rule.Protocol `
        -LocalPort $rule.Port `
        -Program $ExePath `
        -Profile Private,Domain `
        -RemoteAddress LocalSubnet | Out-Null
}

$missing = 0
foreach ($rule in $rules) {
    $state = Get-RuleState -Name $rule.Name
    if ($state.Active) {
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
