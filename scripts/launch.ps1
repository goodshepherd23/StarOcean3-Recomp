# Entry point for StarOcean3.cmd, StarOcean3.exe and launchers (Quiver, RecompLauncher).
#   --prepare --disc1=<iso> --disc2=<iso>   build the game (scripts\setup.ps1)
#   --play, or nothing                      start the built game
#   --data=<folder>                         build, saves and logs (default: .\data)
# Exit codes: 0 fine, 2 wrong use, 120 not built yet, 121 a disc image is missing, 122 built by an older version of this package,
# 123 the game could not be started (see logs\launch.log), others: the game's own.
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$prepare = $false; $disc1 = ''; $disc2 = ''; $data = ''; $extra = @()
for ($i = 0; $i -lt $args.Count; $i++) {
  $a = [string]$args[$i]
  if ($a -match '^--(disc1|disc2|data)(=(.*))?$') {
    $key = $matches[1]
    if ($matches[2]) { $value = $matches[3] } else { $i++; $value = [string]$args[$i] }
    Set-Variable $key $value.Trim('"')
  }
  elseif ($a -eq '--prepare') { $prepare = $true }
  elseif ($a -eq '--play') { }
  else { $extra += $a }
}
if (-not $data) { $data = Join-Path $Root 'data' }
foreach ($v in $data, $disc1, $disc2) {
  if ($v.Contains('"')) { Write-Host 'A quoted folder or file name must not end with a backslash.'; exit 2 }
}
try { $data = [IO.Path]::GetFullPath($data) } catch { Write-Host "Not a usable folder: $data"; exit 2 }
# Windows PowerShell and the build tools read these characters as patterns or separators.
if ($data -match '[;%\[\]]' -or $data.StartsWith('\\')) {
  Write-Host "Cannot use the folder $data : it must be on a local drive and have none of ; % [ ] in its path."; exit 2
}
. (Join-Path $PSScriptRoot 'stamp.ps1')

if ($prepare) {
  try { [Console]::OutputEncoding = New-Object Text.UTF8Encoding $false } catch {}   # launchers read UTF-8
  if (-not $disc1 -or -not $disc2) { Write-Host 'Usage: StarOcean3.cmd --prepare --disc1="<disc 1 .iso>" --disc2="<disc 2 .iso>"'; exit 2 }
  try { & (Join-Path $PSScriptRoot 'setup.ps1') -Disc1 $disc1 -Disc2 $disc2 -Data $data; exit 0 }
  catch { Write-Host "Setup failed: $($_.Exception.Message)" -ForegroundColor Red; exit 1 }
}

try { if ([IO.Directory]::Exists($data)) { $data = Get-ShortData $data } } catch { }   # no short way: a built game starts from its own folder
$built = Join-Path $data 'built.json'
$engine = Join-Path $data 'engine'
$exe = Join-Path $engine 'build\native-so3\ps2run.exe'
if (-not (Test-Path -LiteralPath $built) -or -not (Test-Path -LiteralPath $exe)) {
  Write-Host 'The game is not built yet. Run:'
  Write-Host '  StarOcean3.cmd --prepare --disc1="<disc 1 .iso>" --disc2="<disc 2 .iso>"'
  exit 120
}
$stamp = Get-Stamp $Root
$stampFile = Join-Path $engine 'so3-stamp.txt'
if (-not (Test-Path -LiteralPath $stampFile) -or ([IO.File]::ReadAllText($stampFile).Trim() -ne $stamp)) {
  Write-Host 'This package was updated after the game was built. Run setup again (saves are kept):'
  Write-Host '  StarOcean3.cmd --prepare --disc1="<disc 1 .iso>" --disc2="<disc 2 .iso>"'
  exit 122
}
# Launchers may pass the discs again; otherwise the ones it was built from are used.
$saved = Get-Content -LiteralPath $built -Raw -Encoding UTF8 | ConvertFrom-Json
if (-not $disc1) { $disc1 = $saved.disc1 }
if (-not $disc2) { $disc2 = $saved.disc2 }
foreach ($d in $disc1, $disc2) {
  if (-not (Test-Path -LiteralPath $d)) { Write-Host "Disc image not found: $d`nSet the game up again with both images."; exit 121 }
}
$disc1 = (Resolve-Path -LiteralPath $disc1).ProviderPath   # the game starts in another folder
$disc2 = (Resolve-Path -LiteralPath $disc2).ProviderPath
$saves = Join-Path $data 'saves'; $logs = Join-Path $data 'logs'
New-Item -ItemType Directory -Force $saves, $logs | Out-Null
# keys.ini holds the controls and picture settings (F1 in the game changes them). The first line lets the engine add its
# commented defaults; the second picks PCSX2's renderer.
$keys = Join-Path $saves 'keys.ini'
if (-not (Test-Path -LiteralPath $keys)) { [IO.File]::WriteAllText($keys, "# written by the app before the first start`r`nrenderer = pcsx2`r`n") }

$list = @('--disc', $disc1, '--disc2', $disc2, '--window', '--game-dir', (Join-Path $engine 'games\so3'),
          '--memcard', (Join-Path $saves 'StarOcean3.ps2'), '--no-record') + $extra
$line = ($list | ForEach-Object { '"' + $_ + '"' }) -join ' '
try {
$p = Start-Process -FilePath $exe -ArgumentList $line -WorkingDirectory $engine -PassThru -NoNewWindow `
  -RedirectStandardError (Join-Path $logs 'game.log') -RedirectStandardOutput (Join-Path $logs 'game-out.log')
$null = $p.Handle   # keeps ExitCode readable
$p.WaitForExit()
} catch {
  [IO.File]::WriteAllText((Join-Path $logs 'launch.log'), "$_")
  Write-Host "The game could not be started: $_"; exit 123
}
exit $p.ExitCode
