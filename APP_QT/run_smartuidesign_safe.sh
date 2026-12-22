#!/usr/bin/env bash
set -e
APP_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
APP="$APP_DIR/smartuidesign"
if [[ ! -x "$APP" ]]; then
  echo "Chưa có executable: $APP"
  echo "Hãy build project bằng Qt 5.12.2 trước."
  exit 1
fi
export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-xcb}"
export QTWEBENGINE_CHROMIUM_FLAGS="${QTWEBENGINE_CHROMIUM_FLAGS:---disable-gpu --disable-gpu-compositing --no-sandbox}"
exec "$APP" "$@"
