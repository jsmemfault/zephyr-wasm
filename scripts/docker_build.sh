#!/bin/bash
# Build Zephyr native_sim in Docker and extract artifacts for emscripten build.
# Run from the project root: ./scripts/docker_build.sh
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
ZEPHYR_PROJECT_DIR="${ZEPHYR_PROJECT_DIR:-$HOME/zephyrproject}"
IMAGE_NAME="wefault-zephyr-builder"

echo "Project: $PROJECT_DIR"
echo "Zephyr:  $ZEPHYR_PROJECT_DIR"

# Build Docker image if needed
if ! docker image inspect "$IMAGE_NAME" >/dev/null 2>&1; then
    echo "=== Building Docker image ==="
    docker build --platform linux/amd64 -t "$IMAGE_NAME" "$PROJECT_DIR/docker"
fi

# Clean previous artifacts
rm -rf "$PROJECT_DIR/build_sim_artifacts"

echo "=== Running native_sim build in Docker ==="
docker run --rm \
    --platform linux/amd64 \
    -v "$ZEPHYR_PROJECT_DIR:/workdir/zephyrproject:ro" \
    -v "$PROJECT_DIR:/workdir/app" \
    "$IMAGE_NAME" \
    bash /workdir/app/docker/build_native_sim.sh

echo ""
echo "=== Build complete ==="
echo "Artifacts: $PROJECT_DIR/build_sim_artifacts/"
ls "$PROJECT_DIR/build_sim_artifacts/"
