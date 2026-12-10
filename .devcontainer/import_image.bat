@echo off
setlocal enabledelayedexpansion

set IMAGE_NAME=embedded-cpp-fw-builder:latest
set SCRIPT_DIR=%~dp0
if "%SCRIPT_DIR:~-1%"=="\" set SCRIPT_DIR=%SCRIPT_DIR:~0,-1%

set WORKSPACE_DIR=%SCRIPT_DIR%\..
pushd "%WORKSPACE_DIR%"
set CURRENT_DIR=%CD%
popd

set INPUT_FILE=%~1
if "%INPUT_FILE%"=="" (
    if exist "%CURRENT_DIR%\out\embedded-cpp-fw-builder.tar" (
        set INPUT_FILE=%CURRENT_DIR%\out\embedded-cpp-fw-builder.tar
    ) else if exist "%CURRENT_DIR%\out\embedded-cpp-fw-builder.tar.gz" (
        set INPUT_FILE=%CURRENT_DIR%\out\embedded-cpp-fw-builder.tar.gz
    ) else if exist "%CURRENT_DIR%\embedded-cpp-fw-builder.tar" (
        set INPUT_FILE=%CURRENT_DIR%\embedded-cpp-fw-builder.tar
    ) else if exist "%CURRENT_DIR%\embedded-cpp-fw-builder.tar.gz" (
        set INPUT_FILE=%CURRENT_DIR%\embedded-cpp-fw-builder.tar.gz
    )
)

if "%INPUT_FILE%"=="" (
    echo [ERROR] No Docker image archive found.
    echo         Place embedded-cpp-fw-builder.tar^(^.gz^) in out\ or pass path as argument:
    echo         .devcontainer\import_image.bat D:\backup\embedded-cpp-fw-builder.tar
    exit /b 1
)

if not exist "%INPUT_FILE%" (
    echo [ERROR] Archive not found: %INPUT_FILE%
    exit /b 1
)

echo [INFO] Importing Docker image from: %INPUT_FILE%
docker load -i "%INPUT_FILE%"
if %errorlevel% neq 0 (
    echo [ERROR] Import failed with exit code %errorlevel%.
    exit /b %errorlevel%
)

docker image inspect %IMAGE_NAME% >nul 2>&1
if %errorlevel% neq 0 (
    echo [WARN] Archive loaded, but expected tag %IMAGE_NAME% was not found.
    exit /b 1
)

echo [OK] Image %IMAGE_NAME% loaded successfully.
echo [INFO] You can now run: .devcontainer\docker_build.bat app
exit /b 0
