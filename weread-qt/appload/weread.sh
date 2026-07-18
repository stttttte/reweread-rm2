#!/bin/sh
APP_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
export KO_DIR="${KO_DIR:-/home/root/xovi/exthome/appload/koreader}"
export RM_WEREAD_APP_DIR="${APP_DIR}"
exec "${APP_DIR}/rm_weread_qt" -platform offscreen >"${APP_DIR}/weread.log" 2>&1
