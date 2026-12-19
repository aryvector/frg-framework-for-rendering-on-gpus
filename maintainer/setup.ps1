<#
  setup.ps1: sets up the FRG maintainer toolchain in work\toolchain (git ignores work\). Run once after cloning,
  from any folder, in Windows PowerShell:
      powershell -ExecutionPolicy Bypass -File maintainer\setup.ps1
  Then, in Git Bash, `source maintainer/env.sh` before every maintainer command (maintainer/README.md).

  Needs installed first (it checks each and stops with what is missing): Visual Studio Build Tools with the C++
  workload, Vulkan SDK 1.4.357, Python 3.14, Git for Windows (Git Bash), CMake. Downloads, each checked against the
  SHA-256 below (nothing else is fetched, and no binary is in the repo):
    - Mesa 25.2.8 for Windows (mesa-dist-win), for lavapipe, the only Vulkan device the pages were measured on;
    - FriBiDi 1.0.18 (MSYS2), the DLL Pillow's text layout needs to measure the figures as they were measured;
    - DejaVu fonts 2.37 (DejaVuSansMono.ttf); Noto Sans comes from maintainer\toolchain\fonts.
  -Into DIR puts the toolchain elsewhere (a test); env.sh then needs FRG_TOOLCHAIN=DIR. Safe to rerun: what is there
  and checked is kept.
#>
param([string]$Into)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'          # Invoke-WebRequest is many times slower with its progress bar
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$M = $PSScriptRoot
$Repo = Split-Path $M -Parent
if (-not $Into) { $Into = Join-Path $Repo 'work\toolchain' }
$Into = [IO.Path]::GetFullPath($Into)
$Dl = Join-Path $Into 'downloads'
$Tar = Join-Path $env:SystemRoot 'System32\tar.exe'   # Windows' own bsdtar: reads .7z, .zip and .tar.zst

$Fetch = @(
    @{ Name = 'mesa';    File = 'mesa3d-25.2.8-release-msvc.7z'
       Url = 'https://github.com/pal1000/mesa-dist-win/releases/download/25.2.8/mesa3d-25.2.8-release-msvc.7z'
       Sha = 'e47cfe0be35f0c40c3d488c0e965d10656154ed55cfdfe4f4d79d4395672dc02' },
    @{ Name = 'fribidi'; File = 'mingw-w64-x86_64-fribidi-1.0.18-1-any.pkg.tar.zst'
       Url = 'https://mirror.msys2.org/mingw/mingw64/mingw-w64-x86_64-fribidi-1.0.18-1-any.pkg.tar.zst'
       Sha = '0855a60a2060e2d07d71531839fcd05ef75043c93b8feeede2087533c5bc9b64' },
    @{ Name = 'dejavu';  File = 'dejavu-fonts-ttf-2.37.zip'
       Url = 'https://github.com/dejavu-fonts/dejavu-fonts/releases/download/version_2_37/dejavu-fonts-ttf-2.37.zip'
       Sha = '7576310b219e04159d35ff61dd4a4ec4cdba4f35c00e002a136f00e96a908b0a' }
)

function Say($text) { Write-Host "setup: $text" }

# 1. What must be installed already
$missing = @()
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = $null
if (Test-Path $vswhere) {
    $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
}
if (-not $vs) { $missing += 'Visual Studio Build Tools with "Desktop development with C++" (no install with the C++ tools found)' }
$sdk = if ($env:VULKAN_SDK) { $env:VULKAN_SDK } else { 'C:\VulkanSDK\1.4.357.0' }
if (-not (Test-Path (Join-Path $sdk 'Bin\glslangValidator.exe'))) { $missing += "Vulkan SDK 1.4.357 (not found at $sdk)" }
elseif ($sdk -notmatch '1\.4\.357') { Say "note: VULKAN_SDK is $sdk; the pages were measured with 1.4.357" }
$py = $null
foreach ($c in @('C:\Python314\python.exe', "$env:LOCALAPPDATA\Programs\Python\Python314\python.exe")) {
    if (Test-Path $c) { $py = $c; break }
}
if (-not $py -and (Get-Command py -ErrorAction SilentlyContinue)) {
    $p = & py -3.14 -c 'import sys; print(sys.executable)' 2>$null
    if ($LASTEXITCODE -eq 0 -and $p) { $py = $p.Trim() }
}
if (-not $py) { $missing += 'Python 3.14 (python.org installer)' }
$gitbash = Join-Path $env:ProgramFiles 'Git\bin\bash.exe'
if (-not (Test-Path $gitbash)) { $missing += 'Git for Windows (Git Bash)' }
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) { $missing += 'CMake on PATH' }
if ($missing.Count) {
    Say 'install these first, then run setup.ps1 again:'
    $missing | ForEach-Object { Write-Host "  - $_" }
    exit 1
}
Say "Visual Studio: $vs"
Say "Vulkan SDK: $sdk; Python: $py"

New-Item -ItemType Directory -Force $Into, $Dl, (Join-Path $Into 'bin'), (Join-Path $Into 'fonts'),
    (Join-Path $Into 'no-implicit-layers') | Out-Null   # no-implicit-layers stays empty: env.sh points the loader at it

