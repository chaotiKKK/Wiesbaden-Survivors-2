# Wiesbaden Survivors 2 LAN launcher for the extracted runtime folder.
#
# Finds the game next to this script and starts it with an explicit network
# interface. Use this when Windows auto-detection picks a VPN, Hyper-V or the
# wrong Wi-Fi adapter.
#
#   # Host menu bound to the WLAN/LAN adapter; click LAN HOSTEN in the game.
#   powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Play.ps1 -Host -LanIp 192.168.1.100
#
#   # Client: join the stated host directly over the selected adapter.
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

function Test-LanIPv4 {
    param([string]$Address)
    $parsed = $null
    if (-not [System.Net.IPAddress]::TryParse($Address, [ref]$parsed) -or
        $parsed.AddressFamily -ne [System.Net.Sockets.AddressFamily]::InterNetwork -or
        $parsed.ToString() -ne $Address) {
        return $false
    }

    $octets = $parsed.GetAddressBytes()
    return ($octets[0] -gt 0 -and $octets[0] -ne 127 -and $octets[0] -lt 224 -and
        -not ($octets[0] -eq 169 -and $octets[1] -eq 254))
}

function Get-PrimaryLanIp {
    $route = Get-NetRoute -DestinationPrefix "0.0.0.0/0" -ErrorAction SilentlyContinue |
        Sort-Object RouteMetric, InterfaceMetric |
        Select-Object -First 1
    if ($route) {
        $address = Get-NetIPAddress -InterfaceIndex $route.InterfaceIndex -AddressFamily IPv4 -ErrorAction SilentlyContinue |
            Where-Object { (Test-LanIPv4 $_.IPAddress) -and $_.AddressState -ne "Tentative" } |
            Select-Object -First 1
        if ($address) {
            return $address.IPAddress
        }
    }
    $address = Get-NetIPAddress -AddressFamily IPv4 -ErrorAction SilentlyContinue |
        Where-Object { (Test-LanIPv4 $_.IPAddress) -and $_.AddressState -ne "Tentative" } |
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
if ($Join -and -not (Test-LanIPv4 $Join)) {
    Write-Host "-Join requires the host's LAN IPv4 address, for example 192.168.1.100."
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
if (-not (Test-LanIPv4 $LanIp)) {
    Write-Host "No routable LAN IPv4 address found. Pass -LanIp <address> from ipconfig."
    exit 1
}

$gameArgs = @("-multihome=$LanIp")
if ($AsHost) {
    Write-Host "Host interface: $LanIp"
    Write-Host "Click LAN HOSTEN in the game. Share $LanIp with the other player."
} else {
    $gameArgs += "-ws2lanip=$LanIp"
    $gameArgs += "-ws2join=$Join"
    Write-Host "Client interface: $LanIp"
    Write-Host "Joining ${Join}:7777 directly."
}

Write-Host "Ports: UDP/TCP 7777, UDP 7779 (discovery). If the host is not found, run LAN_Setup.ps1 as admin."
Start-Process -FilePath $exe -ArgumentList $gameArgs -WorkingDirectory (Split-Path -Parent $exe)
Write-Host "LAN_PLAY_STARTED"
