#ifndef X4_CONFIGURACION_H
#define X4_CONFIGURACION_H

typedef struct Config {
  int nivelesDeshacer;  /* pasos máximos de deshacer consecutivos */
  int tamFlecha;        /* longitud de la punta de la flecha en píxeles */
  int anchoBorde;       /* grosor de las líneas */
  int tamTexto;         /* altura de los números de paso en píxeles */
} config;

/* Rellena la configuración con los valores por defecto. */
void configuracionPorDefecto(config *c);

/*
 * Busca y lee x4.conf.
 * - Si rutaExplicita != NULL, solo se intenta esa ruta.
 * - Si es NULL, se busca junto al ejecutable (directorio de /proc/self/exe),
 *   después en $XDG_CONFIG_HOME/x4/x4.conf, ~/.config/x4/x4.conf y ./x4.conf.
 * Devuelve 1 si se leyó un fichero, 0 si no se encontró (se mantienen los
 * valores por defecto) y -1 si se indicó una ruta explícita que no se pudo
 * abrir.
 */
int leerConfiguracion(config *c, const char *rutaExplicita);

#endif
