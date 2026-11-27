# Wiesbaden Survivors 2 LAN launcher for the extracted runtime folder.
#
# Finds the game next to this script and starts it with an explicit network
# interface. Use this when Windows auto-detection picks a VPN, Hyper-V or the
# wrong Wi-Fi adapter.
#
#   # Host menu bound to the WLAN/LAN adapter; click LAN HOSTEN in the game.
#   powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Play.ps1 -Host -LanIp 192.168.1.100
#
#   # Client: discovery broadcast and automatic join over the selected adapter.
#   powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Play.ps1 -Join 192.168.1.100 -LanIp 192.168.1.50
#
# If -LanIp is omitted, the first routable IPv4 address is used.

[CmdletBinding()]
param(
    [Alias("Host")]
    [switch]$AsHost,
    [string]$Join = "",
    [string]$LanIp = ""
)

$ErrorActionPreference = "Stop"
$Root = $PSScriptRoot

function Find-GameExe {
    $candidates = @(
        (Join-Path $Root "Windows\WiesbadenSurvivors2.exe"),
        (Join-Path $Root "Windows\WiesbadenSurvivors2\Binaries\Win64\WiesbadenSurvivors2-Win64-Shipping.exe"),
        (Join-Path $Root "WiesbadenSurvivors2.exe")
    )
    foreach ($candidate in $candidates) {
        if (Test-Path -LiteralPath $candidate) {
            return $candidate
        }
    }
    return ""
}

function Test-LoopbackOrLinkLocal {
    param([string]$Address)
    return ($Address -match '^127\.' -or $Address -match '^169\.254\.' -or $Address -ieq 'localhost')
}

function Get-PrimaryLanIp {
    $route = Get-NetRoute -DestinationPrefix "0.0.0.0/0" -ErrorAction SilentlyContinue |
        Sort-Object RouteMetric, InterfaceMetric |
        Select-Object -First 1
    if ($route) {
        $address = Get-NetIPAddress -InterfaceIndex $route.InterfaceIndex -AddressFamily IPv4 -ErrorAction SilentlyContinue |
            Where-Object { -not (Test-LoopbackOrLinkLocal $_.IPAddress) -and $_.AddressState -ne "Tentative" } |
            Select-Object -First 1
        if ($address) {
            return $address.IPAddress
        }
    }
    $address = Get-NetIPAddress -AddressFamily IPv4 -ErrorAction SilentlyContinue |
        Where-Object { -not (Test-LoopbackOrLinkLocal $_.IPAddress) -and $_.AddressState -ne "Tentative" } |
        Select-Object -First 1
    if ($address) {
        return $address.IPAddress
    }
    return ""
}

if ($AsHost -and $Join) {
    Write-Host "Choose either -Host or -Join, not both."
    exit 1
}
if (-not $AsHost -and -not $Join) {
    Write-Host "Usage:"
    Write-Host "  .\LAN_Play.ps1 -Host -LanIp <host-LAN-IPv4>"
    Write-Host "  .\LAN_Play.ps1 -Join <host-LAN-IPv4> -LanIp <this-PC-LAN-IPv4>"
    exit 1
}

$exe = Find-GameExe
if (-not $exe) {
    Write-Host "Game executable not found. Run this script from the extracted runtime folder."
    exit 1
}
$exe = (Resolve-Path -LiteralPath $exe).Path

if (-not $LanIp) {
    $LanIp = Get-PrimaryLanIp
}
if (-not $LanIp -or (Test-LoopbackOrLinkLocal $LanIp)) {
    Write-Host "No routable LAN IPv4 address found. Pass -LanIp <address> from ipconfig."
    exit 1
}

$gameArgs = @()
if ($AsHost) {
    $gameArgs += "-multihome=$LanIp"
    Write-Host "Host interface: $LanIp"
    Write-Host "Click LAN HOSTEN in the game. Share $LanIp with the other player."
} else {
    if (Test-LoopbackOrLinkLocal $Join) {
        Write-Host "-Join must be the host's LAN address, not loopback or link-local."
        exit 1
    }
    $gameArgs += "-ws2lanip=$LanIp"
    $gameArgs += "-ws2discover=1"
    Write-Host "Client interface: $LanIp"
    Write-Host "Searching for the host on UDP 7779 and joining $Join automatically."
}

Write-Host "Ports: UDP/TCP 7777, UDP 7779 (discovery). If the host is not found, run LAN_Setup.ps1 as admin."
Start-Process -FilePath $exe -ArgumentList $gameArgs -WorkingDirectory (Split-Path -Parent $exe)
Write-Host "LAN_PLAY_STARTED"
