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

OUTPUT_FILE="${1:-${HOST_WORKSPACE_DIR}/out/embedded-cpp-fw-builder.tar.gz}"
mkdir -p "$(dirname "${OUTPUT_FILE}")"

if ! docker image inspect "${IMAGE_NAME}" >/dev/null 2>&1; then
    echo "[ERROR] Docker image ${IMAGE_NAME} not found locally." >&2
    echo "        Build it first with: ./.devcontainer/docker_build.sh app" >&2
    exit 1
fi

echo "[INFO] Exporting Docker image ${IMAGE_NAME}"
echo "[INFO] Destination: ${OUTPUT_FILE}"
echo "[INFO] Saving image layers (may take 30-60 seconds)..."

if [[ "${OUTPUT_FILE}" == *.tar.gz || "${OUTPUT_FILE}" == *.tgz ]]; then
    docker save "${IMAGE_NAME}" | gzip -c > "${OUTPUT_FILE}"
else
    docker save -o "${OUTPUT_FILE}" "${IMAGE_NAME}"
fi

if command -v sha256sum >/dev/null 2>&1; then
    sha256sum "${OUTPUT_FILE}" > "${OUTPUT_FILE}.sha256"
    echo "[INFO] Checksum written to: ${OUTPUT_FILE}.sha256"
fi

echo "[OK] Image exported to: ${OUTPUT_FILE}"
echo "[INFO] Restore on another machine with:"
echo "       ./.devcontainer/import_image.sh \"${OUTPUT_FILE}\""
