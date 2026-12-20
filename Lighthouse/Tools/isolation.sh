#!/usr/bin/env bash
# Execute the shared gameplay and disk tests as an unprivileged user with no network.
set -euo pipefail
cd "$(dirname "$0")/.."
docker run --rm --network none --read-only --cap-drop ALL --security-opt no-new-privileges \
  --user "$(id -u):$(id -g)" --pids-limit 64 --memory 768m \
  -v "$PWD/build/route-test:/route:ro" -v "$PWD/build/security-test:/security:ro" \
  -v "$PWD/Content/Field:/game/Content/Field:ro" --tmpfs /game/build:rw,noexec,mode=1777 \
  -w /game debian:trixie-slim@sha256:353279db7fe205451ab3aaf24621c31ce51c344b72fc8a1e9e8003dc03833747 \
  /bin/sh -ec '/route; /security'
