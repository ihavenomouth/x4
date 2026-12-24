#include "aplicacion.h"

#include <string.h>

#define KS_ESCAPE 0xff1b
#define KS_BACKSPACE 0xff08
#define KS_SHIFT_L 0xffe1
#define KS_SHIFT_R 0xffe2
#define KS_CONTROL_L 0xffe3
#define KS_CONTROL_R 0xffe4

static void solicitarRedibujado(Aplicacion *a) {
  if (a->marcarSucio != NULL) {
    a->marcarSucio(a->ctx);
  }
}

void aplicacionInicializar(Aplicacion *a, const config *cfg,
                           void (*marcarSucio)(void *), void *ctx) {
  memset(a, 0, sizeof(*a));
  a->cfg = *cfg;
  a->herramienta = 'r';
  a->color = 0xFFFF3333; /* rojo opaco */
  a->numeroPaso = 1;
  a->pasosDeshacerRestantes = cfg->nivelesDeshacer;
  a->marcarSucio = marcarSucio;
  a->ctx = ctx;
  a->cursorConocido = 0;
  if (!lienzoInicializar(&a->lienzo, 1, 1)) {
    a->salir = 1;
  }
}

void aplicacionLiberar(Aplicacion *a) { lienzoLiberar(&a->lienzo); }

void aplicacionRedimensionar(Aplicacion *a, int ancho, int alto) {
  if (ancho <= 0 || alto <= 0) {
    return;
  }
  if (!lienzoRedimensionar(&a->lienzo, ancho, alto)) {
    return;
  }
  if (!a->cursorConocido) {
    a->cursorX = ancho / 2;
    a->cursorY = alto / 2;
  }
  solicitarRedibujado(a);
}

void aplicacionPunteroMover(Aplicacion *a, int x, int y) {
  a->cursorX = x;
  a->cursorY = y;
  a->cursorConocido = 1;
  if (a->dibujando) {
    a->preview.x1 = x;
    a->preview.y1 = y;
    solicitarRedibujado(a);
  }
}

void aplicacionPunteroPulsar(Aplicacion *a, int x, int y) {
  if (a->dibujando) {
    return;
  }
  a->cursorX = x;
  a->cursorY = y;
  a->cursorConocido = 1;
  a->dibujando = 1;
  memset(&a->preview, 0, sizeof(a->preview));
  a->preview.tipo = (a->herramienta == 'a') ? FIG_FLECHA : FIG_RECTANGULO;
  a->preview.x0 = x;
  a->preview.y0 = y;
  a->preview.x1 = x;
  a->preview.y1 = y;
  a->preview.color = a->color;
  a->preview.grosor = a->cfg.anchoBorde;
  a->preview.parametro = a->cfg.tamFlecha;
  solicitarRedibujado(a);
}

void aplicacionPunteroSoltar(Aplicacion *a, int x, int y) {
  if (!a->dibujando) {
    return;
  }
  a->cursorX = x;
  a->cursorY = y;
  a->cursorConocido = 1;
  a->preview.x1 = x;
  a->preview.y1 = y;

  int sinMovimiento =
      (a->preview.x0 == a->preview.x1 && a->preview.y0 == a->preview.y1);
  if (!sinMovimiento) {
    if (lienzoAgregarFigura(&a->lienzo, &a->preview)) {
      a->pasosDeshacerRestantes = a->cfg.nivelesDeshacer;
    }
  }
  a->dibujando = 0;
  solicitarRedibujado(a);
}

void aplicacionPunteroCancelar(Aplicacion *a) {
  if (a->dibujando) {
    a->dibujando = 0;
    solicitarRedibujado(a);
  }
}

static void cambiarColor(Aplicacion *a, uint32_t color) {
  a->color = color;
}

static void agregarNumero(Aplicacion *a) {
  if (a->dibujando) {
    return;
  }
  int x = a->cursorX;
  int y = a->cursorY;
  if (!a->cursorConocido) {
    x = a->lienzo.ancho / 2;
    y = a->lienzo.alto / 2;
  }
  Figura f;
  memset(&f, 0, sizeof(f));
  f.tipo = FIG_NUMERO;
  f.x0 = x;
  f.y0 = y;
  f.color = a->color;
  f.parametro = a->cfg.tamTexto;
  f.grosor = a->cfg.tamTexto / 12;
  if (f.grosor < 2) {
    f.grosor = 2;
  }
  f.numero = a->numeroPaso;
  if (lienzoAgregarFigura(&a->lienzo, &f)) {
    a->pasosDeshacerRestantes = a->cfg.nivelesDeshacer;
    a->numeroPaso++;
    if (a->numeroPaso > 9) {
      a->numeroPaso = 1;
    }
  }
  solicitarRedibujado(a);
}

static void deshacer(Aplicacion *a) {
  if (a->dibujando || a->pasosDeshacerRestantes <= 0) {
    return;
  }
  Figura quitada;
  if (lienzoQuitarUltima(&a->lienzo, &quitada)) {
    a->pasosDeshacerRestantes--;
    if (quitada.tipo == FIG_NUMERO) {
      a->numeroPaso = quitada.numero;
    }
    solicitarRedibujado(a);
  }
}

void aplicacionTecla(Aplicacion *a, uint32_t keysym) {
  switch (keysym) {
  case KS_ESCAPE:
  case 'q':
  case 'Q':
    a->salir = 1;
    break;

  case KS_CONTROL_L:
  case KS_CONTROL_R:
  case 'c':
  case 'C':
    a->herramienta = 'r';
    break;

  case KS_SHIFT_L:
  case KS_SHIFT_R:
  case 'a':
  case 'A':
    a->herramienta = 'a';
    break;

  case '1':
  case 'r':
  case 'R':
    cambiarColor(a, 0xFFFF3333);
    break;
  case '2':
  case 'b':
  case 'B':
    cambiarColor(a, 0xFF3333FF);
    break;
  case '3':
  case 'y':
  case 'Y':
    cambiarColor(a, 0xFFFFFF33);
    break;
  case '4':
  case 'g':
  case 'G':
    cambiarColor(a, 0xFF33FF33);
    break;
  case '5':
  case 'w':
  case 'W':
    cambiarColor(a, 0xFFFFFFFF);
    break;

  case 'n':
  case 'N':
    agregarNumero(a);
    break;

  case 'u':
  case 'U':
  case KS_BACKSPACE:
    deshacer(a);
    break;

  default:
    /* Teclas desconocidas: se ignoran. */
    break;
  }
}

void aplicacionComponer(const Aplicacion *a, uint32_t *destino, int ancho,
                        int alto) {
  lienzoComponer(&a->lienzo, &a->preview, a->dibujando, destino, ancho, alto);
}
