# Configure, build, install and optionally test SoFl on Windows (MSVC).
# Used by the CI and runnable locally to reproduce a CI failure.
#
# Usage: build-and-test.ps1 -SharedLibs <ON|OFF> [-Tests <ON|OFF>]
#
# Environment variables:
#   SOFL_CI_COIN_DIR     Coin install prefix (required)
#   SOFL_CI_FLTK_DIR     FLTK install prefix (required)
#   SOFL_CI_BUILD_DIR    build directory   (default: cmake_build_dir)
#   SOFL_CI_INSTALL_DIR  install directory (default: cmake_install_dir)
#   SOFL_CI_SMOKE_DIR    smoke test build directory (default: installed-package-smoke)
#
# With -Tests ON the unit tests are built only if the Boost headers are found
# (the Windows runners do not provide them); the interactive viewer tests need no
# Boost and run on the runner desktop. They need OpenGL: install Mesa
# llvmpipe first (the runners only have the OpenGL 1.1 of Windows).

param(
    [Parameter(Mandatory = $true)]
    [ValidateSet("ON", "OFF")]
    [string]$SharedLibs,
    [ValidateSet("ON", "OFF")]
    [string]$Tests = "OFF"
)

$ErrorActionPreference = "Stop"

function Invoke-Checked {
    param([string]$Command, [string[]]$Arguments)
    & $Command @Arguments
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

function Get-RequiredEnv([string]$Name) {
    $value = [Environment]::GetEnvironmentVariable($Name)
    if (-not $value) { throw "Environment variable $Name is required." }
    return [System.IO.Path]::GetFullPath($value)
}

$repositoryDir = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot "../.."))
$buildDir   = if ($env:SOFL_CI_BUILD_DIR)   { $env:SOFL_CI_BUILD_DIR }   else { Join-Path $repositoryDir "cmake_build_dir" }
$installDir = if ($env:SOFL_CI_INSTALL_DIR) { $env:SOFL_CI_INSTALL_DIR } else { Join-Path $repositoryDir "cmake_install_dir" }
$smokeDir   = if ($env:SOFL_CI_SMOKE_DIR)   { $env:SOFL_CI_SMOKE_DIR }   else { Join-Path $repositoryDir "installed-package-smoke" }

$coinDir = Get-RequiredEnv "SOFL_CI_COIN_DIR"
$fltkDir = Get-RequiredEnv "SOFL_CI_FLTK_DIR"

Write-Host "::group::Configure"
Invoke-Checked cmake @(
    "-S", $repositoryDir,
    "-B", $buildDir,
    "-A", "x64",
    "-DCMAKE_INSTALL_PREFIX=$installDir",
    "-DCMAKE_PREFIX_PATH=$coinDir;$fltkDir",
    "-DSOFL_BUILD_SHARED_LIBS=$SharedLibs",
    # The test-code programs are not built with MSVC yet: only the testsuite.
    "-DSOFL_BUILD_TESTS=OFF",
    "-DSOFL_BUILD_UNIT_TESTS=$Tests"
)
Write-Host "::endgroup::"

Write-Host "::group::Build and install"
Invoke-Checked cmake @("--build", $buildDir, "--target", "INSTALL", "--config", "Release", "--parallel")
Write-Host "::endgroup::"

if ($Tests -eq "ON") {
    Write-Host "::group::Tests"
    # The test executables need the Coin and FLTK DLLs.
    $env:PATH = "$(Join-Path $coinDir 'bin');$(Join-Path $fltkDir 'bin');$env:PATH"
    # --no-tests=error: fail if no test was built instead of passing silently.
    # --timeout: a test waiting on a window must fail, not block the job.
    if (-not $env:BOOST_TEST_LOG_LEVEL) { $env:BOOST_TEST_LOG_LEVEL = "test_suite" }
    Invoke-Checked ctest @("--test-dir", $buildDir, "-C", "Release", "--output-on-failure", "--no-tests=error", "--timeout", "300")
    Write-Host "::endgroup::"
}

# A consumer finds the installed package with find_package(SoFl) and links
# the exported SoFl::SoFl target.
Write-Host "::group::Installed package smoke test"
Invoke-Checked cmake @(
    "-S", (Join-Path $repositoryDir "testsuite/installed-package-smoke"),
    "-B", $smokeDir,
    "-A", "x64",
    "-DCMAKE_PREFIX_PATH=$installDir;$coinDir;$fltkDir"
)
Invoke-Checked cmake @("--build", $smokeDir, "--config", "Release", "--parallel")
Write-Host "::endgroup::"
