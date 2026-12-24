#include "lienzo.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static inline void ponerPixel(uint32_t *buffer, int ancho, int alto, int x,
                              int y, uint32_t color) {
  if (x < 0 || y < 0 || x >= ancho || y >= alto) {
    return;
  }
  buffer[(size_t)y * (size_t)ancho + (size_t)x] = color;
}

static void sello(uint32_t *buffer, int ancho, int alto, int cx, int cy,
                  int grosor, uint32_t color) {
  int r = grosor / 2;
  int g2 = grosor * grosor;
  for (int dy = -r; dy <= r; dy++) {
    for (int dx = -r; dx <= r; dx++) {
      if (4 * (dx * dx + dy * dy) <= g2) {
        ponerPixel(buffer, ancho, alto, cx + dx, cy + dy, color);
      }
    }
  }
}

static void dibujarLinea(uint32_t *buffer, int ancho, int alto, int x0, int y0,
                         int x1, int y1, int grosor, uint32_t color) {
  if (grosor < 1) {
    grosor = 1;
  }
  int dx = abs(x1 - x0);
  int dy = -abs(y1 - y0);
  int sx = (x0 < x1) ? 1 : -1;
  int sy = (y0 < y1) ? 1 : -1;
  int err = dx + dy;

  for (;;) {
    sello(buffer, ancho, alto, x0, y0, grosor, color);
    if (x0 == x1 && y0 == y1) {
      break;
    }
    int e2 = 2 * err;
    if (e2 >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}

static void dibujarRectangulo(uint32_t *buffer, int ancho, int alto,
                              const Figura *f) {
  int xs = f->x0 < f->x1 ? f->x0 : f->x1;
  int xe = f->x0 < f->x1 ? f->x1 : f->x0;
  int ys = f->y0 < f->y1 ? f->y0 : f->y1;
  int ye = f->y0 < f->y1 ? f->y1 : f->y0;

  dibujarLinea(buffer, ancho, alto, xs, ys, xe, ys, f->grosor, f->color);
  dibujarLinea(buffer, ancho, alto, xe, ys, xe, ye, f->grosor, f->color);
  dibujarLinea(buffer, ancho, alto, xe, ye, xs, ye, f->grosor, f->color);
  dibujarLinea(buffer, ancho, alto, xs, ye, xs, ys, f->grosor, f->color);
}

static void dibujarFlecha(uint32_t *buffer, int ancho, int alto,
                          const Figura *f) {
  int x0 = f->x0;
  int y0 = f->y0;
  int x1 = f->x1;
  int y1 = f->y1;
  int tam = f->parametro;

  /* La punta está en (x0, y0) y la cola en (x1, y1), como en la versión X11. */
  dibujarLinea(buffer, ancho, alto, x0, y0, x1, y1, f->grosor, f->color);

  double angulo = atan2((double)(y1 - y0), (double)(x1 - x0));
  double apertura = M_PI / 4.0;
  int fx1 = (int)lround(x0 + tam * cos(angulo + apertura));
  int fy1 = (int)lround(y0 + tam * sin(angulo + apertura));
  int fx2 = (int)lround(x0 + tam * cos(angulo - apertura));
  int fy2 = (int)lround(y0 + tam * sin(angulo - apertura));

  dibujarLinea(buffer, ancho, alto, x0, y0, fx1, fy1, f->grosor, f->color);
  dibujarLinea(buffer, ancho, alto, x0, y0, fx2, fy2, f->grosor, f->color);
}

static void dibujarPolilinea(uint32_t *buffer, int ancho, int alto,
                             const int *puntos, int numPuntos, int grosor,
                             uint32_t color) {
  for (int i = 0; i + 1 < numPuntos; i++) {
    dibujarLinea(buffer, ancho, alto, puntos[i * 2], puntos[i * 2 + 1],
                 puntos[(i + 1) * 2], puntos[(i + 1) * 2 + 1], grosor, color);
  }
}

/* Segmentos de un dígito de 7 segmentos, en coordenadas 0..w, 0..h. */
static void dibujarDigito(uint32_t *buffer, int ancho, int alto, int digito,
                          int x, int y, int altoTexto, int grosor,
                          uint32_t color) {
  int w = (int)(altoTexto * 0.55);
  if (w < 3) {
    w = 3;
  }
  int h = altoTexto;
  int xr = x + w;
  int ym = y + h / 2;
  int yb = y + h;

  /* bits: a=1 b=2 c=4 d=8 e=16 f=32 g=64 */
  static const unsigned char mapa[10] = {
      0x3F, /* 0: a b c d e f */
      0x06, /* 1: b c */
      0x5B, /* 2: a b d e g */
      0x4F, /* 3: a b c d g */
      0x66, /* 4: b c f g */
      0x6D, /* 5: a c d f g */
      0x7D, /* 6: a c d e f g */
      0x07, /* 7: a b c */
      0x7F, /* 8: todos */
      0x6F  /* 9: a b c d f g */
  };
  unsigned char s = mapa[digito % 10];

  if ((digito % 10) == 1) {
    /* El 1 se centra en su casilla en vez de quedar pegado a la derecha. */
    int xc = x + w / 2;
    dibujarLinea(buffer, ancho, alto, xc, y, xc, yb, grosor, color);
    return;
  }

  if (s & 0x01) dibujarLinea(buffer, ancho, alto, x, y, xr, y, grosor, color);
  if (s & 0x02) dibujarLinea(buffer, ancho, alto, xr, y, xr, ym, grosor, color);
  if (s & 0x04) dibujarLinea(buffer, ancho, alto, xr, ym, xr, yb, grosor, color);
  if (s & 0x08) dibujarLinea(buffer, ancho, alto, xr, yb, x, yb, grosor, color);
  if (s & 0x10) dibujarLinea(buffer, ancho, alto, x, yb, x, ym, grosor, color);
  if (s & 0x20) dibujarLinea(buffer, ancho, alto, x, ym, x, y, grosor, color);
  if (s & 0x40) dibujarLinea(buffer, ancho, alto, x, ym, xr, ym, grosor, color);
}

static void dibujarParentesis(uint32_t *buffer, int ancho, int alto, int x,
                              int y, int altoTexto, int grosor, uint32_t color,
                              int izquierdo) {
  int w = altoTexto / 4;
  if (w < 3) {
    w = 3;
  }
  int h = altoTexto;
  int puntos[8];
  if (izquierdo) {
    puntos[0] = x + w;  puntos[1] = y;
    puntos[2] = x;      puntos[3] = y + h / 3;
    puntos[4] = x;      puntos[5] = y + (2 * h) / 3;
    puntos[6] = x + w;  puntos[7] = y + h;
  } else {
    puntos[0] = x;      puntos[1] = y;
    puntos[2] = x + w;  puntos[3] = y + h / 3;
    puntos[4] = x + w;  puntos[5] = y + (2 * h) / 3;
    puntos[6] = x;      puntos[7] = y + h;
  }
  dibujarPolilinea(buffer, ancho, alto, puntos, 4, grosor, color);
}

static void dibujarNumero(uint32_t *buffer, int ancho, int alto,
                          const Figura *f) {
  int altoTexto = f->parametro;
  if (altoTexto < 8) {
    altoTexto = 8;
  }
  int grosor = f->grosor > 0 ? f->grosor : 2;
  int anchoParen = altoTexto / 4;
  if (anchoParen < 3) {
    anchoParen = 3;
  }
  int anchoDigito = (int)(altoTexto * 0.55);
  if (anchoDigito < 3) {
    anchoDigito = 3;
  }
  int hueco = altoTexto / 8;
  if (hueco < 2) {
    hueco = 2;
  }
  /* Se dibuja con la línea base en (x0, y0), como XDrawString. */
  int x = f->x0;
  int y = f->y0 - altoTexto;

  dibujarParentesis(buffer, ancho, alto, x, y, altoTexto, grosor, f->color, 1);
  x += anchoParen + hueco;
  dibujarDigito(buffer, ancho, alto, f->numero, x, y, altoTexto, grosor,
                f->color);
  x += anchoDigito + hueco;
  dibujarParentesis(buffer, ancho, alto, x, y, altoTexto, grosor, f->color, 0);
}

void lienzoDibujarFigura(uint32_t *buffer, int ancho, int alto,
                         const Figura *f) {
  if (buffer == NULL || f == NULL || ancho <= 0 || alto <= 0) {
    return;
  }
  switch (f->tipo) {
  case FIG_RECTANGULO:
    dibujarRectangulo(buffer, ancho, alto, f);
    break;
  case FIG_FLECHA:
    dibujarFlecha(buffer, ancho, alto, f);
    break;
  case FIG_NUMERO:
    dibujarNumero(buffer, ancho, alto, f);
    break;
  }
}

static void repintarBase(Lienzo *l) {
  if (l->base == NULL) {
    return;
  }
  memset(l->base, 0, (size_t)l->ancho * (size_t)l->alto * sizeof(uint32_t));
  for (size_t i = 0; i < l->numFiguras; i++) {
    lienzoDibujarFigura(l->base, l->ancho, l->alto, &l->historial[i]);
  }
}

int lienzoInicializar(Lienzo *l, int ancho, int alto) {
  memset(l, 0, sizeof(*l));
  l->ancho = ancho;
  l->alto = alto;
  l->base = calloc((size_t)ancho * (size_t)alto, sizeof(uint32_t));
  if (l->base == NULL) {
    return 0;
  }
  return 1;
}

void lienzoLiberar(Lienzo *l) {
  free(l->base);
  free(l->historial);
  memset(l, 0, sizeof(*l));
}

int lienzoRedimensionar(Lienzo *l, int ancho, int alto) {
  if (ancho <= 0 || alto <= 0) {
    return 0;
  }
  if (ancho == l->ancho && alto == l->alto) {
    return 1;
  }
  uint32_t *nuevo =
      calloc((size_t)ancho * (size_t)alto, sizeof(uint32_t));
  if (nuevo == NULL) {
    return 0;
  }
  free(l->base);
  l->base = nuevo;
  l->ancho = ancho;
  l->alto = alto;
  repintarBase(l);
  return 1;
}

int lienzoAgregarFigura(Lienzo *l, const Figura *f) {
  if (l->numFiguras == l->capFiguras) {
    size_t nuevaCap = l->capFiguras == 0 ? 64 : l->capFiguras * 2;
    Figura *nuevo = realloc(l->historial, nuevaCap * sizeof(Figura));
    if (nuevo == NULL) {
      return 0;
    }
    l->historial = nuevo;
    l->capFiguras = nuevaCap;
  }
  l->historial[l->numFiguras++] = *f;
  if (l->base != NULL) {
    lienzoDibujarFigura(l->base, l->ancho, l->alto, f);
  }
  return 1;
}

int lienzoQuitarUltima(Lienzo *l, Figura *salida) {
  if (l->numFiguras == 0) {
    return 0;
  }
  if (salida != NULL) {
    *salida = l->historial[l->numFiguras - 1];
  }
  l->numFiguras--;
  repintarBase(l);
  return 1;
}

void lienzoComponer(const Lienzo *l, const Figura *preview, int hayPreview,
                    uint32_t *destino, int ancho, int alto) {
  if (destino == NULL || ancho <= 0 || alto <= 0) {
    return;
  }
  if (l->base != NULL && l->ancho == ancho && l->alto == alto) {
    memcpy(destino, l->base, (size_t)ancho * (size_t)alto * sizeof(uint32_t));
  } else {
    memset(destino, 0, (size_t)ancho * (size_t)alto * sizeof(uint32_t));
    for (size_t i = 0; i < l->numFiguras; i++) {
      lienzoDibujarFigura(destino, ancho, alto, &l->historial[i]);
    }
  }
  if (hayPreview && preview != NULL) {
    lienzoDibujarFigura(destino, ancho, alto, preview);
  }
}
