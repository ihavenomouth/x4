/*
 * El código generado de wlr-layer-shell referencia a xdg_popup_interface
 * porque el protocolo incluye la petición opcional get_popup (xdg-shell).
 * x4 no usa esa petición, así que basta con definir el símbolo para enlazar
 * sin arrastrar todo el protocolo xdg-shell.
 */
#include "wayland-util.h"

const struct wl_interface xdg_popup_interface = {
    .name = "xdg_popup",
    .version = 1,
    .method_count = 0,
    .methods = NULL,
    .event_count = 0,
    .events = NULL,
};
