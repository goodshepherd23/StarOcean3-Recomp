# The engine commit and the hashes of .\patches: what a build was made from. Dot-sourced by setup.ps1 and launch.ps1.
function Get-Stamp($root) {
  $commit = [IO.File]::ReadAllText((Join-Path $root 'scripts\engine.txt')).Trim()
  $sha = [Security.Cryptography.SHA256]::Create()
  $hashes = foreach ($p in ([IO.Directory]::GetFiles((Join-Path $root 'patches'), '*.patch') | Sort-Object)) {
    [BitConverter]::ToString($sha.ComputeHash([IO.File]::ReadAllBytes($p))).Replace('-', '')
  }
  (@($commit) + @($hashes)) -join ' '
}
