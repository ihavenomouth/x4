#ifndef X4_APLICACION_H
#define X4_APLICACION_H

#include <stdint.h>

#include "configuracion.h"
#include "lienzo.h"

typedef struct Aplicacion {
  config cfg;
  Lienzo lienzo;

  char herramienta;      /* 'r' rectángulo, 'a' flecha */
  uint32_t color;        /* 0xAARRGGBB */
  int numeroPaso;
  int pasosDeshacerRestantes;

  int dibujando;
  Figura preview;
  int cursorConocido;
  int cursorX;
  int cursorY;

  int salir;

  void (*marcarSucio)(void *ctx);
  void *ctx;
} Aplicacion;

void aplicacionInicializar(Aplicacion *a, const config *cfg,
                           void (*marcarSucio)(void *), void *ctx);
void aplicacionLiberar(Aplicacion *a);
void aplicacionRedimensionar(Aplicacion *a, int ancho, int alto);
void aplicacionPunteroMover(Aplicacion *a, int x, int y);
void aplicacionPunteroPulsar(Aplicacion *a, int x, int y);
void aplicacionPunteroSoltar(Aplicacion *a, int x, int y);
void aplicacionPunteroCancelar(Aplicacion *a);
void aplicacionTecla(Aplicacion *a, uint32_t keysym);
void aplicacionComponer(const Aplicacion *a, uint32_t *destino, int ancho,
                        int alto);

#endif
