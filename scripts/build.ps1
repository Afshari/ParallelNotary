# build.ps1 - ParallelNotary Build Script

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path

# Main Menu
Write-Host ""
Write-Host "=======================================" -ForegroundColor Cyan
Write-Host "  ParallelNotary - Build Script" -ForegroundColor Cyan
Write-Host "=======================================" -ForegroundColor Cyan
Write-Host "  [1] Build"
Write-Host "  [2] Clean"
Write-Host "  [3] Clean All"
Write-Host "  [4] Run"
Write-Host "  [5] Test"
Write-Host "  [6] Benchmark"
Write-Host "  [7] Exit"
Write-Host ""
$choice = Read-Host "Enter choice"

# Exit
if ($choice -eq "7") {
    Write-Host "Goodbye!" -ForegroundColor Cyan
    exit
}

# Clean
if ($choice -eq "2") {
    Write-Host "`nCleaning build directories..." -ForegroundColor Yellow
    $dirs = @(
        "$ScriptDir\build",
        "$ScriptDir\ParallelNotary_GPU\build",
        "$ScriptDir\ParallelNotary_CPU\build",
        "$ScriptDir\ParallelNotary\build",
        "$ScriptDir\ParallelNotary_Tests\build"
    )
    foreach ($dir in $dirs) {
        if (Test-Path $dir) {
            Write-Host "  Removing $dir" -ForegroundColor Gray
            Remove-Item -Recurse -Force $dir
        }
    }
    Write-Host "Clean complete." -ForegroundColor Green
    exit
}

# Clean All
if ($choice -eq "3") {
    Write-Host "`nCleaning build directories and x64..." -ForegroundColor Yellow
    $dirs = @(
        "$ScriptDir\build",
        "$ScriptDir\ParallelNotary_GPU\build",
        "$ScriptDir\ParallelNotary_CPU\build",
        "$ScriptDir\ParallelNotary\build",
        "$ScriptDir\ParallelNotary_Tests\build",
        "$ScriptDir\x64"
    )
    foreach ($dir in $dirs) {
        if (Test-Path $dir) {
            Write-Host "  Removing $dir" -ForegroundColor Gray
            Remove-Item -Recurse -Force $dir
        }
    }
    Write-Host "Clean All complete." -ForegroundColor Green
    exit
}

# Run
if ($choice -eq "4") {
    Write-Host "`nRun - choose configuration:"
    Write-Host "  [1] Release (default)"
    Write-Host "  [2] Debug"
    $config = Read-Host "Enter choice"
    if ($config -eq "2") { $config = "Debug" } else { $config = "Release" }

    $exePath = "$ScriptDir\x64\$config\ParallelNotary.exe"
    if (-not (Test-Path $exePath)) {
        Write-Host "ERROR: '$exePath' not found. Please build first." -ForegroundColor Red
        exit
    }

    Write-Host "`nMode:"
    Write-Host "  [1] Sign (default)"
    Write-Host "  [2] Verify"
    $mode = Read-Host "Enter choice"

    $configDir = "$ScriptDir\x64\$config"
    if ($mode -eq "2") {
        & $exePath $configDir --verify
    } else {
        & $exePath $configDir
    }
    exit
}

# Test
if ($choice -eq "5") {
    Write-Host "`nTest - choose configuration:"
    Write-Host "  [1] Debug (default)"
    Write-Host "  [2] Release"
    $config = Read-Host "Enter choice"
    if ($config -eq "2") { $config = "Release" } else { $config = "Debug" }

    $exePath = "$ScriptDir\x64\$config\ParallelNotary_Tests.exe"
    if (-not (Test-Path $exePath)) {
        Write-Host "ERROR: '$exePath' not found. Please build first." -ForegroundColor Red
        exit
    }

    Write-Host "`nRunning tests..." -ForegroundColor Green
    & $exePath
    exit
}

# Benchmark
if ($choice -eq "6") {
    $runnerPath = "$ScriptDir\ParallelNotary_Bench\benchmark\runner.py"
    if (-not (Test-Path $runnerPath)) {
        Write-Host "ERROR: '$runnerPath' not found." -ForegroundColor Red
        exit
    }

    $venvPython = "$ScriptDir\ParallelNotary_Bench\.venv\Scripts\python.exe"
    if (Test-Path $venvPython) {
        & $venvPython $runnerPath
    } else {
        & python $runnerPath
    }
    exit
}

# Build
if ($choice -eq "1") {
    # VCPKG_ROOT
    $defaultVcpkg = if ($env:VCPKG_ROOT) { $env:VCPKG_ROOT } else { "C:/vcpkg" }
    $vcpkgRoot = Read-Host "VCPKG_ROOT path (default: $defaultVcpkg)"
    if ([string]::IsNullOrWhiteSpace($vcpkgRoot)) { $vcpkgRoot = $defaultVcpkg }

    # BOOST_ROOT
    $defaultBoost = if ($env:BOOST_ROOT) { $env:BOOST_ROOT } else { "C:/boost_1_91_0" }
    $boostRoot = Read-Host "BOOST_ROOT path (default: $defaultBoost)"
    if ([string]::IsNullOrWhiteSpace($boostRoot)) { $boostRoot = $defaultBoost }

    # Configuration
    Write-Host "`nBuild configuration:"
    Write-Host "  [1] Debug"
    Write-Host "  [2] Release (default)"
    Write-Host "  [3] Both"
    $configChoice = Read-Host "Enter choice"
    $configs = switch ($configChoice) {
        "1" { @("Debug") }
        "3" { @("Debug", "Release") }
        default { @("Release") }
    }

    # Configure
    $buildDir = "$ScriptDir\build"
    if (-not (Test-Path $buildDir)) { New-Item -ItemType Directory -Path $buildDir | Out-Null }
    Set-Location $buildDir

    Write-Host "`nConfiguring..." -ForegroundColor Green
    cmake .. -DVCPKG_ROOT="$vcpkgRoot" -DBOOST_ROOT="$boostRoot"
    if ($LASTEXITCODE -ne 0) {
        Write-Host "CMake configure failed." -ForegroundColor Red
        Set-Location $ScriptDir
        exit
    }

    # Build
    foreach ($config in $configs) {
        Write-Host "`nBuilding $config..." -ForegroundColor Green
        cmake --build . --config $config
        if ($LASTEXITCODE -ne 0) {
            Write-Host "Build failed for $config." -ForegroundColor Red
            Set-Location $ScriptDir
            exit
        }
    }

    Set-Location $ScriptDir
    Write-Host "`nBuild complete." -ForegroundColor Green
    exit
}

Write-Host "Invalid choice." -ForegroundColor Red