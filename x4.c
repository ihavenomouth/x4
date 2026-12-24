#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aplicacion.h"
#include "backend_wayland.h"
#include "backend_x11.h"
#include "configuracion.h"

#define VERSION "1.1.0"

static void mostrarAyuda(const char *programa) {
  printf(
      "Uso: %s [opciones]\n"
      "\n"
      "Pizarra para dibujar sobre la pantalla (Wayland nativo y X11).\n"
      "\n"
      "Opciones:\n"
      "  --config RUTA   leer la configuración de RUTA\n"
      "  --wayland       usar solo el backend Wayland\n"
      "  --x11           usar solo el backend X11\n"
      "  --version       mostrar la versión\n"
      "  --help          mostrar esta ayuda\n"
      "\n"
      "Sin --config se busca x4.conf junto al ejecutable, después en\n"
      "$XDG_CONFIG_HOME/x4/x4.conf, ~/.config/x4/x4.conf y ./x4.conf.\n"
      "Si no se encuentra ninguno se usan los valores por defecto.\n"
      "\n"
      "Teclas:\n"
      "  Ctrl o c        rectángulo\n"
      "  Shift o a       flecha\n"
      "  1..5 / r b y g w  colores: rojo, azul, amarillo, verde, blanco\n"
      "  n               número de paso\n"
      "  u o Retroceso   deshacer\n"
      "  Esc o q         salir\n",
      programa);
}

int main(int argc, char **argv) {
  const char *rutaConfig = NULL;
  int forzarWayland = 0;
  int forzarX11 = 0;

  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
      mostrarAyuda(argv[0]);
      return 0;
    } else if (strcmp(argv[i], "--version") == 0) {
      printf("x4 %s\n", VERSION);
      return 0;
    } else if (strcmp(argv[i], "--config") == 0) {
      if (i + 1 >= argc) {
        fprintf(stderr, "x4: falta la ruta después de --config\n");
        return 2;
      }
      rutaConfig = argv[++i];
    } else if (strcmp(argv[i], "--wayland") == 0) {
      forzarWayland = 1;
    } else if (strcmp(argv[i], "--x11") == 0) {
      forzarX11 = 1;
    } else {
      fprintf(stderr, "x4: opción desconocida '%s' (usa --help)\n", argv[i]);
      return 2;
    }
  }
  if (forzarWayland && forzarX11) {
    fprintf(stderr, "x4: --wayland y --x11 son incompatibles\n");
    return 2;
  }

  config cfg;
  leerConfiguracion(&cfg, rutaConfig);

  Aplicacion app;
  aplicacionInicializar(&app, &cfg, NULL, NULL);
  if (app.salir) {
    fprintf(stderr, "x4: no se pudo inicializar el lienzo\n");
    aplicacionLiberar(&app);
    return 1;
  }

  const char *waylandDisplay = getenv("WAYLAND_DISPLAY");
  int hayWayland = waylandDisplay != NULL && *waylandDisplay != '\0';
  int hayX11 = getenv("DISPLAY") != NULL && *getenv("DISPLAY") != '\0';
  int ejecutado = 0;

  if (forzarWayland || (!forzarX11 && hayWayland)) {
    if (ejecutarWayland(&app)) {
      ejecutado = 1;
    } else if (forzarWayland) {
      aplicacionLiberar(&app);
      return 1;
    } else {
      fprintf(stderr, "x4: Wayland no disponible; probando X11\n");
    }
  }

  if (!ejecutado && !forzarWayland) {
    if (forzarX11 || hayX11) {
      if (ejecutarX11(&app)) {
        ejecutado = 1;
      } else {
        fprintf(stderr, "x4: no se pudo iniciar el backend X11\n");
      }
    } else {
      fprintf(stderr,
            "x4: no hay sesión gráfica disponible (ni WAYLAND_DISPLAY ni "
            "DISPLAY)\n");
    }
  }

  aplicacionLiberar(&app);
  return ejecutado ? 0 : 1;
}
