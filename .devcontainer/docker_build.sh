#!/usr/bin/env bash
set -euo pipefail

IMAGE_NAME="embedded-cpp-fw-builder"
TARGET_NAME="${TARGET:-nucleo_g474re}"
MODE="${1:-app}"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
WORKSPACE_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"

DOCKER_USER_ARGS=()
HOST_WORKSPACE_DIR="${WORKSPACE_DIR}"
HOST_SCRIPT_DIR="${SCRIPT_DIR}"

case "$(uname -s)" in
    Linux*)
        DOCKER_USER_ARGS=(-u "$(id -u):$(id -g)")
        ;;
    MINGW*|MSYS*|CYGWIN*)
        export MSYS_NO_PATHCONV=1
        export MSYS2_ARG_CONV_EXCL="*"
        HOST_WORKSPACE_DIR="$(cygpath -m "${WORKSPACE_DIR}")"
        HOST_SCRIPT_DIR="$(cygpath -m "${SCRIPT_DIR}")"
        ;;
esac

if [ "$MODE" = "rebuild-image" ]; then
    echo "[INFO] Rebuilding Docker image ${IMAGE_NAME}..."
    docker build --no-cache -t "${IMAGE_NAME}" -f "${HOST_SCRIPT_DIR}/Dockerfile" "${HOST_SCRIPT_DIR}"
    exit 0
fi

if ! docker image inspect "${IMAGE_NAME}" >/dev/null 2>&1; then
    echo "[INFO] Building Docker image ${IMAGE_NAME}..."
    docker build -t "${IMAGE_NAME}" -f "${HOST_SCRIPT_DIR}/Dockerfile" "${HOST_SCRIPT_DIR}"
fi

run_in_docker() {
    docker run --rm "${DOCKER_USER_ARGS[@]}" -v "${HOST_WORKSPACE_DIR}:/workspace" -w /workspace "${IMAGE_NAME}" bash -lc "$1"
}

case "$MODE" in
    clean)
        echo "[INFO] Cleaning out/Docker..."
        run_in_docker "rm -rf out/Docker"
        ;;
    app)
        echo "[INFO] Building ARM firmware in Docker..."
        run_in_docker "cmake -DTARGET=${TARGET_NAME} -DCMAKE_BUILD_TYPE=Debug -DENABLE_WERROR=ON -S . -B out/Docker/App -G Ninja && cmake --build out/Docker/App --target embedded_cpp_fw && mkdir -p out/App && cp -f out/Docker/App/embedded_cpp_fw.* out/App/"
        ;;
    rebuild)
        echo "[INFO] Clean rebuild of ARM firmware in Docker..."
        run_in_docker "rm -rf out/Docker/App && cmake -DTARGET=${TARGET_NAME} -DCMAKE_BUILD_TYPE=Debug -DENABLE_WERROR=ON -S . -B out/Docker/App -G Ninja && cmake --build out/Docker/App --target embedded_cpp_fw && mkdir -p out/App && cp -f out/Docker/App/embedded_cpp_fw.* out/App/"
        ;;
    hw-tests)
        echo "[INFO] Building on-target MCU HW tests in Docker..."
        run_in_docker "cmake -DTARGET=${TARGET_NAME} -DBUILD_HW_TESTS=ON -DCMAKE_BUILD_TYPE=Debug -DENABLE_WERROR=ON -S . -B out/Docker/HwTests -G Ninja && cmake --build out/Docker/HwTests --target hw_tests && mkdir -p out/HwTests && cp -f out/Docker/HwTests/hw_tests.* out/HwTests/"
        ;;
    host-tests)
        echo "[INFO] Building and running GoogleTest host suite in Docker..."
        run_in_docker "cmake -DBUILD_HOST_TESTS=ON -DENABLE_WERROR=ON -S . -B out/Docker/HostTests -G Ninja && cmake --build out/Docker/HostTests && ctest --test-dir out/Docker/HostTests --output-on-failure"
        ;;
    docs)
        echo "[INFO] Building Doxygen documentation in Docker..."
        run_in_docker "doxygen"
        ;;
    all)
        echo "[INFO] Running full CI-equivalent check in Docker..."
        run_in_docker "set -e; cmake -DTARGET=${TARGET_NAME} -DCMAKE_BUILD_TYPE=Debug -DENABLE_WERROR=ON -S . -B out/Docker/App -G Ninja && cmake --build out/Docker/App --target embedded_cpp_fw && mkdir -p out/App && cp -f out/Docker/App/embedded_cpp_fw.* out/App/; cmake -DTARGET=${TARGET_NAME} -DBUILD_HW_TESTS=ON -DCMAKE_BUILD_TYPE=Debug -DENABLE_WERROR=ON -S . -B out/Docker/HwTests -G Ninja && cmake --build out/Docker/HwTests --target hw_tests; cmake -DBUILD_HOST_TESTS=ON -DENABLE_WERROR=ON -S . -B out/Docker/HostTests -G Ninja && cmake --build out/Docker/HostTests && ctest --test-dir out/Docker/HostTests --output-on-failure; doxygen"
        ;;
    *)
        echo "Usage: docker_build.sh [app|rebuild|clean|hw-tests|host-tests|docs|all|rebuild-image]" >&2
        exit 1
        ;;
esac
