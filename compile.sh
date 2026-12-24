#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

gcc -Wall -Wextra -Wpedantic -std=gnu11 \
  -Ithird_party/wayland -Ithird_party/xkbcommon \
  x4.c \
  configuracion.c \
  lienzo.c \
  aplicacion.c \
  backend_wayland.c \
  backend_x11.c \
  third_party/wayland/wlr-layer-shell-protocol.c \
  third_party/wayland/xdg_popup_stub.c \
  -o x4 \
  -l:libwayland-client.so.0 \
  -l:libxkbcommon.so.0 \
  -lX11 \
  -lm
