#!/bin/sh
set -eu

CONFIG_DIR="/app/config"
DEFAULT_DIR="/app/default-config"
TARGET_CFG="$CONFIG_DIR/config.yaml"
DEFAULT_CFG="$DEFAULT_DIR/config.yaml"

echo "[entrypoint] starting init"

# ensure config dir exists
if [ ! -d "$CONFIG_DIR" ]; then
  mkdir -p "$CONFIG_DIR"
fi

# populate config.yaml if missing
if [ ! -f "$TARGET_CFG" ]; then
  if [ -f "$DEFAULT_CFG" ]; then
    cp -f "$DEFAULT_CFG" "$TARGET_CFG"
    echo "[entrypoint] populated config.yaml to $TARGET_CFG"
  else
    echo "[entrypoint] ERROR: default config not found at $DEFAULT_CFG" >&2
    exit 1
  fi
fi

# database initialization removed per user request
echo "[entrypoint] init complete"
exec "$@"