#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."

echo "Removing build/..."
rm -rf build/
echo "Done!"
