FROM --platform=linux/amd64 ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    git cmake ninja-build gperf ccache dfu-util device-tree-compiler wget \
    python3-dev python3-pip python3-setuptools python3-tk python3-wheel \
    xz-utils file make gcc gcc-multilib g++-multilib libsdl2-dev \
    python3-venv \
    && rm -rf /var/lib/apt/lists/*

RUN pip3 install west

# We mount the host zephyrproject tree at /workdir/zephyrproject
# and the app at /workdir/app
WORKDIR /workdir
