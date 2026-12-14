# MyCopies.ps1 - your copies of the course's fixits and MyTests.cpp files.
#
#   MyCopies.ps1 fixit 11a-the-name [-Fresh]     fixit\11a-the-name, from originals\fixit\11a-the-name
#   MyCopies.ps1 testing 52-the-name [-Fresh]    testing\52-the-name\MyTests.cpp, from originals\testing\52-the-name
#   MyCopies.ps1 all                             every fixit and every MyTests.cpp
#
# The course keeps its own versions in originals\, which git updates; you work in fixit\ and testing\, which git never
# touches, so a git pull cannot collide with your work. Each copy is made the first time it is needed. A stamp in
# fixit\.course\ or testing\.course\ holds the hashes of the course's files when your copy was made, so later runs can
# tell who changed what:
#   - the course changed it and you did not: your copy takes the new version, and this says so;
#   - the course changed it and so did you: yours is kept and used, and this says how to take the new one (-Fresh,
#     which first moves yours to fixit\.old\ or testing\.old\);
#   - only you changed it: nothing to say.
# FixIt.bat, JudgeTests.bat, OpenCourse.bat and GetNewLessons.bat call this; you do not need to.
param(
    [Parameter(Position = 0)] [string] $What = 'all',
    [Parameter(Position = 1)] [string] $Name = '',
    [switch] $Fresh
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)

# A build folder and the picture a shader check leaves are outputs, never your work or the course's.
function Test-Output([string] $rel) { return ($rel -match '^build(\\|$)') -or ($rel -eq '.frg_check.png') }

# "relative path <TAB> SHA-256" for each file under $dir (only the names in $only, if given), sorted.
function Get-Stamp([string] $dir, [string[]] $only) {
    if (-not (Test-Path -LiteralPath $dir)) { return '' }
    $base = (Resolve-Path -LiteralPath $dir).ProviderPath.TrimEnd('\') + '\'
    $lines = foreach ($f in Get-ChildItem -LiteralPath $dir -Recurse -File -Force) {
        $rel = $f.FullName.Substring($base.Length)
        if (Test-Output $rel) { continue }
        if ($only -and ($only -notcontains $rel)) { continue }
        $rel + "`t" + (Get-FileHash -LiteralPath $f.FullName -Algorithm SHA256).Hash
    }
    return (@($lines) | Sort-Object) -join "`n"
}

function Write-Stamp([string] $file, [string] $text) {
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $file) | Out-Null
    [IO.File]::WriteAllText($file, $text)
}

# The first free <base>-N under $oldDir.
function Get-OldPlace([string] $oldDir, [string] $base) {
    $n = 1
    while (Test-Path -LiteralPath (Join-Path $oldDir "$base-$n")) { $n++ }
    return (Join-Path $oldDir "$base-$n")
}

