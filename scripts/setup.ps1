<#
Builds Star Ocean: Till the End of Time for Windows from your own two disc images (USA, .iso).
Nothing has to be installed first: the compiler and tools are downloaded into the data folder.

  1. checks both disc images
  2. downloads ps2-native-recomp at a fixed commit and applies .\patches
  3. downloads its portable tools (each checked against a SHA-256 by its own script)
  4. translates the game's program to C++ and builds it
  5. plays the title and the first scene once without a window or sound, so the code the game loads later is translated
     now and not during the player's first minutes

Nothing from the discs leaves your PC. "progress <0..1> <text>" lines are read by launchers.
#>
param([Parameter(Mandatory=$true)][string]$Disc1, [Parameter(Mandatory=$true)][string]$Disc2, [Parameter(Mandatory=$true)][string]$Data)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
$Root = Split-Path -Parent $PSScriptRoot
$RealData = $Data
. (Join-Path $PSScriptRoot 'stamp.ps1')
$stamp = Get-Stamp $Root
$Commit = $stamp.Split(' ')[0]

function Step($at, $text) { Write-Host ('progress ' + ([double]$at).ToString('0.00', [Globalization.CultureInfo]::InvariantCulture) + ' ' + $text) }

# The names in the top folder of an ISO 9660 image.
function Get-DiscFiles($path) {
  $f = [IO.File]::Open($path, 'Open', 'Read', 'ReadWrite')
  try {
    $b = New-Object byte[] 2048
    $f.Position = 16 * 2048
    if ($f.Read($b, 0, 2048) -ne 2048 -or [Text.Encoding]::ASCII.GetString($b, 1, 5) -ne 'CD001') { throw "$path is not a plain .iso disc image." }
    $lba = [BitConverter]::ToUInt32($b, 158); $size = [Math]::Min([BitConverter]::ToUInt32($b, 166), 65536)
    $d = New-Object byte[] $size
    $f.Position = [long]$lba * 2048
    $null = $f.Read($d, 0, $size)
    $at = 0
    while ($at -lt $size) {
      $n = $d[$at]
      if ($n -eq 0) { $at = ([Math]::Floor($at / 2048) + 1) * 2048; continue }
      [Text.Encoding]::ASCII.GetString($d, $at + 33, $d[$at + 32])
      $at += $n
    }
  } finally { $f.Dispose() }
}
function Test-Disc($path, $boot, $what) {
  if (-not (Test-Path -LiteralPath $path)) { throw "$what not found: $path" }
  $path = (Resolve-Path -LiteralPath $path).ProviderPath
  if (-not (@(Get-DiscFiles $path) -like "$boot*")) { throw "$path is not $what (USA): it has no $boot." }
  $path
}

Step 0.00 'Checking the disc images'
$Disc1 = Test-Disc $Disc1 'SLUS_204.88' 'disc 1'
$Disc2 = Test-Disc $Disc2 'SLUS_208.91' 'disc 2'
New-Item -ItemType Directory -Force $Data | Out-Null
$Data = Get-ShortData $RealData
if ($Data -ne $RealData) { Write-Host "The data folder has a long path, so it is used through $Data" }
New-Item -ItemType Directory -Force (Join-Path $Data 'logs') | Out-Null
$free = (New-Object IO.DriveInfo ([IO.Path]::GetPathRoot($RealData))).AvailableFreeSpace
$Engine = Join-Path $Data 'engine'
$stampFile = Join-Path $Engine 'so3-stamp.txt'
$patches = @(Get-ChildItem -LiteralPath (Join-Path $Root 'patches') -Filter '*.patch' | Sort-Object Name)
$have = (Test-Path -LiteralPath $stampFile) -and ((Get-Content -LiteralPath $stampFile -Raw).Trim() -eq $stamp)
if (-not $have -and $free -lt 5GB) { throw ('Setup needs about 5 GB free on that drive; {0:0.0} GB are free.' -f ($free / 1GB)) }

