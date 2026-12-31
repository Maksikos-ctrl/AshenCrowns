param(
    [ValidateRange(1,20)][int]$Repeats = 3,
    [ValidateRange(10,5000)][int]$Frames = 120,
    [ValidateSet('gl','sdl','both')][string]$Backend = 'both',
    [switch]$Only27
)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
$log = $null
try {
    $out = 'bench-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff')
    New-Item -ItemType Directory -Path $out | Out-Null
    $targets = @('world','city','map','land500','land1000','land2000','land5000','sea10','sea25','sea50','sea100')
    $apis = @($Backend)
    if ($Backend -eq 'both') { $apis = @('gl','sdl') }
    $summary = Join-Path $out 'results.csv'
    $gpu = Get-Command nvidia-smi.exe -ErrorAction SilentlyContinue
    if ($gpu) {
        try {
            $log = Start-Process -FilePath $gpu.Source -ArgumentList @('--query-gpu=timestamp,index,name,utilization.gpu,memory.used,power.draw,temperature.gpu,clocks.sm','--format=csv','-lms','250','-f',"$out/nvidia.csv") -NoNewWindow -PassThru
        } catch { Write-Warning "GPU log unavailable" }
    }
    foreach ($rep in 1..$Repeats) {
        foreach ($api in $apis) {
            foreach ($scene in $targets) {
                $versions = @(26,27)
                if ($rep % 2 -eq 0) { $versions = @(27,26) }
                if ($Only27) { $versions = @(27) }
                foreach ($v in $versions) {
                    $exe = if ($v -eq 26) { '.\Profile26.exe' } else { '.\AshenCrowns.exe' }
                    $file = "$out/v$v-$rep-$scene-$api.csv"
                    $cli = @('--lab',$scene,"$Frames",$file,'--qhd')
                    if ($api -eq 'gl') { $cli += '--opengl' }
                    $begin = Get-Date -Format o
                    Write-Host "v$v - $scene - $api - $rep/$Repeats"
                    $p = Start-Process -FilePath $exe -ArgumentList $cli -WorkingDirectory $PSScriptRoot -Wait -PassThru
                    if ($p.ExitCode -ne 0 -or !(Test-Path $file)) {
                        throw "Failed $file code $($p.ExitCode). For SDL only run .\Profile-QHD.ps1 -Backend sdl"
                    }
                    $row = Import-Csv $file
                    if ($row.backend -ne $api -or $row.scene -ne $scene) { throw 'Unexpected result' }
                    if ($row.width -ne 2560 -or $row.height -ne 1440) { Write-Warning "Actual output $($row.width)x$($row.height)" }
                    $row | Select-Object @{n='version';e={$v}},@{n='repeat';e={$rep}},@{n='start';e={$begin}},@{n='end';e={Get-Date -Format o}},* | Export-Csv -NoTypeInformation -Append -Path $summary
                }
            }
        }
    }
    Write-Host "Done. $summary"
} finally {
    if ($log -and !$log.HasExited) { $log.Kill(); $log.WaitForExit() }
    Pop-Location
}