# One copy. $kind 'fixit': the whole folder is yours. $kind 'testing': only MyTests.cpp is; the rest of the folder
# (judge.txt, subject\, planted\) is the course's and stays tracked.
function Sync-One([string] $kind, [string] $name, [bool] $fresh) {
    $src = Join-Path $Root "originals\$kind\$name"
    if (-not (Test-Path -LiteralPath $src)) { throw "There is no originals\$kind\$name." }
    $work = Join-Path $Root "$kind\$name"
    $stampFile = Join-Path $Root "$kind\.course\$name.txt"
    $label = if ($kind -eq 'fixit') { 'fixit ' + $name.Split('-')[0] } else { 'the tests of Lesson ' + $name.Split('-')[0] }
    $shown = if ($kind -eq 'fixit') { "fixit\$name" } else { "testing\$name\MyTests.cpp" }
    $only = if ($kind -eq 'testing') { @('MyTests.cpp') } else { $null }
    $tool = if ($kind -eq 'fixit') { 'FixIt.bat ' + $name.Split('-')[0] } else { 'JudgeTests.bat ' + [int]$name.Split('-')[0] }

    $mine = if ($kind -eq 'fixit') { $work } else { Join-Path $work 'MyTests.cpp' }
    if ($fresh -and (Test-Path -LiteralPath $mine)) {
        $old = Get-OldPlace (Join-Path $Root "$kind\.old") $name
        New-Item -ItemType Directory -Force -Path $old | Out-Null
        if ($kind -eq 'fixit') {
            foreach ($i in Get-ChildItem -LiteralPath $work -Force) { Move-Item -LiteralPath $i.FullName -Destination $old }
            Remove-Item -LiteralPath $work -Recurse -Force
        } else {
            Move-Item -LiteralPath $mine -Destination $old
        }
        Write-Host "  Your copy of $label is now in $($old.Substring($Root.Length + 1)); the course's version takes its place."
    }

    $course = Get-Stamp $src $only
    $copy = {
        if ($kind -eq 'fixit') {
            New-Item -ItemType Directory -Force -Path $work | Out-Null
            Copy-Item -Path (Join-Path $src '*') -Destination $work -Recurse -Force
        } else {
            Copy-Item -LiteralPath (Join-Path $src 'MyTests.cpp') -Destination $mine -Force
        }
        Write-Stamp $stampFile $course
    }

    # A fixit folder holding only outputs (build\ left by a run, its sources gone with a pull) is no copy at all.
    if (($kind -eq 'fixit') -and (Test-Path -LiteralPath $mine) -and ((Get-Stamp $work $only) -eq '')) {
        Remove-Item -LiteralPath $work -Recurse -Force
    }
    if (-not (Test-Path -LiteralPath $mine)) {
        & $copy
        return 0
    }
    $yours = Get-Stamp $work $only
    if (-not (Test-Path -LiteralPath $stampFile)) {
        # A copy from before the course kept its own versions in originals\: from now on it counts as yours.
        Write-Stamp $stampFile $course
        if ($yours -ne $course) {
            Write-Host "  $shown is yours from before; it differs from the course's current version. If it does not build,"
            Write-Host "  $tool --fresh takes the course's version (yours is kept in $kind\.old\)."
        }
        return 0
    }
    $then = [IO.File]::ReadAllText($stampFile)
    if ($course -eq $then) { return 0 }                       # the course has not changed it
    if ($yours -eq $then) {                                   # it has, and you had not touched yours
        if ($kind -eq 'fixit') {
            foreach ($i in Get-ChildItem -LiteralPath $work -Force) {
                if (-not (Test-Output $i.Name)) { Remove-Item -LiteralPath $i.FullName -Recurse -Force }
            }
        }
        & $copy
        Write-Host "  The course has updated $label. You had not changed your copy, so it now has the new version."
        return 0
    }
    if ($yours -eq $course) { Write-Stamp $stampFile $course; return 0 }   # you made the same change the course did
    Write-Host "  The course has updated $label since your copy was made, and you have changed your copy: yours is used."
    Write-Host "  To take the course's new version instead: $tool --fresh (your copy moves to $kind\.old\)."
    return 0
}

function Get-Names([string] $kind) {
    $dir = Join-Path $Root "originals\$kind"
    if (-not (Test-Path -LiteralPath $dir)) { return @() }
    return @(Get-ChildItem -LiteralPath $dir -Directory | ForEach-Object { $_.Name } | Sort-Object)
}

try {
    switch ($What) {
        'fixit'   { exit (Sync-One 'fixit' $Name $Fresh.IsPresent) }
        'testing' { exit (Sync-One 'testing' $Name $Fresh.IsPresent) }
        'all' {
            foreach ($k in 'fixit', 'testing') { foreach ($n in Get-Names $k) { [void](Sync-One $k $n $false) } }
            exit 0
        }
        default { Write-Host '  Usage: MyCopies.ps1 fixit NAME [-Fresh] | testing NAME [-Fresh] | all'; exit 2 }
    }
} catch {
    Write-Host "  MyCopies: $($_.Exception.Message)"
    exit 1
}
