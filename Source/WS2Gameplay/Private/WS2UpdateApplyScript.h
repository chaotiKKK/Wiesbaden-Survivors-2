#pragma once

#include "CoreMinimal.h"

// PowerShell helper written next to a verified Windows delta package. The
// Python test extracts this exact text from the header and runs it, so the
// shipped helper and the tested helper cannot drift apart.
namespace WS2UpdateApply
{
	inline FString Script()
	{
		return TEXT(R"WS2APPLY(# Wiesbaden Survivors 2: apply a verified delta update package.
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$DeltaZip,
    [Parameter(Mandatory = $true)][string]$InstallDir,
    [string]$RestartExe = "",
    [int]$WaitPid = 0
)

$ErrorActionPreference = "Stop"

function Get-FileSha256([string]$FilePath) {
    return (Get-FileHash -LiteralPath $FilePath -Algorithm SHA256).Hash.ToLowerInvariant()
}

function Stop-Delta([string]$Reason) {
    Write-Host ("WS2_DELTA_FAILED reason=" + $Reason)
    exit 1
}

function Test-Sha256Text([object]$Value) {
    if ($null -eq $Value) { return $false }
    return ([string]$Value) -match '^[0-9a-fA-F]{64}$'
}

function Resolve-SafeTarget([string]$Relative) {
    if ([string]::IsNullOrWhiteSpace($Relative)) { Stop-Delta "unsafe_path" }
    if ($Relative.StartsWith("/") -or $Relative.StartsWith("\") -or $Relative.Contains(":")) { Stop-Delta "unsafe_path" }
    if ($Relative -match '(^|[\\/])\.\.([\\/]|$)') { Stop-Delta "unsafe_path" }
    $full = [IO.Path]::GetFullPath((Join-Path $targetRoot $Relative))
    if (-not $full.StartsWith($targetPrefix, [StringComparison]::OrdinalIgnoreCase)) { Stop-Delta "path_escape" }
    return $full
}

try {
    if ($WaitPid -gt 0) {
        try { Wait-Process -Id $WaitPid -Timeout 300 -ErrorAction SilentlyContinue } catch { }
    }
    $zipPath = [IO.Path]::GetFullPath($DeltaZip)
    $targetRoot = [IO.Path]::GetFullPath($InstallDir).TrimEnd('\', '/')
    $targetPrefix = $targetRoot + [IO.Path]::DirectorySeparatorChar
    if (-not (Test-Path -LiteralPath $zipPath -PathType Leaf)) { Stop-Delta "delta_zip_missing" }
    if (-not (Test-Path -LiteralPath $targetRoot -PathType Container)) { Stop-Delta "install_dir_missing" }

    $temp = Join-Path ([IO.Path]::GetTempPath()) ("ws2delta-" + [Guid]::NewGuid().ToString("N"))
    New-Item -ItemType Directory -Path $temp -Force | Out-Null
    try {
        Add-Type -AssemblyName System.IO.Compression.FileSystem
        $tempPrefix = $temp.TrimEnd('\', '/') + [IO.Path]::DirectorySeparatorChar
        $zipFile = [System.IO.Compression.ZipFile]::OpenRead($zipPath)
        try {
            foreach ($zipEntry in $zipFile.Entries) {
                $entryRelative = $zipEntry.FullName -replace '/', '\'
                if ([string]::IsNullOrWhiteSpace($entryRelative) -or $entryRelative.EndsWith('\')) { continue }
                if ($entryRelative.StartsWith('\') -or $entryRelative.Contains(":") -or $entryRelative -match '(^|[\\/])\.\.([\\/]|$)') { Stop-Delta "unsafe_path" }
                $extractPath = [IO.Path]::GetFullPath((Join-Path $temp $entryRelative))
                if (-not $extractPath.StartsWith($tempPrefix, [StringComparison]::OrdinalIgnoreCase)) { Stop-Delta "path_escape" }
                New-Item -ItemType Directory -Path (Split-Path -Parent $extractPath) -Force | Out-Null
                [System.IO.Compression.ZipFileExtensions]::ExtractToFile($zipEntry, $extractPath, $true)
            }
        } finally {
            $zipFile.Dispose()
        }
        $manifestPath = Join-Path $temp "WS2_DELTA.json"
        if (-not (Test-Path -LiteralPath $manifestPath -PathType Leaf)) { Stop-Delta "manifest_missing" }
        $manifest = Get-Content -LiteralPath $manifestPath -Raw -Encoding UTF8 | ConvertFrom-Json
        if ($manifest.format -ne "ws2-delta-1") { Stop-Delta "manifest_format" }
        if ([string]$manifest.base_version -notmatch '^[0-9A-Za-z._-]+$' -or [string]$manifest.target_version -notmatch '^[0-9A-Za-z._-]+$') {
            Stop-Delta "manifest_version"
        }
        $files = @()
        if ($null -ne $manifest.files) { $files = @($manifest.files) }
        $removed = @()
        if ($null -ne $manifest.removed) { $removed = @($manifest.removed) }
        if ($files.Count -eq 0 -and $removed.Count -eq 0) { Stop-Delta "manifest_empty" }
)WS2APPLY") + FString(TEXT(R"WS2APPLY(
        foreach ($entry in $files) {
            if (-not (Test-Sha256Text $entry.sha256)) { Stop-Delta "manifest_hash" }
            $baseHash = $null
            if ($entry.PSObject.Properties.Name -contains "base_sha256") { $baseHash = $entry.base_sha256 }
            if ($null -ne $baseHash -and "$baseHash" -ne "" -and -not (Test-Sha256Text $baseHash)) { Stop-Delta "manifest_base_hash" }
        }
        foreach ($entry in $removed) {
            if (-not (Test-Sha256Text $entry.sha256)) { Stop-Delta "manifest_removed_hash" }
        }

        $alreadyApplied = $true
        foreach ($entry in $files) {
            $dest = Resolve-SafeTarget ([string]$entry.path)
            if (-not (Test-Path -LiteralPath $dest -PathType Leaf) -or (Get-FileSha256 $dest) -ne ([string]$entry.sha256).ToLowerInvariant()) {
                $alreadyApplied = $false
                break
            }
        }
        if ($alreadyApplied) {
            foreach ($entry in $removed) {
                $dest = Resolve-SafeTarget ([string]$entry.path)
                if (Test-Path -LiteralPath $dest) { $alreadyApplied = $false; break }
            }
        }
        if ($alreadyApplied) {
            Write-Host ("WS2_DELTA_ALREADY_APPLIED target=" + $manifest.target_version)
            exit 0
        }

        foreach ($entry in $files) {
            $relative = [string]$entry.path
            $dest = Resolve-SafeTarget $relative
            $src = Join-Path $temp ($relative -replace '/', '\')
            if (-not (Test-Path -LiteralPath $src -PathType Leaf)) { Stop-Delta ("delta_file_missing:" + $relative) }
            if ((Get-FileSha256 $src) -ne ([string]$entry.sha256).ToLowerInvariant()) { Stop-Delta ("delta_file_hash:" + $relative) }
            $baseHash = $null
            if ($entry.PSObject.Properties.Name -contains "base_sha256") { $baseHash = $entry.base_sha256 }
            if ($null -ne $baseHash -and "$baseHash" -ne "") {
                if (-not (Test-Path -LiteralPath $dest -PathType Leaf)) { Stop-Delta ("base_missing:" + $relative) }
                if ((Get-FileSha256 $dest) -ne ([string]$baseHash).ToLowerInvariant()) { Stop-Delta ("base_changed:" + $relative) }
            } else {
                if (Test-Path -LiteralPath $dest) { Stop-Delta ("target_exists:" + $relative) }
            }
        }
        foreach ($entry in $removed) {
            $relative = [string]$entry.path
            $dest = Resolve-SafeTarget $relative
            if (Test-Path -LiteralPath $dest -PathType Leaf) {
                if ((Get-FileSha256 $dest) -ne ([string]$entry.sha256).ToLowerInvariant()) { Stop-Delta ("removed_changed:" + $relative) }
            }
        }

        $backup = Join-Path $temp "backup"
        New-Item -ItemType Directory -Path $backup -Force | Out-Null
        $created = New-Object System.Collections.ArrayList
        $backedUp = New-Object System.Collections.ArrayList
        try {
            foreach ($entry in $files) {
                $relative = [string]$entry.path
                $dest = Resolve-SafeTarget $relative
                $src = Join-Path $temp ($relative -replace '/', '\')
                if (Test-Path -LiteralPath $dest -PathType Leaf) {
                    $bak = Join-Path $backup ($relative -replace '/', '\')
                    New-Item -ItemType Directory -Path (Split-Path -Parent $bak) -Force | Out-Null
                    Copy-Item -LiteralPath $dest -Destination $bak -Force
                    [void]$backedUp.Add($relative)
                } else {
                    New-Item -ItemType Directory -Path (Split-Path -Parent $dest) -Force | Out-Null
                    [void]$created.Add($relative)
                }
                Copy-Item -LiteralPath $src -Destination $dest -Force
            }
            foreach ($entry in $removed) {
                $relative = [string]$entry.path
                $dest = Resolve-SafeTarget $relative
                if (Test-Path -LiteralPath $dest -PathType Leaf) {
                    $bak = Join-Path $backup ($relative -replace '/', '\')
                    New-Item -ItemType Directory -Path (Split-Path -Parent $bak) -Force | Out-Null
                    Copy-Item -LiteralPath $dest -Destination $bak -Force
                    [void]$backedUp.Add($relative)
                    Remove-Item -LiteralPath $dest -Force
                }
            }
            foreach ($entry in $files) {
                $dest = Resolve-SafeTarget ([string]$entry.path)
                if ((Get-FileSha256 $dest) -ne ([string]$entry.sha256).ToLowerInvariant()) {
                    throw ("verify_target:" + [string]$entry.path)
                }
            }
            foreach ($entry in $removed) {
                $dest = Resolve-SafeTarget ([string]$entry.path)
                if (Test-Path -LiteralPath $dest) { throw ("verify_removed:" + [string]$entry.path) }
            }
        } catch {
            foreach ($relative in $backedUp) {
                $bak = Join-Path $backup ($relative -replace '/', '\')
                $dest = Resolve-SafeTarget $relative
                if (Test-Path -LiteralPath $bak -PathType Leaf) {
                    New-Item -ItemType Directory -Path (Split-Path -Parent $dest) -Force | Out-Null
                    Copy-Item -LiteralPath $bak -Destination $dest -Force
                }
            }
            foreach ($relative in $created) {
                $dest = Resolve-SafeTarget $relative
                if (Test-Path -LiteralPath $dest -PathType Leaf) { Remove-Item -LiteralPath $dest -Force }
            }
            Write-Host ("WS2_DELTA_FAILED reason=apply_error:" + $_.Exception.Message)
            exit 1
        }

        Write-Host ("WS2_DELTA_APPLIED target=" + $manifest.target_version + " files=" + $files.Count + " removed=" + $removed.Count)
        if ($RestartExe -and (Test-Path -LiteralPath $RestartExe -PathType Leaf)) {
            Start-Process -FilePath $RestartExe -WorkingDirectory (Split-Path -Parent $RestartExe)
        }
        exit 0
    } finally {
        if ($temp -and (Test-Path -LiteralPath $temp)) {
            Remove-Item -LiteralPath $temp -Recurse -Force -ErrorAction SilentlyContinue
        }
    }
} catch {
    Write-Host ("WS2_DELTA_FAILED reason=" + $_.Exception.Message)
    exit 1
}
)WS2APPLY"));
	}
}
