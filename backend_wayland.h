#ifndef X4_BACKEND_WAYLAND_H
#define X4_BACKEND_WAYLAND_H

#include "aplicacion.h"

/* Devuelve 1 si la sesión se ejecutó y terminó correctamente, 0 si no se pudo
 * iniciar el backend Wayland. */
int ejecutarWayland(Aplicacion *app);

#endif
