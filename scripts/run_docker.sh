#!/bin/bash
# Usage: run_docker.sh [SERVICE...]   (no service starts both postgres and redis)
set -euo pipefail
cd "$(dirname "$0")/.."

docker compose -f docker/docker-compose.yml up -d --wait "$@"
docker compose -f docker/docker-compose.yml ps
