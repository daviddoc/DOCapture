$ErrorActionPreference = 'Stop'
$work = $env:DOCAP_UPDATE_DIR
$root = [IO.Path]::GetDirectoryName($work)
$zip = Join-Path $work 'package.zip'
$target = Join-Path $root 'DOCapture.exe'
$runtime = Join-Path $root 'runtime'
$stage = Join-Path $work 'stage'
$old = Join-Path $work 'previous'
function Test-Portable([string]$path) {
  $proc = Start-Process -FilePath $path -ArgumentList '-platform','offscreen','--self-test' -PassThru
  if (!$proc.WaitForExit(45000)) { $proc.Kill(); throw 'Timeout' }
  if ($proc.ExitCode -ne 0) { throw 'Self-test failed' }
}
$parent = Get-Process -Id ([int]$env:DOCAP_UPDATE_PID) -ErrorAction SilentlyContinue
if ($parent -and !$parent.WaitForExit(30000)) { exit 1 }
Set-Location -LiteralPath $work
$oldRuntime=$oldLauncher=$newRuntime=$newLauncher=$false
try {
  if ((Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash -ne $env:DOCAP_UPDATE_SHA) { throw 'SHA256' }
  Add-Type -AssemblyName System.IO.Compression.FileSystem
  [IO.Compression.ZipFile]::ExtractToDirectory($zip,$stage)
  Test-Portable (Join-Path $stage 'DOCapture.exe')
  [IO.Directory]::CreateDirectory($old) | Out-Null
  [IO.Directory]::Move($runtime,(Join-Path $old 'runtime'))
  $oldRuntime=$true
  [IO.File]::Move($target,(Join-Path $old 'DOCapture.exe'))
  $oldLauncher=$true
  [IO.Directory]::Move((Join-Path $stage 'runtime'),$runtime)
  $newRuntime=$true
  [IO.File]::Move((Join-Path $stage 'DOCapture.exe'),$target)
  $newLauncher=$true
  Test-Portable $target
  Remove-Item -LiteralPath $zip -ErrorAction SilentlyContinue
  'installed' | Set-Content -LiteralPath (Join-Path $work 'result') -Encoding ascii
} catch {
  $_.Exception.Message | Out-File -LiteralPath (Join-Path $work 'error.txt')
  if ($newLauncher) { [IO.File]::Move($target,(Join-Path $stage 'DOCapture.exe')) }
  if ($newRuntime) { [IO.Directory]::Move($runtime,(Join-Path $stage 'runtime')) }
  if ($oldLauncher) { [IO.File]::Move((Join-Path $old 'DOCapture.exe'),$target) }
  if ($oldRuntime) { [IO.Directory]::Move((Join-Path $old 'runtime'),$runtime) }
  'failed' | Set-Content -LiteralPath (Join-Path $work 'result') -Encoding ascii
}
if (!$env:DOCAP_TEST_NO_RESTART) { Start-Process -FilePath $target -ArgumentList '--tray' -WorkingDirectory $root }
