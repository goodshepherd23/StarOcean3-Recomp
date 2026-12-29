# Only for a StarOcean3.exe that version 0.4.1 or older made: it starts this file. StarOcean3.cmd puts the new one in its place.
$cmd = Join-Path (Split-Path $PSScriptRoot) 'StarOcean3.cmd'
$quoted = @($args | ForEach-Object { '"' + $_ + '"' })
& $cmd @quoted
exit $LASTEXITCODE
