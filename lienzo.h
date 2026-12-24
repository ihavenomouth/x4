#ifndef X4_LIENZO_H
#define X4_LIENZO_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
  FIG_RECTANGULO = 0,
  FIG_FLECHA = 1,
  FIG_NUMERO = 2
} TipoFigura;

typedef struct Figura {
  TipoFigura tipo;
  int x0, y0;
  int x1, y1;
  uint32_t color;  /* 0xAARRGGBB */
  int grosor;
  int parametro;   /* tamaño de flecha o de texto */
  int numero;      /* para FIG_NUMERO */
} Figura;

/*
 * Lienzo con historial vectorial. El fondo es transparente (alfa 0) y las
 * figuras se dibujan en un buffer ARGB. Permite deshacer, redibujar tras
 * exponer la ventana y componer una previsualización sin usar XOR.
 */
typedef struct Lienzo {
  int ancho;
  int alto;
  uint32_t *base;
  Figura *historial;
  size_t numFiguras;
  size_t capFiguras;
} Lienzo;

int lienzoInicializar(Lienzo *l, int ancho, int alto);
void lienzoLiberar(Lienzo *l);
int lienzoRedimensionar(Lienzo *l, int ancho, int alto);
int lienzoAgregarFigura(Lienzo *l, const Figura *f);
int lienzoQuitarUltima(Lienzo *l, Figura *salida);

/* Dibuja el lienzo completo en 'destino' y, si procede, la figura provisional. */
void lienzoComponer(const Lienzo *l, const Figura *preview, int hayPreview,
                    uint32_t *destino, int ancho, int alto);

/* Dibuja una figura directamente sobre un buffer ARGB. */
void lienzoDibujarFigura(uint32_t *buffer, int ancho, int alto,
                         const Figura *f);

#endif
