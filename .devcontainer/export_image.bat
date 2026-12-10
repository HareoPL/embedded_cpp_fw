@echo off
setlocal enabledelayedexpansion

set IMAGE_NAME=embedded-cpp-fw-builder:latest
set SCRIPT_DIR=%~dp0
if "%SCRIPT_DIR:~-1%"=="\" set SCRIPT_DIR=%SCRIPT_DIR:~0,-1%

set WORKSPACE_DIR=%SCRIPT_DIR%\..
pushd "%WORKSPACE_DIR%"
set CURRENT_DIR=%CD%
popd

set OUTPUT_FILE=%~1
if "%OUTPUT_FILE%"=="" (
    if not exist "%CURRENT_DIR%\out" mkdir "%CURRENT_DIR%\out"
    set OUTPUT_FILE=%CURRENT_DIR%\out\embedded-cpp-fw-builder.tar
)

docker image inspect %IMAGE_NAME% >nul 2>&1
if %errorlevel% neq 0 (
    echo [ERROR] Docker image %IMAGE_NAME% not found locally.
    echo         Build it first with: .devcontainer\docker_build.bat app
    exit /b 1
)

echo [INFO] Exporting Docker image %IMAGE_NAME%
echo [INFO] Destination: %OUTPUT_FILE%
echo [INFO] Saving image layers (may take 30-60 seconds)...

docker save -o "%OUTPUT_FILE%" %IMAGE_NAME%
if %errorlevel% neq 0 (
    echo [ERROR] Export failed with exit code %errorlevel%.
    exit /b %errorlevel%
)

echo [OK] Image exported to: %OUTPUT_FILE%
echo [INFO] Archive this file externally (NAS/cloud). Restore with:
echo        .devcontainer\import_image.bat "%OUTPUT_FILE%"
exit /b 0