# What an earlier setup configured holds the paths of its time: made by another way to this folder, it starts over.
$wayFile = Join-Path $Data 'way.txt'
$way = if (Test-Path -LiteralPath $wayFile) { [IO.File]::ReadAllText($wayFile) } else { $RealData.TrimEnd('\') }
if ($way -ne $Data -and (Test-Path -LiteralPath "$Engine\build")) { Remove-Item -LiteralPath "$Engine\build" -Recurse -Force }
[IO.File]::WriteAllText($wayFile, $Data)

if (-not $have) {
  Step 0.02 'Downloading ps2-native-recomp'
  $zip = Join-Path $Data 'engine.zip'; $new = Join-Path $Data 'engine-new'
  if (Test-Path -LiteralPath $new) { Remove-Item -LiteralPath $new -Recurse -Force }
  New-Item -ItemType Directory $new | Out-Null
  Invoke-WebRequest -UseBasicParsing "https://github.com/exoteric33/ps2-native-recomp/archive/$Commit.zip" -OutFile $zip
  # relative names: tar.exe cannot take every letter in its arguments; -m because some drives refuse file times
  Push-Location -LiteralPath $Data
  try { & "$env:SystemRoot\System32\tar.exe" -xmf engine.zip -C engine-new --strip-components 1 } finally { Pop-Location }
  if ($LASTEXITCODE -ne 0) { throw 'Unpacking ps2-native-recomp failed.' }
  Remove-Item -LiteralPath $zip
  # An older version of this port: keep its downloaded tools and what was translated while playing, replace the rest (saves are not in
  # this folder). The game checks that each piece fits the new version and leaves out what does not. They wait in a folder of their own,
  # so nothing is lost when a step fails here (a file still in use, for example) and setup is run again.
  $wait = Join-Path $Data 'engine-kept'
  $kept = 'tools\portable', 'games\so3\vu0', 'games\so3\vu1', 'games\so3\vu1-live', 'games\so3\ee-live', 'games\so3\iop-live'
  function Move-Kept($from, $to) {
    foreach ($k in $kept) {
      if ((Test-Path -LiteralPath "$from\$k") -and -not (Test-Path -LiteralPath "$to\$k")) {
        New-Item -ItemType Directory -Force (Split-Path -Parent "$to\$k") | Out-Null
        [IO.Directory]::Move("$from\$k", "$to\$k")   # all of it or nothing; Move-Item leaves half of a folder that is in use
      }
    }
  }
  if (Test-Path -LiteralPath $Engine) {
    Move-Kept $Engine $wait
    Remove-Item -LiteralPath $Engine -Recurse -Force
  }
  Move-Item -LiteralPath $new $Engine
  if (Test-Path -LiteralPath $wait) {
    Move-Kept $wait $Engine
    Remove-Item -LiteralPath $wait -Recurse -Force
  }
}

Step 0.08 'Downloading the compiler and tools (about 300 MB)'
$Tools = Join-Path $Engine 'tools\portable'
& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Engine 'scripts\portable.ps1') -Dir $Tools
if ($LASTEXITCODE -ne 0) { throw 'Fetching the tools failed. Check the internet connection and run setup again.' }

if (-not $have) {
  Step 0.30 'Applying the Star Ocean 3 changes'
  $env:GIT_CEILING_DIRECTORIES = "$Data;$RealData"    # never treat a repository around this folder as the target
  Push-Location -LiteralPath $Engine
  try {
    foreach ($p in $patches) {
      & "$Tools\mingit\cmd\git.exe" apply --whitespace=nowarn $p.FullName
      if ($LASTEXITCODE -ne 0) { throw "$($p.Name) does not apply." }
    }
  } finally { Pop-Location }
  if (-not (Test-Path -LiteralPath "$Engine\runtime\src\disc_swap.cpp")) { throw 'The Star Ocean 3 changes were not applied.' }
  [IO.File]::WriteAllText($stampFile, $stamp)
}
$game = Join-Path $Engine 'games\so3'
New-Item -ItemType Directory -Force $game | Out-Null
if (-not (Test-Path -LiteralPath "$game\entries.txt")) { Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'entries.txt') "$game\entries.txt" }

# The build script keeps the image and program of an earlier setup when it finds them: this one may use another image.
# disc.iso is only a second name of the player's file, or not there.
foreach ($old in "$game\disc.iso", "$game\disc") { if (Test-Path -LiteralPath $old) { Remove-Item -LiteralPath $old -Recurse -Force } }
$builtFile = Join-Path $Data 'built.json'
if (Test-Path -LiteralPath $builtFile) { Remove-Item -LiteralPath $builtFile }   # written again when this setup is through

Step 0.32 'Translating and building the game (several minutes)'
# The engine's own env.ps1 leaves only its tools and Windows on the PATH. It runs in a child so this process keeps its environment.
$log = Join-Path $Data 'logs\build.log'
$child = @'
$ErrorActionPreference = 'Continue'; $ProgressPreference = 'SilentlyContinue'
try { [Console]::OutputEncoding = New-Object Text.UTF8Encoding $false } catch {}
. (Join-Path $env:SO3_TOOLS 'env.ps1') -Quiet -Keep 'PS2_JOBS','SO3_ENGINE','SO3_DISC1'
Set-Location -LiteralPath $env:SO3_ENGINE
$at = 0.32
$env:SO3_DISC1 = $env:SO3_DISC1 -replace '\\','/'
& bash.exe -c 'exec bash scripts/port.sh so3 \"$SO3_DISC1\" --native-only --no-explore' 2>&1 | ForEach-Object {
  $l = "$_"; $l
  if ($l -match '^\[(\d+)/(\d+)\]') { $f = [int]$matches[1] / [int]$matches[2]; $n = [Math]::Round(0.33 + 0.27 * $f, 2); if ($n -ne $at) { $at = $n; "progress $($n.ToString([Globalization.CultureInfo]::InvariantCulture)) Building the game" } }
}
exit $LASTEXITCODE
'@
$env:SO3_TOOLS = $Tools; $env:SO3_ENGINE = $Engine; $env:SO3_DISC1 = $Disc1
$encoded = [Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes($child))
& powershell -NoProfile -ExecutionPolicy Bypass -EncodedCommand $encoded | Tee-Object -FilePath $log
if ($LASTEXITCODE -ne 0) { throw "The build failed; see $log" }
$exe = Join-Path $Engine 'build\native-so3\ps2run.exe'
if (-not (Test-Path -LiteralPath $exe)) { throw "The build made no program; see $log" }
if (Test-Path -LiteralPath "$game\disc.iso") { Remove-Item -LiteralPath "$game\disc.iso" -Force }   # the game plays from the player's own file

