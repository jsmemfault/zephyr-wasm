#!/bin/bash
# Runs inside Docker container to build native_sim and extract artifacts
set -e

export ZEPHYR_BASE=/workdir/zephyrproject/zephyr
export ZEPHYR_TOOLCHAIN_VARIANT=host

# Install Zephyr Python dependencies
echo "=== Installing Zephyr Python deps ==="
pip3 install -q -r $ZEPHYR_BASE/scripts/requirements.txt 2>/dev/null || true

source $ZEPHYR_BASE/zephyr-env.sh

cd /workdir/app

echo "=== Building native_sim/native/64 ==="
west build -b native_sim/native/64 -d /workdir/build_sim -p always .

echo "=== Copying build artifacts ==="
# Copy the generated headers and build info we need for emscripten
mkdir -p /workdir/app/build_sim_artifacts/include/generated/zephyr
cp /workdir/build_sim/zephyr/include/generated/zephyr/autoconf.h \
   /workdir/app/build_sim_artifacts/include/generated/zephyr/
cp /workdir/build_sim/zephyr/include/generated/zephyr/devicetree_generated.h \
   /workdir/app/build_sim_artifacts/include/generated/zephyr/
cp /workdir/build_sim/zephyr/include/generated/zephyr/syscall_list.h \
   /workdir/app/build_sim_artifacts/include/generated/zephyr/ 2>/dev/null || true
cp /workdir/build_sim/zephyr/include/generated/zephyr/version.h \
   /workdir/app/build_sim_artifacts/include/generated/zephyr/ 2>/dev/null || true

# Copy the full generated include tree
cp -r /workdir/build_sim/zephyr/include/generated/* \
   /workdir/app/build_sim_artifacts/include/generated/

# Copy compile_commands.json for reference (include paths, source file list)
cp /workdir/build_sim/compile_commands.json \
   /workdir/app/build_sim_artifacts/ 2>/dev/null || true

# Copy .config for reference
cp /workdir/build_sim/zephyr/.config \
   /workdir/app/build_sim_artifacts/zephyr.config

echo "=== Done. Artifacts in build_sim_artifacts/ ==="
ls -la /workdir/app/build_sim_artifacts/
