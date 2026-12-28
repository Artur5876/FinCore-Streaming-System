#!/bin/bash
# Installs build dependencies on Debian/Ubuntu. Uses sudo.
set -euo pipefail

REDIS_PLUS_PLUS_VERSION="1.3.15"

sudo apt-get update
sudo apt-get install -y \
    build-essential \
    cmake \
    git \
    libcurl4-openssl-dev \
    libpq-dev \
    libhiredis-dev \
    postgresql-client \
    redis-tools \
    clang-format

# redis-plus-plus has no Debian package, so build it from source.
if [[ -e /usr/local/include/sw/redis++/redis++.h || -e /usr/include/sw/redis++/redis++.h ]]; then
    echo "redis-plus-plus is already installed."
else
    work_dir="$(mktemp -d)"
    trap 'rm -rf "$work_dir"' EXIT
    git clone --depth 1 --branch "$REDIS_PLUS_PLUS_VERSION" \
        https://github.com/sewenew/redis-plus-plus.git "$work_dir/src"
    cmake -S "$work_dir/src" -B "$work_dir/build" \
        -DCMAKE_BUILD_TYPE=Release \
        -DREDIS_PLUS_PLUS_CXX_STANDARD=20 \
        -DREDIS_PLUS_PLUS_BUILD_TEST=OFF
    cmake --build "$work_dir/build" -j "$(nproc)"
    sudo cmake --install "$work_dir/build"
    sudo ldconfig
fi

echo "Done!"
