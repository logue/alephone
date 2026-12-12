<#
.SYNOPSIS
  Build Aleph One JP for Windows (Visual Studio + vcpkg manifest mode).

.DESCRIPTION
  Requirements: Visual Studio 2022 or later with "Desktop development with C++".
  vcpkg is taken from $env:VCPKG_ROOT, the one bundled with Visual Studio, or
  `vcpkg` on PATH; if none is found it is cloned into .\vcpkg_binary.
  Dependencies from vcpkg.json are installed by MSBuild on the first build.

  The Japanese build settings (ENABLE_JAPANESE, /utf-8) come from
  VisualStudio\Japanese.props, which every project imports.

.EXAMPLE
  .\build-windows.ps1                       # x64 Release
  .\build-windows.ps1 -Platform x86
  .\build-windows.ps1 -Package              # also make dist\AlephOneJP-<YYYYMMDD>-Win-<arch>.zip
#>
param(
    [ValidateSet("x64", "x86")] [string]$Platform = "x64",
    [string]$Configuration = "Release",
    [switch]$Package
)

$ErrorActionPreference = "Stop"
$Root = $PSScriptRoot

# --- vcpkg -------------------------------------------------------------------
$vcpkg = $null
if ($env:VCPKG_ROOT -and (Test-Path (Join-Path $env:VCPKG_ROOT "vcpkg.exe"))) {
    $vcpkg = Join-Path $env:VCPKG_ROOT "vcpkg.exe"
} elseif (Get-Command vcpkg -ErrorAction SilentlyContinue) {
    $vcpkg = (Get-Command vcpkg).Source
} else {
    $local = Join-Path $Root "vcpkg_binary"
    if (-not (Test-Path (Join-Path $local "vcpkg.exe"))) {
        Write-Host "==> Cloning vcpkg into $local"
        git clone https://github.com/microsoft/vcpkg $local
        & (Join-Path $local "bootstrap-vcpkg.bat") -disableMetrics
    }
    $vcpkg = Join-Path $local "vcpkg.exe"
    $env:VCPKG_ROOT = $local
}
Write-Host "==> Using vcpkg: $vcpkg"
# Lets MSBuild find vcpkg (needed for VcpkgEnableManifest in the projects).
& $vcpkg integrate install | Out-Null

# --- MSBuild -----------------------------------------------------------------
$vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vswhere)) { throw "Visual Studio not found (vswhere.exe missing)." }
$msbuild = & $vswhere -latest -prerelease -products * -requires Microsoft.Component.MSBuild `
    -find "MSBuild\**\Bin\MSBuild.exe" | Select-Object -First 1
if (-not $msbuild) { throw "MSBuild not found. Install the 'Desktop development with C++' workload." }

Write-Host "==> Building Aleph One JP ($Platform, $Configuration)"
& $msbuild (Join-Path $Root "VisualStudio\AlephOne.sln") /m /nologo `
    /p:Platform=$Platform /p:Configuration="$Configuration"
if ($LASTEXITCODE -ne 0) { throw "MSBuild failed ($LASTEXITCODE)." }

$binDir = if ($Platform -eq "x64") { "VisualStudio\x64\$Configuration" } else { "VisualStudio\$Configuration" }
Write-Host "==> $(Join-Path $Root $binDir)"

if ($Package) {
    $out = Join-Path $Root "dist"
    New-Item -ItemType Directory -Force -Path $out | Out-Null
    Push-Location (Join-Path $Root "VisualStudio")
    try {
        .\dist-windows.ps1 -x64 ($Platform -eq "x64") -a1 $true -m1 $false -m2 $false -m3 $false -output_path $out
    } finally {
        Pop-Location
    }
    Write-Host "==> Packages in $out"
}
