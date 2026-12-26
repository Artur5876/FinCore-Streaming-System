#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."

./scripts/build.sh
exec ./build/fincore_app "$@"
