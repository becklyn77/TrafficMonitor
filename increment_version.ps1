# Auto-increment version script
# Usage: .\increment_version.ps1 [major.minor.patch | --auto]

param(
    [string]$Version = "--auto"
)

$versionFile = "version.txt"
$stdafxFile = "TrafficMonitor\stdafx.h"

# Read current version
if (Test-Path $versionFile) {
    $currentVersion = (Get-Content $versionFile -Raw).Trim()
} else {
    $currentVersion = "2.0.0"
}

Write-Host "Current version: $currentVersion"

# Parse version
$parts = $currentVersion -split '\.'
$major = [int]$parts[0]
$minor = [int]$parts[1]
$patch = [int]$parts[2]

# Increment based on parameter
if ($Version -eq "--auto") {
    # Auto-increment patch version
    $patch++
} elseif ($Version -match '^\d+\.\d+\.\d+$') {
    # Use specified version
    $verParts = $Version -split '\.'
    $major = [int]$verParts[0]
    $minor = [int]$verParts[1]
    $patch = [int]$verParts[2]
} else {
    Write-Error "Invalid version format. Use --auto or major.minor.patch"
    exit 1
}

$newVersion = "$major.$minor.$patch"
Write-Host "New version: $newVersion"

# Write version file
Set-Content -Path $versionFile -Value $newVersion -NoNewline

# Update stdafx.h
if (Test-Path $stdafxFile) {
    $content = Get-Content $stdafxFile -Raw -Encoding UTF8
    $content = $content -replace '#define VERSION L"[^"]*"', "#define VERSION L`"$newVersion`""
    Set-Content -Path $stdafxFile -Value $content -Encoding UTF8 -NoNewline
    Write-Host "Updated $stdafxFile"
} else {
    Write-Warning "stdafx.h not found at $stdafxFile"
}

Write-Host "Version incremented to $newVersion"
