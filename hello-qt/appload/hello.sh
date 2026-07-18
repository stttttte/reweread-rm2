#!/bin/sh
# HelloRM2 启动器 —— offscreen 渲染,自己把画面 blit 到 qtfb(AppLoad 已建 qtfb 会话)
APP_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
exec "${APP_DIR}/helloapp" -platform offscreen >"${APP_DIR}/hello.log" 2>&1