# 2. Downloads, checked
foreach ($f in $Fetch) {
    $path = Join-Path $Dl $f.File
    if (-not (Test-Path $path) -or (Get-FileHash $path -Algorithm SHA256).Hash -ne $f.Sha.ToUpper()) {
        Say "downloading $($f.File)"
        Invoke-WebRequest -UseBasicParsing -Uri $f.Url -OutFile $path
        $h = (Get-FileHash $path -Algorithm SHA256).Hash
        if ($h -ne $f.Sha.ToUpper()) { Remove-Item $path; throw "$($f.File): SHA-256 $h, expected $($f.Sha)" }
    }
    $f.Path = $path
}
$mesa = Join-Path $Into 'mesa-25.2.8'
if (-not (Test-Path (Join-Path $mesa 'x64\lvp_icd.x86_64.json'))) {
    New-Item -ItemType Directory -Force $mesa | Out-Null
    & $Tar -xf $Fetch[0].Path -C $mesa x64; if ($LASTEXITCODE) { throw 'Mesa: tar failed' }
}
$tmp = Join-Path $Dl 'x'
if (Test-Path $tmp) { Remove-Item -Recurse -Force $tmp }
New-Item -ItemType Directory $tmp | Out-Null
& $Tar -xf $Fetch[1].Path -C $tmp mingw64/bin/libfribidi-0.dll; if ($LASTEXITCODE) { throw 'FriBiDi: tar failed' }
Copy-Item (Join-Path $tmp 'mingw64\bin\libfribidi-0.dll') (Join-Path $Into 'bin') -Force
& $Tar -xf $Fetch[2].Path -C $tmp dejavu-fonts-ttf-2.37/ttf/DejaVuSansMono.ttf dejavu-fonts-ttf-2.37/LICENSE
if ($LASTEXITCODE) { throw 'DejaVu: tar failed' }
Copy-Item (Join-Path $tmp 'dejavu-fonts-ttf-2.37\ttf\DejaVuSansMono.ttf') (Join-Path $Into 'fonts') -Force
Copy-Item (Join-Path $tmp 'dejavu-fonts-ttf-2.37\LICENSE') (Join-Path $Into 'fonts\LICENSE-DejaVu.txt') -Force
Remove-Item -Recurse -Force $tmp
Copy-Item (Join-Path $M 'toolchain\fonts\*') (Join-Path $Into 'fonts') -Force

# 3. Python venv with the pinned packages; python3.exe beside python.exe (the tools' commands say python3)
$venvpy = Join-Path $Into 'venv\Scripts\python.exe'
if (-not (Test-Path $venvpy)) { Say 'making the venv'; & $py -m venv (Join-Path $Into 'venv'); if ($LASTEXITCODE) { throw 'venv failed' } }
& $venvpy -m pip install --disable-pip-version-check -q -r (Join-Path $M 'requirements.txt')
if ($LASTEXITCODE) { throw 'pip install failed' }
Copy-Item $venvpy (Join-Path $Into 'venv\Scripts\python3.exe') -Force

# 4. fc-match stand-in, built with the C++ tools found above
$env:PATH = (Split-Path $vswhere) + ';' + $env:PATH   # vcvars64.bat runs vswhere
$env:PYTHONDONTWRITEBYTECODE = '1'
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
$src = Join-Path $M 'toolchain\fc-match.cpp'
$exe = Join-Path $Into 'bin\fc-match.exe'
$obj = Join-Path $Dl 'fc-match.obj'
cmd /c "`"$vcvars`" >nul && cl /nologo /O2 /EHsc /std:c++17 `"$src`" /Fo:`"$obj`" /Fe:`"$exe`" >nul"
if ($LASTEXITCODE -or -not (Test-Path $exe)) { throw 'fc-match.exe did not build' }
Remove-Item $obj -ErrorAction SilentlyContinue

# 5. The MSVC environment for Git Bash (msvc.sh), written fresh
$msvc = Join-Path $Into 'msvc.sh'
if (Test-Path $msvc) { Remove-Item $msvc }
$env:PATH = (Split-Path $gitbash) + ';' + (Join-Path $env:ProgramFiles 'Git\usr\bin') + ';' + $env:PATH   # cygpath
& $venvpy (Join-Path $M 'toolchain\msvc_env.py') $msvc
if ($LASTEXITCODE) { throw 'msvc_env.py failed' }

# 6. Check: the repo's folders, a font answer, lavapipe's manifest
$env:PYTHONPATH = (Join-Path $M 'tools') + ';' + (Join-Path $M 'tools\shim')
& $venvpy (Join-Path $M 'tools\frgpaths.py'); if ($LASTEXITCODE) { throw 'frgpaths.py check failed' }
$font = & $exe -f '%{file}' sans-serif
if (-not (Test-Path $font)) { throw "fc-match answers $font, which does not exist" }
Say "fc-match sans-serif: $font"
Say "done: toolchain in $Into"
if ($Into -ne [IO.Path]::GetFullPath((Join-Path $Repo 'work\toolchain'))) { Say "env.sh needs: export FRG_TOOLCHAIN='$Into'" }
