@echo off
setlocal enabledelayedexpansion

set IMAGE_NAME=embedded-cpp-fw-builder
set TARGET_NAME=nucleo_g474re
set MODE=%~1
if "%MODE%"=="" set MODE=app

set SCRIPT_DIR=%~dp0
if "%SCRIPT_DIR:~-1%"=="\" set SCRIPT_DIR=%SCRIPT_DIR:~0,-1%

set WORKSPACE_DIR=%SCRIPT_DIR%\..
pushd "%WORKSPACE_DIR%"
set CURRENT_DIR=%CD%
popd

:: Force image rebuild when requested
if /i "%MODE%"=="rebuild-image" (
    echo [INFO] Rebuilding Docker image %IMAGE_NAME%...
    docker build --no-cache -t %IMAGE_NAME% -f "%SCRIPT_DIR%\Dockerfile" "%SCRIPT_DIR%"
    exit /b %errorlevel%
)

:: Build image automatically on first run
docker image inspect %IMAGE_NAME% >nul 2>&1
if %errorlevel% neq 0 (
    echo [INFO] Building Docker image %IMAGE_NAME%...
    docker build -t %IMAGE_NAME% -f "%SCRIPT_DIR%\Dockerfile" "%SCRIPT_DIR%"
    if %errorlevel% neq 0 (
        echo [ERROR] Failed to build Docker image %IMAGE_NAME%.
        exit /b %errorlevel%
    )
)

if /i "%MODE%"=="clean" (
    echo [INFO] Cleaning out/Docker...
    docker run --rm -v "%CURRENT_DIR%:/workspace" -w /workspace %IMAGE_NAME% bash -lc "rm -rf out/Docker"
    exit /b %errorlevel%
)

if /i "%MODE%"=="rebuild" (
    echo [INFO] Clean rebuild of ARM firmware in Docker...
    docker run --rm -v "%CURRENT_DIR%:/workspace" -w /workspace %IMAGE_NAME% bash -lc "rm -rf out/Docker/App && cmake -DTARGET=%TARGET_NAME% -DCMAKE_BUILD_TYPE=Debug -DENABLE_WERROR=ON -S . -B out/Docker/App -G Ninja && cmake --build out/Docker/App --target embedded_cpp_fw && mkdir -p out/App && cp -f out/Docker/App/embedded_cpp_fw.* out/App/"
    exit /b %errorlevel%
)

if /i "%MODE%"=="app" (
    echo [INFO] Building ARM firmware in Docker...
    docker run --rm -v "%CURRENT_DIR%:/workspace" -w /workspace %IMAGE_NAME% bash -lc "cmake -DTARGET=%TARGET_NAME% -DCMAKE_BUILD_TYPE=Debug -DENABLE_WERROR=ON -S . -B out/Docker/App -G Ninja && cmake --build out/Docker/App --target embedded_cpp_fw && mkdir -p out/App && cp -f out/Docker/App/embedded_cpp_fw.* out/App/"
    exit /b %errorlevel%
)

if /i "%MODE%"=="hw-tests" (
    echo [INFO] Building on-target MCU HW tests in Docker...
    docker run --rm -v "%CURRENT_DIR%:/workspace" -w /workspace %IMAGE_NAME% bash -lc "cmake -DTARGET=%TARGET_NAME% -DBUILD_HW_TESTS=ON -DCMAKE_BUILD_TYPE=Debug -DENABLE_WERROR=ON -S . -B out/Docker/HwTests -G Ninja && cmake --build out/Docker/HwTests --target hw_tests && mkdir -p out/HwTests && cp -f out/Docker/HwTests/hw_tests.* out/HwTests/"
    exit /b %errorlevel%
)

if /i "%MODE%"=="host-tests" (
    echo [INFO] Building and running GoogleTest host suite in Docker...
    docker run --rm -v "%CURRENT_DIR%:/workspace" -w /workspace %IMAGE_NAME% bash -lc "cmake -DBUILD_HOST_TESTS=ON -DENABLE_WERROR=ON -S . -B out/Docker/HostTests -G Ninja && cmake --build out/Docker/HostTests && ctest --test-dir out/Docker/HostTests --output-on-failure"
    exit /b %errorlevel%
)

if /i "%MODE%"=="docs" (
    echo [INFO] Building Doxygen documentation in Docker...
    docker run --rm -v "%CURRENT_DIR%:/workspace" -w /workspace %IMAGE_NAME% bash -lc "doxygen"
    exit /b %errorlevel%
)

if /i "%MODE%"=="all" (
    echo [INFO] Running full CI-equivalent check in Docker...
    docker run --rm -v "%CURRENT_DIR%:/workspace" -w /workspace %IMAGE_NAME% bash -lc "set -e; cmake -DTARGET=%TARGET_NAME% -DCMAKE_BUILD_TYPE=Debug -DENABLE_WERROR=ON -S . -B out/Docker/App -G Ninja && cmake --build out/Docker/App --target embedded_cpp_fw && mkdir -p out/App && cp -f out/Docker/App/embedded_cpp_fw.* out/App/; cmake -DTARGET=%TARGET_NAME% -DBUILD_HW_TESTS=ON -DCMAKE_BUILD_TYPE=Debug -DENABLE_WERROR=ON -S . -B out/Docker/HwTests -G Ninja && cmake --build out/Docker/HwTests --target hw_tests; cmake -DBUILD_HOST_TESTS=ON -DENABLE_WERROR=ON -S . -B out/Docker/HostTests -G Ninja && cmake --build out/Docker/HostTests && ctest --test-dir out/Docker/HostTests --output-on-failure; doxygen"
    exit /b %errorlevel%
)

echo Usage: docker_build.bat [app^|rebuild^|clean^|hw-tests^|host-tests^|docs^|all^|rebuild-image]
exit /b 1
