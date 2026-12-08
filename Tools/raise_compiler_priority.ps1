# Keep this release's compiler processes at Normal instead of BelowNormal.
# The desktop was at ~94% load and cl.exe inherited a low priority, which made
# the 16:40 editor build crawl. Usage:
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File Tools/raise_compiler_priority.ps1 -Seconds 900
#
# It only raises cl.exe/link.exe that are already running; it never lowers
# anything and stops as soon as the window ends or -Seconds 0 is used.
param(
    [int]$Seconds = 0,
    [int]$PollMilliseconds = 400
)

$deadline = if ($Seconds -gt 0) { (Get-Date).AddSeconds($Seconds) } else { $null }
$raised = 0
do {
    foreach ($process in (Get-Process -Name cl, link -ErrorAction SilentlyContinue)) {
        try {
            if ($process.PriorityClass -ne [System.Diagnostics.ProcessPriorityClass]::Normal -and
                $process.PriorityClass -ne [System.Diagnostics.ProcessPriorityClass]::High) {
                $process.PriorityClass = [System.Diagnostics.ProcessPriorityClass]::Normal
                $raised++
            }
        } catch {
            # A compiler that already exited is fine; just move on.
        }
    }
    if ($deadline -and (Get-Date) -lt $deadline) {
        Start-Sleep -Milliseconds $PollMilliseconds
    } else {
        break
    }
} while ($true)
Write-Output "raised $raised compiler processes to Normal"
