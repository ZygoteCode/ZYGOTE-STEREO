<#
.SYNOPSIS
    Packages the Release build into the distributable archive under dist/.

.DESCRIPTION
    Produces, for version X.Y.Z:
      ZYGOTE-STEREO-vX.Y.Z-windows-x64-VST3.zip   "ZYGOTE STEREO.vst3" bundle + LICENSE + notices + INSTALL.txt
      SHA256SUMS.txt                                (LF line endings, as sha256sum -c expects)
    The version is read from the top-level CMakeLists.txt and checked against the VST3 moduleinfo.json.
#>
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

$cmake = Get-Content (Join-Path $root 'CMakeLists.txt') -Raw
if ($cmake -notmatch 'VERSION\s+(\d+\.\d+\.\d+)') { throw 'Cannot read the project version from CMakeLists.txt' }
$version = $matches[1]

$art = Join-Path $root 'build\release\Source\ZygoteStereo_artefacts\Release'
$vst3 = Join-Path $art 'VST3\ZYGOTE STEREO.vst3'
if (-not (Test-Path $vst3)) { throw "Missing build artefact: $vst3 (run scripts\build.ps1 first)" }

$moduleInfo = Get-Content (Join-Path $vst3 'Contents\Resources\moduleinfo.json') -Raw
if ($moduleInfo -notmatch [regex]::Escape("""Version"": ""$version""")) { throw "moduleinfo.json does not report version $version" }

$dist = Join-Path $root 'dist'
if (Test-Path $dist) { Remove-Item -Recurse -Force $dist }
New-Item -ItemType Directory -Path $dist | Out-Null

$install = @"
ZYGOTE STEREO $version - stereo imaging, repair, shaping, doubling and voice doubling
https://github.com/ZygoteCode/ZYGOTE-STEREO

VST3 installation (Windows 10/11 x64)
1. Copy the whole "ZYGOTE STEREO.vst3" folder to
   C:\Program Files\Common Files\VST3\
   (administrator rights are required for that folder).
2. Rescan plug-ins in your host. The plug-in appears as "ZYGOTE STEREO" by "ZygoteCode",
   category Fx | Spatial. Layouts: stereo -> stereo, mono -> stereo, mono -> mono.

Notes
- Zero latency, unless a look-ahead stage is switched on (LOOKAHEAD page); the host is told how much.
- The first page, ASSISTANT, listens to 10-30 seconds of your sound and proposes two settings; your choices are
  remembered in Documents\ZYGOTE STEREO\Assistant taste.json, on this computer only.
- Sessions and presets saved by earlier versions open with the engine they were made with.
- The binaries are not code-signed. No Visual C++ redistributable is required.
- Licence: GNU Affero General Public License v3.0 (LICENSE). The complete corresponding source code
  is available at https://github.com/ZygoteCode/ZYGOTE-STEREO (tag v$version).
  Third-party components: THIRD_PARTY_NOTICES.md.
"@

$stage = Join-Path $dist 'stage'
New-Item -ItemType Directory -Path $stage | Out-Null
Copy-Item -Recurse -Path $vst3 -Destination $stage
Copy-Item (Join-Path $root 'LICENSE') $stage
Copy-Item (Join-Path $root 'THIRD_PARTY_NOTICES.md') $stage
Set-Content -Path (Join-Path $stage 'INSTALL.txt') -Value $install -Encoding ascii
$zip = Join-Path $dist "ZYGOTE-STEREO-v$version-windows-x64-VST3.zip"
# bsdtar (tar.exe, built into Windows 10/11) writes standard '/' separators in the archive.
$names = @(Get-ChildItem $stage | ForEach-Object { $_.Name })
& "$env:SystemRoot\System32\tar.exe" -a -c -f $zip -C $stage @names
if ($LASTEXITCODE -ne 0) { throw "tar failed for $zip" }
Remove-Item -Recurse -Force $stage

$line = '{0}  {1}' -f (Get-FileHash -Algorithm SHA256 $zip).Hash.ToLower(), (Split-Path -Leaf $zip)
[System.IO.File]::WriteAllText((Join-Path $dist 'SHA256SUMS.txt'), "$line`n", (New-Object System.Text.UTF8Encoding $false))

Write-Host "Packaged ZYGOTE STEREO ${version}:"
Get-ChildItem $dist | ForEach-Object { '{0,-52} {1,10:N0} bytes' -f $_.Name, $_.Length }
