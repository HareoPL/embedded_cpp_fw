#!/usr/bin/env bash
set -euo pipefail

IMAGE_NAME="embedded-cpp-fw-builder:latest"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
WORKSPACE_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"

case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*)
        export MSYS_NO_PATHCONV=1
        export MSYS2_ARG_CONV_EXCL="*"
        HOST_WORKSPACE_DIR="$(cygpath -m "${WORKSPACE_DIR}")"
        ;;
    *)
        HOST_WORKSPACE_DIR="${WORKSPACE_DIR}"
        ;;
esac

INPUT_FILE="${1:-}"
if [ -z "${INPUT_FILE}" ]; then
    for candidate in \
        "${HOST_WORKSPACE_DIR}/out/embedded-cpp-fw-builder.tar.gz" \
        "${HOST_WORKSPACE_DIR}/out/embedded-cpp-fw-builder.tar" \
        "${HOST_WORKSPACE_DIR}/embedded-cpp-fw-builder.tar.gz" \
        "${HOST_WORKSPACE_DIR}/embedded-cpp-fw-builder.tar"; do
        if [ -f "${candidate}" ]; then
            INPUT_FILE="${candidate}"
            break
        fi
    done
fi

if [ -z "${INPUT_FILE}" ] || [ ! -f "${INPUT_FILE}" ]; then
    echo "[ERROR] Docker image archive not found." >&2
    echo "        Place embedded-cpp-fw-builder.tar(.gz) in out/ or pass path as argument:" >&2
    echo "        ./.devcontainer/import_image.sh /path/to/embedded-cpp-fw-builder.tar.gz" >&2
    exit 1
fi

if [ -f "${INPUT_FILE}.sha256" ] && command -v sha256sum >/dev/null 2>&1; then
    echo "[INFO] Verifying SHA-256 checksum..."
    sha256sum -c "${INPUT_FILE}.sha256"
fi

echo "[INFO] Importing Docker image from: ${INPUT_FILE}"
docker load -i "${INPUT_FILE}"

if ! docker image inspect "${IMAGE_NAME}" >/dev/null 2>&1; then
    echo "[WARN] Archive loaded, but expected tag ${IMAGE_NAME} was not found." >&2
    exit 1
fi

echo "[OK] Image ${IMAGE_NAME} loaded successfully."
echo "[INFO] You can now run: ./.devcontainer/docker_build.sh app"
