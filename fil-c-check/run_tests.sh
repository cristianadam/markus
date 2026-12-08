#!/bin/bash
# Host-side wrapper: builds the markus-filc image if needed and runs the
# CommonMark spec suite inside it, with the repo mounted at /src.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"

DOCKER_HOST=unix:///Users/cristian/.colima/default/docker.sock \
  docker build -f "${SCRIPT_DIR}/Dockerfile" -t markus-filc "${REPO_DIR}"

DOCKER_HOST=unix:///Users/cristian/.colima/default/docker.sock \
  docker run --rm -v "${REPO_DIR}:/src" markus-filc