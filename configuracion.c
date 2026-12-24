#define _POSIX_C_SOURCE 200809L

#include "configuracion.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void configuracionPorDefecto(config *c) {
  c->nivelesDeshacer = 10;
  c->tamFlecha = 20;
  c->anchoBorde = 5;
  c->tamTexto = 36;
}

static char *recortar(char *s) {
  while (*s && isspace((unsigned char)*s)) {
    s++;
  }
  size_t len = strlen(s);
  while (len > 0 && isspace((unsigned char)s[len - 1])) {
    s[--len] = '\0';
  }
  return s;
}

static int parsearEntero(const char *texto, int *resultado) {
  if (*texto == '\0') {
    return 0;
  }
  errno = 0;
  char *fin = NULL;
  long valor = strtol(texto, &fin, 10);
  if (errno != 0 || fin == texto) {
    return 0;
  }
  while (*fin && isspace((unsigned char)*fin)) {
    fin++;
  }
  if (*fin != '\0' || valor < INT_MIN || valor > INT_MAX) {
    return 0;
  }
  *resultado = (int)valor;
  return 1;
}

static void leerLineas(FILE *f, config *c, const char *ruta) {
  char linea[2048];
  int numeroLinea = 0;

  while (fgets(linea, sizeof(linea), f) != NULL) {
    numeroLinea++;

    /* Si la línea es demasiado larga, descartar el resto. */
    size_t len = strlen(linea);
    if (len == sizeof(linea) - 1 && linea[len - 1] != '\n') {
      int ch;
      while ((ch = fgetc(f)) != '\n' && ch != EOF) {
      }
      fprintf(stderr, "x4: %s:%d: línea demasiado larga, ignorada\n", ruta,
              numeroLinea);
      continue;
    }

    /* Comentarios: desde el primer '#' hasta el final de la línea. */
    char *almohadilla = strchr(linea, '#');
    if (almohadilla != NULL) {
      *almohadilla = '\0';
    }

    char *p = recortar(linea);
    if (*p == '\0') {
      continue;
    }

    /* Clave: todo hasta espacio, tabulador o '='. */
    char *clave = p;
    while (*p && !isspace((unsigned char)*p) && *p != '=') {
      p++;
    }
    if (*p != '\0') {
      char guardado = *p;
      *p++ = '\0';
      (void)guardado;
    }

    while (*p && isspace((unsigned char)*p)) {
      p++;
    }
    if (*p == '=') {
      p++;
      while (*p && isspace((unsigned char)*p)) {
        p++;
      }
    }
    char *valor = recortar(p);

    if (*valor == '\0') {
      fprintf(stderr, "x4: %s:%d: falta el valor de '%s', ignorado\n", ruta,
              numeroLinea, clave);
      continue;
    }

    int entero = 0;
    if (strcmp(clave, "nivelesDeshacer") == 0) {
      if (!parsearEntero(valor, &entero) || entero < 1 || entero > 100) {
        fprintf(stderr,
                "x4: %s:%d: nivelesDeshacer inválido (1..100), usando %d\n",
                ruta, numeroLinea, c->nivelesDeshacer);
      } else {
        c->nivelesDeshacer = entero;
      }
    } else if (strcmp(clave, "tamFlecha") == 0) {
      if (!parsearEntero(valor, &entero) || entero < 1 || entero > 1000) {
        fprintf(stderr, "x4: %s:%d: tamFlecha inválido (1..1000), usando %d\n",
                ruta, numeroLinea, c->tamFlecha);
      } else {
        c->tamFlecha = entero;
      }
    } else if (strcmp(clave, "anchoBorde") == 0) {
      if (!parsearEntero(valor, &entero) || entero < 1 || entero > 100) {
        fprintf(stderr, "x4: %s:%d: anchoBorde inválido (1..100), usando %d\n",
                ruta, numeroLinea, c->anchoBorde);
      } else {
        c->anchoBorde = entero;
      }
    } else if (strcmp(clave, "tamTexto") == 0) {
      if (!parsearEntero(valor, &entero) || entero < 8 || entero > 500) {
        fprintf(stderr, "x4: %s:%d: tamTexto inválido (8..500), usando %d\n",
                ruta, numeroLinea, c->tamTexto);
      } else {
        c->tamTexto = entero;
      }
    } else {
      fprintf(stderr, "x4: %s:%d: clave desconocida '%s', ignorada\n", ruta,
              numeroLinea, clave);
    }
  }
}

static int rutaJuntoAlEjecutable(char *salida, size_t tam) {
  ssize_t n = readlink("/proc/self/exe", salida, tam - 1);
  if (n <= 0 || (size_t)n >= tam) {
    return 0;
  }
  salida[n] = '\0';
  char *barra = strrchr(salida, '/');
  if (barra == NULL) {
    return 0;
  }
  const char *nombre = "x4.conf";
  size_t base = (size_t)(barra - salida) + 1;
  if (base + strlen(nombre) + 1 > tam) {
    return 0;
  }
  memcpy(salida + base, nombre, strlen(nombre) + 1);
  return 1;
}

static int probarRuta(config *c, const char *ruta) {
  FILE *f = fopen(ruta, "r");
  if (f == NULL) {
    return 0;
  }
  leerLineas(f, c, ruta);
  fclose(f);
  return 1;
}

int leerConfiguracion(config *c, const char *rutaExplicita) {
  configuracionPorDefecto(c);

  if (rutaExplicita != NULL) {
    if (probarRuta(c, rutaExplicita)) {
      return 1;
    }
    fprintf(stderr,
            "x4: no se pudo abrir el fichero de configuración '%s': %s\n"
            "x4: se usarán los valores por defecto\n",
            rutaExplicita, strerror(errno));
    return -1;
  }

  char ruta[4096];
  if (rutaJuntoAlEjecutable(ruta, sizeof(ruta)) && probarRuta(c, ruta)) {
    return 1;
  }

  const char *xdg = getenv("XDG_CONFIG_HOME");
  if (xdg != NULL && *xdg != '\0') {
    int n = snprintf(ruta, sizeof(ruta), "%s/x4/x4.conf", xdg);
    if (n > 0 && (size_t)n < sizeof(ruta) && probarRuta(c, ruta)) {
      return 1;
    }
  }

  const char *home = getenv("HOME");
  if (home != NULL && *home != '\0') {
    int n = snprintf(ruta, sizeof(ruta), "%s/.config/x4/x4.conf", home);
    if (n > 0 && (size_t)n < sizeof(ruta) && probarRuta(c, ruta)) {
      return 1;
    }
  }

  if (probarRuta(c, "x4.conf")) {
    return 1;
  }

  /* Sin fichero: los valores por defecto ya están cargados. */
  return 0;
}
