[CmdletBinding()]
param()

$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$build = Join-Path $root "build"
$dist = Join-Path $root "dist"

if (Test-Path $build) {
    Write-Host "Removing build directory"
    Remove-Item -Recurse -Force $build
}

if (Test-Path $dist) {
    Write-Host "Removing dist directory"
    Remove-Item -Recurse -Force $dist
}

Write-Host "Clean."