# The warm-up. It only fills the translation cache: when it fails or runs out of time, the game translates the rest while it is played.
$warmMark = Join-Path $Engine 'so3-warm.txt'
$route = Join-Path $PSScriptRoot 'warmup.txt'
$warmStamp = $stamp + ' ' + (Get-FileHash -LiteralPath $route -Algorithm SHA256).Hash
if (-not ((Test-Path -LiteralPath $warmMark) -and [IO.File]::ReadAllText($warmMark).Trim() -eq $warmStamp)) {
  Step 0.62 'Preparing the first scenes (up to ten minutes)'
  $card = Join-Path $Data 'logs\warmup.ps2'
  # warmup.txt: the buttons from New Game through the hotel and the beach to the first battle and the menu
  $frames = 30000
  $list = @('--disc', $Disc1, '--disc2', $Disc2, '--game-dir', $game, '--memcard', $card, '--frames', $frames, '--no-record')
  foreach ($press in Get-Content -LiteralPath $route) { if ($press.Trim()) { $list += '--press', $press.Trim() } }
  $line = ($list | ForEach-Object { '"' + $_ + '"' }) -join ' '
  $names = 'PS2_EE_LIVE', 'PS2_VU_LIVE', 'PS2_IOP_LIVE', 'PS2_GS'
  $old = @{}; foreach ($n in $names) { $old[$n] = [Environment]::GetEnvironmentVariable($n) }
  $shaders = Join-Path $Data 'logs\gs-cache'; $own = Join-Path $Data 'saves\gs-cache'
  try {
    if (Test-Path -LiteralPath $own) {
      if (Test-Path -LiteralPath $shaders) { Remove-Item -LiteralPath $shaders -Recurse -Force }
      Copy-Item -LiteralPath $own $shaders -Recurse
    }
    foreach ($n in $names) { [Environment]::SetEnvironmentVariable($n, '1') }
    $env:PS2_GS = 'pcsx2'
    $warmLog = Join-Path $Data 'logs\warmup.log'
    $w = Start-Process -FilePath $exe -ArgumentList $line -WorkingDirectory $Engine -PassThru -NoNewWindow `
      -RedirectStandardError $warmLog -RedirectStandardOutput (Join-Path $Data 'logs\warmup-out.log')
    $null = $w.Handle
    $begin = Get-Date; $late = $false
    while (-not $w.WaitForExit(5000)) {
      $s = ((Get-Date) - $begin).TotalSeconds
      if ($s -gt 900) { $late = $true; $w.Kill(); $w.WaitForExit(); break }   # a slow PC: what is done by now is kept, that will do
      Step (0.62 + 0.35 * (1 - [Math]::Exp(-$s / 250))) 'Preparing the first scenes (up to ten minutes)'
    }
    if ($late -or $w.ExitCode -eq 0) { [IO.File]::WriteAllText($warmMark, $warmStamp) }
    else { Write-Host "The warm-up stopped early (code $($w.ExitCode)); the game will translate the rest while you play. See $warmLog" }
  } catch { Write-Host "The warm-up did not run: $($_.Exception.Message)" }
  finally { foreach ($n in $names) { [Environment]::SetEnvironmentVariable($n, $old[$n]) } }
  Remove-Item -LiteralPath $card, "$card.lock" -ErrorAction SilentlyContinue
  # The shaders made on the way are of use in the game as well: the new file holds the player's own ones, too (copied before the start).
  try {
    if (Test-Path -LiteralPath $shaders) {
      New-Item -ItemType Directory -Force $own | Out-Null
      foreach ($f in Get-ChildItem -LiteralPath $shaders -File) { Copy-Item -LiteralPath $f.FullName "$own.new" -Force; Move-Item -LiteralPath "$own.new" (Join-Path $own $f.Name) -Force }
    }
  } catch { Write-Host "The shaders were not copied: $($_.Exception.Message)" }
}

# A small StarOcean3.exe next to StarOcean3.cmd, for launchers and shortcuts that want an .exe.
& "$Tools\llvm-mingw\bin\clang.exe" -O2 -municode -mwindows -static (Join-Path $PSScriptRoot 'starter.c') -o (Join-Path $Root 'StarOcean3.exe')
if ($LASTEXITCODE -ne 0) { Write-Host 'StarOcean3.exe could not be made; StarOcean3.cmd works the same.' }

$json = @{ disc1 = $Disc1; disc2 = $Disc2; engine = $stamp } | ConvertTo-Json
[IO.File]::WriteAllText($builtFile, $json)
Step 1.00 'Done'
