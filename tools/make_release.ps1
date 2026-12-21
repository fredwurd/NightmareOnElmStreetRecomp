# Build (optimized release profile) and package A Nightmare on Elm Street Recomp
# for RecompLauncher. No ROM, save, config or log is put in the archive.
# Usage:
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools/make_release.ps1 `
#       -Rom "C:\path\to\Nightmare on Elm Street, A (USA).nes" [-SkipBuild]
param(
    [Parameter(Mandatory)][string]$Rom,
    [string]$BuildDir = 'build_release',
    [string]$OutputDirectory = 'release',
    [switch]$SkipBuild,
    [int]$Jobs = 4
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$engine = Join-Path $root 'nesrecomp'
$ui = Join-Path $root 'recomp-ui'
$target = 'NightmareOnElmStreetRecomp'
$archive = "$target-windows-x64.zip"
$readmePath = Join-Path $root 'README.md'
$out = if ([IO.Path]::IsPathRooted($OutputDirectory)) { $OutputDirectory } else { Join-Path $root $OutputDirectory }

if (-not (Test-Path -LiteralPath $Rom)) { throw "ROM not found: $Rom" }

if (-not $SkipBuild) {
    $buildArgs = @{
        ProjectRoot = $root
        Rom = $Rom
        BuildDir = $BuildDir
        EngineRoot = $engine
        RecompUi = $ui
        CMakeArgs = @("-DNESRECOMP_ROM=$Rom", "-DNESRECOMP_RECOMP_UI=$ui", "-DRECOMP_PERSISTENCE_ZLIB=BUNDLED")
        BuildProfile = 'release'
        Jobs = $Jobs
    }
    & (Join-Path $engine 'tools/build_cycle_windows.ps1') @buildArgs
}

$build = if ([IO.Path]::IsPathRooted($BuildDir)) { $BuildDir } else { Join-Path $root $BuildDir }
$cachePath = Join-Path $build 'CMakeCache.txt'
if (-not (Test-Path -LiteralPath $cachePath)) { throw "No configured build tree at $build" }
$cache = Get-Content -LiteralPath $cachePath -Raw

$additional = @{
    'recomplauncher.json' = Join-Path $root 'recomplauncher.json'
    'achievements.json' = Join-Path $root 'achievements.json'
    'licenses/RecompAchievements-LICENSE.txt' = Join-Path $root 'third_party/RecompAchievements/LICENSE'
    'licenses/rcheevos-LICENSE.txt' = Join-Path $root 'third_party/RecompAchievements/sdk/third_party/rcheevos/LICENSE'
    'licenses/cJSON-LICENSE.txt' = Join-Path $root 'third_party/RecompAchievements/sdk/third_party/cjson/LICENSE'
}
$readme = Get-Content -LiteralPath $readmePath -Raw -Encoding UTF8
$packager = Join-Path $engine 'tools/package_cycle_windows.ps1'
$compilerMatch = [regex]::Match($cache, '(?m)^CMAKE_CXX_COMPILER:[^=]*=(.*?)\r?$')
$compiler = if ($compilerMatch.Success) { $compilerMatch.Groups[1].Value.Trim() } else { '' }
$compilerBin = if ($compiler) { Split-Path -Parent $compiler } else { '' }
$packageArgs = @{
    ProjectRoot = $root
    Target = $target
    Title = 'A Nightmare on Elm Street'
    BuildDir = $build
    ArchiveName = $archive
    Rom = $Rom
    EngineRoot = $engine
    RecompUi = $ui
    OutputDirectory = $out
    ReadmeText = $readme
    AdditionalFiles = $additional
    GameNotes = 'Requires your own A Nightmare on Elm Street (USA) ROM (payload CRC32 DA2CB59A). Not included.'
    SkipBuild = $true
    Jobs = $Jobs
}

# Recent MSYS2 puts the GCC runtime notices under gcc/ and libgcc/ instead of
# gcc-libs/. Build a small overlay prefix when that folder is missing and run
# a temporary packager copy that points at it. The submodule stays untouched.
if ($compiler) {
    $prefix = Split-Path -Parent (Split-Path -Parent $compiler)
    $gccLibs = Join-Path $prefix 'share/licenses/gcc-libs'
    if (-not (Test-Path -LiteralPath (Join-Path $gccLibs 'COPYING.RUNTIME'))) {
        $overlay = Join-Path $build 'package-license-prefix'
        $lic = Join-Path $prefix 'share/licenses'
        $dstGcc = Join-Path $overlay 'share/licenses/gcc-libs'
        New-Item -ItemType Directory -Path $dstGcc -Force | Out-Null
        Copy-Item -LiteralPath (Join-Path $lic 'gcc/COPYING.RUNTIME') -Destination (Join-Path $dstGcc 'COPYING.RUNTIME')
        Copy-Item -LiteralPath (Join-Path $lic 'gcc/COPYING3') -Destination (Join-Path $dstGcc 'COPYING3')
        $lgpl = Join-Path $lic 'libiconv/COPYING.LIB'
        if (-not (Test-Path -LiteralPath $lgpl)) { $lgpl = Join-Path $lic 'libquadmath/COPYING.LIB' }
        if (Test-Path -LiteralPath $lgpl) { Copy-Item -LiteralPath $lgpl -Destination (Join-Path $dstGcc 'COPYING.LIB') }
        Set-Content -LiteralPath (Join-Path $dstGcc 'README') -Value 'GNU GCC runtime libraries (libgcc, libstdc++) for MinGW-w64.' -Encoding ASCII
        foreach ($rel in 'libwinpthread/COPYING', 'SDL2/LICENSE.txt') {
            $src = Join-Path $lic $rel
            if (Test-Path -LiteralPath $src) {
                $dst = Join-Path $overlay "share/licenses/$rel"
                New-Item -ItemType Directory -Path (Split-Path -Parent $dst) -Force | Out-Null
                Copy-Item -LiteralPath $src -Destination $dst
            }
        }
        $localPackager = Join-Path $engine ("tools/package_cycle_windows_local_" + $PID + ".ps1")
        $text = Get-Content -LiteralPath $packager -Raw
        $targetLine = '$compilerPrefix = Split-Path -Parent (Split-Path -Parent $compiler)'
        if (-not $text.Contains($targetLine)) { throw 'Package script changed: cannot redirect GCC license prefix.' }
        $text = $text.Replace($targetLine, '$compilerPrefix = ' + "'" + $overlay + "'")
        [IO.File]::WriteAllText($localPackager, $text, (New-Object Text.UTF8Encoding $false))
        try {
            & $localPackager @packageArgs
        } finally {
            Remove-Item -LiteralPath $localPackager -ErrorAction SilentlyContinue
        }
    } else {
        & $packager @packageArgs
    }
} else {
    & $packager @packageArgs
}

# Check the finished archive for load-time DLL imports that are neither Windows
# system DLLs nor shipped in the archive. A system zlib would otherwise leave
# the game asking for zlib1.dll on machines without MSYS2 on PATH.
$objdump = if ($compilerBin) { Join-Path $compilerBin 'objdump.exe' } else { '' }
if ($objdump -and (Test-Path -LiteralPath $objdump)) {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zipPath = Join-Path $out $archive
    $checkDir = Join-Path ([IO.Path]::GetTempPath()) ('nm-depcheck-' + [guid]::NewGuid().ToString('N'))
    $sys32 = Join-Path $env:SystemRoot 'System32'
    try {
        [IO.Compression.ZipFile]::ExtractToDirectory($zipPath, $checkDir)
        $queue = New-Object System.Collections.Queue
        $seen = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)
        $queue.Enqueue("$target.exe")
        while ($queue.Count -gt 0) {
            $name = [string]$queue.Dequeue()
            if (-not $seen.Add($name)) { continue }
            $path = Join-Path $checkDir $name
            if (-not (Test-Path -LiteralPath $path)) { throw "Release package is missing runtime file: $name" }
            $imports = & $objdump -p $path 2>$null
            foreach ($line in $imports) {
                if ($line -match 'DLL Name:\s*(\S+)') {
                    $dep = $Matches[1]
                    if ($dep -match '^(api-ms-win-|ext-ms-win-)') { continue }
                    if (Test-Path -LiteralPath (Join-Path $sys32 $dep)) { continue }
                    if (-not (Test-Path -LiteralPath (Join-Path $checkDir $dep))) {
                        throw "Release package is missing runtime DLL: $dep (needed by $name). Rebuild with -DRECOMP_PERSISTENCE_ZLIB=BUNDLED."
                    }
                    $queue.Enqueue($dep)
                }
            }
        }
        Write-Host ('Dependency check passed: ' + ($seen -join ', '))
    } catch {
        Remove-Item -LiteralPath $zipPath -Force -ErrorAction SilentlyContinue
        throw
    } finally {
        Remove-Item -LiteralPath $checkDir -Recurse -Force -ErrorAction SilentlyContinue
    }
} else {
    Write-Warning 'objdump was not found; skipped the packaged DLL dependency check.'
}
Write-Host "Release archive is in $out"
