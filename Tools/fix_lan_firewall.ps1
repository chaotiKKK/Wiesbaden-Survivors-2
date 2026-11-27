# Repair the Windows firewall for the accepted Shipping executable.
#
# Run from an elevated PowerShell:
#   powershell -ExecutionPolicy Bypass -File Tools\fix_lan_firewall.ps1
#
# The release launcher (WiesbadenSurvivors2.exe) starts the actual listen-server
# process from WiesbadenSurvivors2\Binaries\Win64\
# WiesbadenSurvivors2-Win64-Shipping.exe.  The inbound rule must target that
# shipping process, not the launcher that exits after startup.
#
# Windows can leave explicit inbound *block* rules behind for an executable.
# Such rules override the normal per-app prompt, including for UDP 7777.  This
# script removes only block/allow rules belonging to this project and adds
# narrow UDP/TCP 7777 and UDP 7779 (LAN discovery) allow rules for the shipping
# binary.
#
# For the automated resilience harness, add -IncludeResilienceProxy.  It creates
# a second inbound UDP rule for the Python process that runs the 7778 impairment
# proxy.  Normal gameplay does not need that proxy rule.

param(
    [string]$ExePath = "",
    [switch]$CheckOnly,
    [switch]$IncludeResilienceProxy,
    [int]$ProxyPort = 7778,
    [string]$ProxyExePath = ""
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot

function Resolve-ShippingExe {
    param([string]$Path)
    if (-not $Path) { return "" }
    $full = [System.IO.Path]::GetFullPath($Path)
    if ([System.IO.Path]::GetFileName($full) -eq "WiesbadenSurvivors2.exe") {
        $candidate = Join-Path (Split-Path -Parent $full) "WiesbadenSurvivors2\Binaries\Win64\WiesbadenSurvivors2-Win64-Shipping.exe"
        if (Test-Path -LiteralPath $candidate -PathType Leaf) {
            return $candidate
        }
    }
    return $full
}

if (-not $ExePath) {
    $CurrentReleaseLauncher = Join-Path $Root "Dist\Release-0.2.0-LevelUpProof\Windows\WiesbadenSurvivors2.exe"
    $LegacyReleaseLauncher = Join-Path $Root "Dist\Acceptance-AudioFinal\WiesbadenSurvivors2.exe"
    if (Test-Path -LiteralPath $CurrentReleaseLauncher -PathType Leaf) {
        $ExePath = $CurrentReleaseLauncher
    } else {
        $ExePath = $LegacyReleaseLauncher
    }
}
$ExePath = Resolve-ShippingExe $ExePath
if (-not (Test-Path -LiteralPath $ExePath -PathType Leaf)) {
    throw "Shipping executable not found: $ExePath"
}

if ($IncludeResilienceProxy) {
    if (-not $ProxyExePath) {
        $python = Get-Command python.exe -ErrorAction SilentlyContinue
        if ($python) { $ProxyExePath = $python.Source }
    }
    if ($ProxyExePath) {
        $ProxyExePath = [System.IO.Path]::GetFullPath($ProxyExePath)
    }
}

$LogDir = Join-Path $Root "Build"
New-Item -ItemType Directory -Force -Path $LogDir | Out-Null
$LogPath = Join-Path $LogDir "lan_firewall_fix.log"
Start-Transcript -Path $LogPath -Force | Out-Null

function Get-ProgramRules {
    param([string]$ProgramPath)
    return @(Get-NetFirewallApplicationFilter -ErrorAction SilentlyContinue |
        Where-Object { $_.Program -eq $ProgramPath } |
        ForEach-Object { $_ | Get-NetFirewallRule -ErrorAction SilentlyContinue } |
        Where-Object { $_ })
}

function Test-InboundAllow {
    param([string]$ProgramPath, [string]$Protocol, [int]$Port)
    $rules = @(Get-ProgramRules $ProgramPath |
        Where-Object { $_.Enabled -eq "True" -and $_.Direction -eq "Inbound" -and $_.Action -eq "Allow" })
    foreach ($rule in $rules) {
        $portFilter = $rule | Get-NetFirewallPortFilter -ErrorAction SilentlyContinue
        if ($portFilter -and $portFilter.Protocol -eq $Protocol -and "$($portFilter.LocalPort)" -eq "$Port") {
            return $true
        }
    }
    return $false
}

function Write-ProfileState {
    $states = @(Get-NetFirewallProfile | ForEach-Object { "$($_.Name)=$($_.Enabled)" })
    Write-Host "FIREWALL_PROFILES $($states -join ' ')"
}

try {
    Write-Host "FIREWALL_TARGET=$ExePath"
    if ($IncludeResilienceProxy) {
        Write-Host "FIREWALL_PROXY_TARGET=$ProxyExePath port=$ProxyPort"
    }
    Write-ProfileState

    if ($CheckOnly) {
        $blocks = @(Get-ProgramRules $ExePath | Where-Object { $_.Action -eq "Block" -and $_.Enabled -eq "True" })
        $gameUdp = Test-InboundAllow $ExePath "UDP" 7777
        $gameTcp = Test-InboundAllow $ExePath "TCP" 7777
        $gameDiscovery = Test-InboundAllow $ExePath "UDP" 7779
        $proxyUdp = $true
        if ($IncludeResilienceProxy) {
            $proxyUdp = $false
            if ($ProxyExePath -and (Test-Path -LiteralPath $ProxyExePath -PathType Leaf)) {
                $proxyUdp = Test-InboundAllow $ProxyExePath "UDP" $ProxyPort
            }
        }
        Write-Host "FIREWALL_CHECK blocks=$($blocks.Count) game_udp=$gameUdp game_tcp=$gameTcp game_discovery=$gameDiscovery proxy_udp=$proxyUdp"
        if ($blocks.Count -gt 0 -or -not $gameUdp -or -not $gameTcp -or -not $gameDiscovery -or ($IncludeResilienceProxy -and -not $proxyUdp)) {
            Write-Host "FIREWALL_CHECK_FAILED"
            exit 1
        }
        Write-Host "FIREWALL_CHECK_OK"
        exit 0
    }

    # Remove project-owned rules for the target executables before re-adding
    # the narrow rules.  This also replaces stale rules after a release move.
    $owned = @(Get-ProgramRules $ExePath | Where-Object { $_.DisplayName -like "WS2 LAN*" })
    foreach ($rule in $owned) {
        Write-Host "REMOVE_RULE=$($rule.DisplayName)"
        Remove-NetFirewallRule -Name $rule.Name -ErrorAction SilentlyContinue
    }
    if ($IncludeResilienceProxy -and $ProxyExePath) {
        $proxyOwned = @(Get-ProgramRules $ProxyExePath | Where-Object { $_.DisplayName -like "WS2 LAN*" })
        foreach ($rule in $proxyOwned) {
            Write-Host "REMOVE_RULE=$($rule.DisplayName)"
            Remove-NetFirewallRule -Name $rule.Name -ErrorAction SilentlyContinue
        }
    }

    # Remove legacy project block rules that target the accepted shipping exe.
    $legacy = @(Get-NetFirewallRule -Direction Inbound -Action Block -ErrorAction SilentlyContinue |
        Where-Object { $_.DisplayName -like "WS2*" -or $_.DisplayName -like "*WiesbadenSurvivors2*" })
    foreach ($rule in $legacy) {
        $filters = @($rule | Get-NetFirewallApplicationFilter -ErrorAction SilentlyContinue)
        if ($filters.Program -contains $ExePath) {
            Write-Host "REMOVE_LEGACY_BLOCK=$($rule.DisplayName)"
            Remove-NetFirewallRule -Name $rule.Name -ErrorAction SilentlyContinue
        }
    }

    New-NetFirewallRule `
        -DisplayName "WS2 LAN UDP 7777" `
        -Direction Inbound `
        -Action Allow `
        -Program $ExePath `
        -Protocol UDP `
        -LocalPort 7777 `
        -RemoteAddress LocalSubnet `
        -Profile Private, Public `
        -Description "Wiesbaden Survivors 2 LAN co-op host UDP 7777" | Out-Null

    New-NetFirewallRule `
        -DisplayName "WS2 LAN TCP 7777" `
        -Direction Inbound `
        -Action Allow `
        -Program $ExePath `
        -Protocol TCP `
        -LocalPort 7777 `
        -RemoteAddress LocalSubnet `
        -Profile Private, Public `
        -Description "Wiesbaden Survivors 2 LAN co-op host TCP 7777" | Out-Null

    New-NetFirewallRule `
        -DisplayName "WS2 LAN UDP 7779 (discovery)" `
        -Direction Inbound `
        -Action Allow `
        -Program $ExePath `
        -Protocol UDP `
        -LocalPort 7779 `
        -RemoteAddress LocalSubnet `
        -Profile Private, Public `
        -Description "Wiesbaden Survivors 2 LAN discovery UDP 7779" | Out-Null

    if ($IncludeResilienceProxy -and $ProxyExePath) {
        New-NetFirewallRule `
            -DisplayName "WS2 LAN UDP $ProxyPort (resilience proxy)" `
            -Direction Inbound `
            -Action Allow `
            -Program $ProxyExePath `
            -Protocol UDP `
            -LocalPort $ProxyPort `
            -RemoteAddress LocalSubnet `
            -Profile Private, Public `
            -Description "Wiesbaden Survivors 2 UDP impairment proxy" | Out-Null
    }

    $remaining = @(Get-ProgramRules $ExePath | Where-Object { $_.Action -eq "Block" -and $_.Enabled -eq "True" })
    $gameUdp = Test-InboundAllow $ExePath "UDP" 7777
    $gameTcp = Test-InboundAllow $ExePath "TCP" 7777
    $gameDiscovery = Test-InboundAllow $ExePath "UDP" 7779
    $proxyUdp = $true
    if ($IncludeResilienceProxy) {
        $proxyUdp = $false
        if ($ProxyExePath) {
            $proxyUdp = Test-InboundAllow $ProxyExePath "UDP" $ProxyPort
        }
    }
    if ($remaining.Count -gt 0 -or -not $gameUdp -or -not $gameTcp -or -not $gameDiscovery -or ($IncludeResilienceProxy -and -not $proxyUdp)) {
        Write-Host "FIREWALL_FIX_FAILED remaining_blocks=$($remaining.Count) game_udp=$gameUdp game_tcp=$gameTcp game_discovery=$gameDiscovery proxy_udp=$proxyUdp"
        exit 1
    }

    Write-Host "FIREWALL_FIX_OK game_udp=$gameUdp game_tcp=$gameTcp game_discovery=$gameDiscovery proxy_udp=$proxyUdp"
    Write-Host "LOG=$LogPath"
}
finally {
    Stop-Transcript | Out-Null
}
