#ifndef X4_BACKEND_X11_H
#define X4_BACKEND_X11_H

#include "aplicacion.h"

/* Devuelve 1 si la sesión se ejecutó y terminó correctamente, 0 si no se pudo
 * iniciar el backend X11. */
int ejecutarX11(Aplicacion *app);

#endif
