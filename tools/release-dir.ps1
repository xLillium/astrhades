# Use the version in the built executable so old packages remain available.
$root = (Get-Item -LiteralPath (Join-Path $PSScriptRoot '..')).FullName
$version = (Get-Item -LiteralPath (Join-Path $root 'bin\AshenVow.exe') -ErrorAction Stop).VersionInfo.ProductVersion
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'Build the versioned Windows executable with Build.bat first.' }
Join-Path $root "release\v$version"
