# Register (or remove) the post-reboot verification run.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File Tools/post_reboot_register.ps1
#   powershell -NoProfile -ExecutionPolicy Bypass -File Tools/post_reboot_register.ps1 -Remove

param([switch]$Remove)

$key = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\RunOnce'
$name = 'WS2PostRebootVerify'
$script = 'C:\Users\HP\.codex\worktrees\ws2-gemeinsame-version\WiesbadenSurvivors2\Tools\post_reboot_verify.ps1'

if (-not (Test-Path $key)) { New-Item -Path $key -Force | Out-Null }

if ($Remove) {
    Remove-ItemProperty -Path $key -Name $name -ErrorAction SilentlyContinue
    Write-Host 'REMOVED'
    exit 0
}

$command = 'powershell.exe -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File "' + $script + '" -Now'
Set-ItemProperty -Path $key -Name $name -Value $command
Write-Host ('REGISTERED: ' + (Get-ItemProperty -Path $key).$name)
