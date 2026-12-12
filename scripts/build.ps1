param(
    [string]$QtPath = $env:QTDIR,
    [switch]$Debug,
    [switch]$NoTests
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot

if (-not $QtPath) {
    throw "Qt path is not set. Pass -QtPath <dir> or set QTDIR, e.g. `$env:QTDIR = 'D:\Qt\6.10.2\mingw_64'."
}
if (-not (Test-Path $QtPath)) {
    throw "Qt path does not exist: $QtPath"
}
$QtPath = (Resolve-Path $QtPath).Path

# Make Qt DLLs, the bundled MinGW compiler and Ninja visible.
$env:PATH = "$QtPath\bin;$env:PATH"
$qtRoot = Split-Path (Split-Path $QtPath -Parent) -Parent
$tools = Join-Path $qtRoot "Tools"
if (Test-Path $tools) {
    Get-ChildItem -Path $tools -Directory -Filter "mingw*" -ErrorAction SilentlyContinue |
        ForEach-Object {
            $bin = Join-Path $_.FullName "bin"
            if (Test-Path $bin) { $env:PATH = "$bin;$env:PATH" }
        }
    $ninjaDir = Join-Path $tools "Ninja"
    if (Test-Path $ninjaDir) { $env:PATH = "$ninjaDir;$env:PATH" }
}

$buildDir = if ($Debug) { Join-Path $root "build-debug" } else { Join-Path $root "build" }
$config = if ($Debug) { "Debug" } else { "Release" }
$qtCmake = Join-Path $QtPath "bin\qt-cmake.bat"
if (-not (Test-Path $qtCmake)) {
    throw "qt-cmake.bat was not found in $QtPath\bin"
}

Write-Host "== Configure ($config)" -ForegroundColor Cyan
& $qtCmake -S $root -B $buildDir -G Ninja "-DCMAKE_BUILD_TYPE=$config"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "== Build" -ForegroundColor Cyan
& cmake --build $buildDir
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

if (-not $NoTests) {
    Write-Host "== Test" -ForegroundColor Cyan
    & ctest --test-dir $buildDir --output-on-failure
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

Write-Host "Done. Executables: $buildDir\bin" -ForegroundColor Green
