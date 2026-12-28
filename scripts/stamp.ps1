# The engine commit and the hashes of .\patches: what a build was made from. Dot-sourced by setup.ps1 and launch.ps1.
function Get-Stamp($root) {
  $commit = [IO.File]::ReadAllText((Join-Path $root 'scripts\engine.txt')).Trim()
  $sha = [Security.Cryptography.SHA256]::Create()
  $hashes = foreach ($p in ([IO.Directory]::GetFiles((Join-Path $root 'patches'), '*.patch') | Sort-Object)) {
    [BitConverter]::ToString($sha.ComputeHash([IO.File]::ReadAllBytes($p))).Replace('-', '')
  }
  (@($commit) + @($hashes)) -join ' '
}

# The build tools stop at paths of 250 characters (CMake's objects, 126 below engine\) and Windows at 260 (unpacking the tools needs 144).
# A launcher's folder can be too deep
# for that (Quiver's own is, with a user name of eight letters). Such a data folder is then used through a link with a short name: the files
# stay where they are, only the way to them is shorter. Dot-sourced by setup.ps1 and launch.ps1; both must get the same answer.
# Returns the folder itself when it is short enough. Throws when no short way can be made and Windows still has its old limit.
function Test-LongPaths {
  try { 1 -eq (Get-ItemProperty -LiteralPath 'HKLM:\SYSTEM\CurrentControlSet\Control\FileSystem' -ErrorAction Stop).LongPathsEnabled } catch { $false }
}
function Get-ShortData($data, $links = '', $longPaths = (Test-LongPaths)) {
  $data = $data.TrimEnd('\')
  if ($data.Length -le 70) { return $data }
  $local = [Environment]::GetFolderPath('LocalApplicationData')   # empty when the folder cannot be reached
  if (-not $links -and $local) { $links = [IO.Path]::Combine($local, 'SO3Recomp') }
  $sha = [Security.Cryptography.SHA256]::Create()
  $id = [BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::Unicode.GetBytes($data.ToLowerInvariant())), 0, 4).Replace('-', '').ToLowerInvariant()
  # beside the user's other program data; at the top of the data folder's drive when that is too deep as well
  foreach ($folder in $links, (Join-Path ([IO.Path]::GetPathRoot($data)) 'SO3Recomp')) {
    if ($data.Length -gt 150) { break }   # the compiler finds its own folder behind the link, and its headers need 106 more
    # an apostrophe (a user named O'Brien): Git's bash then goes back to the real folder
    if (-not $folder -or $folder.Length -gt 61 -or $folder -match "[;%\[\]']" -or $folder.StartsWith('\\')) { continue }
    $link = Join-Path $folder $id
    try {
      [IO.Directory]::CreateDirectory($data) | Out-Null
      [IO.Directory]::CreateDirectory($folder) | Out-Null
      $there = Get-Item -LiteralPath $link -Force -ErrorAction SilentlyContinue
      if ($there -and $there.LinkType -eq 'Junction' -and @($there.Target)[0] -ne $data) { [IO.Directory]::Delete($link); $there = $null }   # only the link
      if (-not $there) { New-Item -ItemType Junction -Path $link -Target $data -ErrorAction Stop | Out-Null }
      # does it lead there? A file made on one side must be seen on the other
      $probe = "link-$PID.tmp"
      [IO.File]::WriteAllText((Join-Path $data $probe), '')
      $leads = [IO.File]::Exists((Join-Path $link $probe))
      [IO.File]::Delete((Join-Path $data $probe))
      if ($leads) { return $link }
    } catch { }
  }
  if ($data.Length -le 90 -or $longPaths) { return $data }
  throw "The game's folder is too deep for the build tools (Windows stops at 260 characters): $data`nPlease choose a shorter games folder in your launcher's settings, for example C:\Games, and install the game again."
}
