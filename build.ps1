[CmdletBinding()]
param(
    [switch]$Clean,
    [switch]$SkipTests
)

$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$buildDir = Join-Path $root "build"

function Find-CMake {
    $command = Get-Command cmake -ErrorAction SilentlyContinue
    if ($command) { return $command.Source }

    $vsCMake = Get-ChildItem "C:\Program Files\Microsoft Visual Studio\2022\*\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" -ErrorAction SilentlyContinue

    if (-not $vsCMake) {
        $vsCMake = Get-ChildItem "C:\Program Files (x86)\Microsoft Visual Studio\2022\*\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" -ErrorAction SilentlyContinue
    }

    $vsCMake = $vsCMake | Select-Object -First 1
    if ($vsCMake) { return $vsCMake.FullName }

    throw "CMake was not found. Install CMake or the Visual Studio 2022 C++ workload."
}

$cmake = Find-CMake

if ($Clean -and (Test-Path $buildDir)) {
    Write-Host "Removing $buildDir"
    Remove-Item -Recurse -Force $buildDir
}

Write-Host "Configuring ACNA DUPLIK8..."
& $cmake -S $root -B $buildDir -G "Visual Studio 17 2022" -A x64 -DDUPLIK8_BUILD_TESTS=ON
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed." }

Write-Host "Building VST3 and Standalone..."
& $cmake --build $buildDir --config Release --target DUPLIK8_VST3 DUPLIK8_Standalone -- /m
if ($LASTEXITCODE -ne 0) { throw "Plugin build failed." }

if (-not $SkipTests) {
    Write-Host "Building test and preview targets..."
    & $cmake --build $buildDir --config Release --target `
        DUPLIK8_CORE_TESTS DUPLIK8_DSP_TESTS DUPLIK8_PROCESSOR_TEST DUPLIK8_UI_PREVIEW DUPLIK8_VST3_HOST_TEST -- /m
    if ($LASTEXITCODE -ne 0) { throw "Test build failed." }

    Write-Host "Running core tests..."
    & (Join-Path $buildDir "DUPLIK8_CORE_TESTS_artefacts\Release\DUPLIK8_CORE_TESTS.exe")
    if ($LASTEXITCODE -ne 0) { throw "Core tests failed." }

    Write-Host "Running DSP tests..."
    & (Join-Path $buildDir "DUPLIK8_DSP_TESTS_artefacts\Release\DUPLIK8_DSP_TESTS.exe")
    if ($LASTEXITCODE -ne 0) { throw "DSP tests failed." }

    Write-Host "Running processor integration tests..."
    & (Join-Path $buildDir "DUPLIK8_PROCESSOR_TEST_artefacts\Release\DUPLIK8_PROCESSOR_TEST.exe")
    if ($LASTEXITCODE -ne 0) { throw "Processor integration tests failed." }

    Write-Host "Rendering UI previews..."
    & (Join-Path $buildDir "DUPLIK8_UI_PREVIEW_artefacts\Release\DUPLIK8_UI_PREVIEW.exe") "docs/images"
    if ($LASTEXITCODE -ne 0) { throw "UI preview failed." }

    Write-Host "Running VST3 host validation..."
    $vst3Path = Join-Path $buildDir "DUPLIK8_artefacts\Release\VST3\ACNA DUPLIK8.vst3"
    & (Join-Path $buildDir "DUPLIK8_VST3_HOST_TEST_artefacts\Release\DUPLIK8_VST3_HOST_TEST.exe") $vst3Path
    if ($LASTEXITCODE -ne 0) { throw "VST3 host validation failed." }
}

Write-Host ""
Write-Host "Build complete."
Write-Host "  VST3:       $(Join-Path $buildDir 'DUPLIK8_artefacts\Release\VST3\ACNA DUPLIK8.vst3')"
Write-Host "  Installed:  C:\Program Files\Common Files\VST3\ACNA DUPLIK8.vst3"
Write-Host "  Standalone: $(Join-Path $buildDir 'DUPLIK8_artefacts\Release\Standalone\ACNA DUPLIK8.exe')"
Write-Host "  UI:         $(Join-Path $root 'docs\images')"
