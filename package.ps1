[CmdletBinding()]
param()

$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$build = Join-Path $root "build"
$dist = Join-Path $root "dist"
$version = "1.0.0"

$vst3 = Join-Path $build "DUPLIK8_artefacts\Release\VST3\ACNA DUPLIK8.vst3"
$standalone = Join-Path $build "DUPLIK8_artefacts\Release\Standalone\ACNA DUPLIK8.exe"

if (-not (Test-Path $vst3)) {
    throw "VST3 bundle not found. Run build.ps1 first."
}

if (Test-Path $dist) { Remove-Item -Recurse -Force $dist }
$stage = Join-Path $dist "ACNA_DUPLIK8_${version}_Windows_x64"
$vst3Stage = Join-Path $stage "VST3"
$standaloneStage = Join-Path $stage "Standalone"
$docsStage = Join-Path $stage "Docs"

New-Item -ItemType Directory -Force -Path $vst3Stage, $standaloneStage, $docsStage | Out-Null

Copy-Item -Recurse $vst3 (Join-Path $vst3Stage "ACNA DUPLIK8.vst3")
Copy-Item $standalone (Join-Path $standaloneStage "ACNA DUPLIK8.exe")
Copy-Item (Join-Path $root "README.md") $stage
Copy-Item (Join-Path $root "CHANGELOG.md") $stage
Copy-Item (Join-Path $root "docs\MANUAL.md") $docsStage
Copy-Item (Join-Path $root "docs\VALIDATION.md") $docsStage
Copy-Item -Recurse (Join-Path $root "docs\images") (Join-Path $docsStage "images")

$zip = Join-Path $dist "ACNA_DUPLIK8_${version}_Windows_x64.zip"
Compress-Archive -Path (Join-Path $stage "*") -DestinationPath $zip -Force
Remove-Item -Recurse -Force $stage

Write-Host "Packaged: $zip"

# Build the Inno Setup installer when the compiler is available.
function Find-ISCC {
    $command = Get-Command iscc.exe -ErrorAction SilentlyContinue
    if ($command) { return $command.Source }

    $candidates = @(
        (Join-Path $env:LOCALAPPDATA "Programs\Inno Setup 6\ISCC.exe"),
        "C:\Program Files (x86)\Inno Setup 6\ISCC.exe",
        "C:\Program Files\Inno Setup 6\ISCC.exe"
    )

    foreach ($candidate in $candidates) {
        if (Test-Path $candidate) { return $candidate }
    }

    return $null
}

$iscc = Find-ISCC

if ($iscc) {
    Write-Host "Compiling installer..."
    & $iscc (Join-Path $root "installer\ACNA_DUPLIK8.iss")
    if ($LASTEXITCODE -ne 0) { throw "Installer build failed." }
}
else {
    Write-Warning "Inno Setup (ISCC.exe) not found; installer was not compiled."
}

$artifacts = @(Get-ChildItem $dist -File | Sort-Object Name)
$hashLines = foreach ($artifact in $artifacts) {
    $hash = (Get-FileHash $artifact.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    "$hash  $($artifact.Name)"
}
$hashLines | Set-Content -Path (Join-Path $dist "SHA256SUMS.txt") -Encoding ASCII

Write-Host "Release files:"
Get-ChildItem $dist -File | ForEach-Object { Write-Host "  $($_.Name)" }
