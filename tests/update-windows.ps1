$ErrorActionPreference='Stop'
$root=(Resolve-Path 'Prueba portable').Path
$zip=(Get-ChildItem 'dist/DOCapture-*.zip')[0].FullName
$env:DOCAP_UPDATE_PID='2147483647'
$env:DOCAP_TEST_NO_RESTART='yes'
$env:DOCAP_UPDATE_DIR=(New-Item -ItemType Directory -Path (Join-Path $root 'Update test')).FullName
$env:DOCAP_UPDATE_SHA=(Get-FileHash $zip -Algorithm SHA256).Hash
foreach ($dir in 'captures','config','projects'){
  Set-Content -LiteralPath (Join-Path $root "$dir/keep.txt") -Value 'keep'
}
Copy-Item $zip (Join-Path $env:DOCAP_UPDATE_DIR 'package.zip')
$script=(Resolve-Path 'src/update-windows.ps1').Path
& "$env:SystemRoot\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command (Get-Content $script -Raw)
if ($LASTEXITCODE -or (Get-Content (Join-Path $env:DOCAP_UPDATE_DIR 'result')) -ne 'installed') {throw 'Update failed'}
foreach ($dir in 'captures','config','projects'){
  if ((Get-Content -LiteralPath (Join-Path $root "$dir/keep.txt")) -ne 'keep'){throw $dir}
}
if (!(Test-Path (Join-Path $env:DOCAP_UPDATE_DIR 'previous/runtime/DOCapture-core.exe'))){throw 'Backup'}
