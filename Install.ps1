[CmdletBinding()]
param([string]$GameDirectory)
$ErrorActionPreference = 'Stop'
if (!$GameDirectory) {
    $key = 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\Steam App 5275590'
    $GameDirectory = (Get-ItemProperty -LiteralPath $key -ErrorAction SilentlyContinue).InstallLocation
    if (!$GameDirectory) { throw 'Run Install.cmd -GameDirectory with the Dirt Town folder in quotes.' }
}
$game = (Resolve-Path -LiteralPath $GameDirectory).Path
$exe = Join-Path $game 'dirttown.exe'
if (Get-Process -Name dirttown -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $exe }) {
    throw 'Close Dirt Town and run the installer again.'
}
$builds = @{
    'D5D5657287BD2B4AF0D50043383CDAE79B471DFB2A3B7A1C868B30AB93712AE8' = '27678834'
    'D89A27086E3216095316DE691B247A2F03C538CCD04F6EC7AAA48A646BDB8876' = '27634278'
    '6161434FDF27273DC8DF018DA12A4FA0EE2C0E48658223E863AA693CC386D0C6' = '27601761'
    '9F02CD8C62056B51927AFB3ED1F094F2FFA8D0E5589C74083D604A2231CC906C' = '27535554'
}
$build = $builds[(Get-FileHash -LiteralPath $exe).Hash]
if (!$build) { throw 'This release supports Dirt Town builds 27678834, 27634278, 27601761 and 27535554.' }
$loader = (Get-Item -LiteralPath (Join-Path $game 'version.dll') -ErrorAction SilentlyContinue).VersionInfo
if ($loader.ProductName -ne 'Dirt Town Mod Loader' -or [version]$loader.FileVersion -lt [version]'4.1.6') {
    throw 'Install Dirt Town Mod Loader 4.1.6 or newer first. See https://github.com/veilednet/DirtTownModLoader/releases'
}
$mods = Join-Path $game 'mods'
if (Test-Path -LiteralPath (Join-Path $mods 'CustomGradeProfiles')) {
    throw 'Move the extracted CustomGradeProfiles folder outside mods first. It takes precedence over the ZIP.'
}
$source = Join-Path $PSScriptRoot 'CustomGradeProfiles.zip'
$target = Join-Path $mods 'CustomGradeProfiles.zip'
$hash = (Get-FileHash -LiteralPath $source).Hash
[IO.Directory]::CreateDirectory($mods) | Out-Null
if (!(Test-Path -LiteralPath $target) -or (Get-FileHash -LiteralPath $target).Hash -ne $hash) {
    Copy-Item -LiteralPath $source -Destination $target -Force
}
if ((Get-FileHash -LiteralPath $target).Hash -ne $hash) { throw 'ZIP verification failed.' }
Write-Host "Custom Grade Profiles installed for $build. Alt+1 through Alt+9 save presets. V opens Hold offset by default."
