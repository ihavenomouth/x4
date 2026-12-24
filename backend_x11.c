#include "backend_x11.h"

#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/cursorfont.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct X11Backend {
  Aplicacion *app;
  Display *d;
  int screen;
  Window w;
  GC gc;
  Colormap colormap;
  int tieneColormap;
  int depth;
  Visual *visual;
  int ancho;
  int alto;
  XImage *imagen;
  Cursor cursor;
  int dirty;
  Atom wmDelete;
} X11Backend;

static void marcarSucio(void *ctx) { ((X11Backend *)ctx)->dirty = 1; }

static void destruirImagen(X11Backend *x) {
  if (x->imagen != NULL) {
    XDestroyImage(x->imagen);
    x->imagen = NULL;
  }
}

static int crearImagen(X11Backend *x, int ancho, int alto) {
  if (ancho <= 0 || alto <= 0) {
    return 0;
  }
  destruirImagen(x);
  uint32_t *datos =
      calloc((size_t)ancho * (size_t)alto, sizeof(uint32_t));
  if (datos == NULL) {
    return 0;
  }
  x->imagen = XCreateImage(x->d, x->visual, (unsigned int)x->depth, ZPixmap, 0,
                           (char *)datos, (unsigned int)ancho,
                           (unsigned int)alto, 32, ancho * 4);
  if (x->imagen == NULL) {
    free(datos);
    return 0;
  }
  x->ancho = ancho;
  x->alto = alto;
  aplicacionRedimensionar(x->app, ancho, alto);
  return 1;
}

static void presentar(X11Backend *x) {
  if (x->imagen == NULL) {
    return;
  }
  aplicacionComponer(x->app, (uint32_t *)x->imagen->data, x->ancho, x->alto);
  XPutImage(x->d, x->w, x->gc, x->imagen, 0, 0, 0, 0,
            (unsigned int)x->ancho, (unsigned int)x->alto);
  XFlush(x->d);
  x->dirty = 0;
}

static void cambiarPropiedadAtomos(Display *d, Window w, const char *nombre,
                                   Atom *valores, int num) {
  Atom prop = XInternAtom(d, nombre, False);
  XChangeProperty(d, w, prop, XA_ATOM, 32, PropModeReplace,
                  (unsigned char *)valores, num);
}

int ejecutarX11(Aplicacion *app) {
  X11Backend x;
  memset(&x, 0, sizeof(x));
  x.app = app;

  x.d = XOpenDisplay(NULL);
  if (x.d == NULL) {
    fprintf(stderr, "x4: no se pudo abrir la conexión X11\n");
    return 0;
  }
  x.screen = DefaultScreen(x.d);
  unsigned int anchoPantalla = (unsigned int)DisplayWidth(x.d, x.screen);
  unsigned int altoPantalla = (unsigned int)DisplayHeight(x.d, x.screen);

  XVisualInfo vinfo;
  int useArgb = XMatchVisualInfo(x.d, x.screen, 32, TrueColor, &vinfo);
  XSetWindowAttributes attrs;
  memset(&attrs, 0, sizeof(attrs));
  attrs.event_mask = ExposureMask | KeyPressMask | ButtonPressMask |
                     ButtonReleaseMask | PointerMotionMask |
                     StructureNotifyMask | FocusChangeMask;

  if (useArgb) {
    x.visual = vinfo.visual;
    x.depth = vinfo.depth;
    x.colormap = XCreateColormap(x.d, DefaultRootWindow(x.d), x.visual,
                                 AllocNone);
    x.tieneColormap = 1;
    attrs.colormap = x.colormap;
    attrs.background_pixel = 0;
    attrs.border_pixel = 0;
    x.w = XCreateWindow(x.d, DefaultRootWindow(x.d), 0, 0, anchoPantalla,
                        altoPantalla, 0, (unsigned int)x.depth, InputOutput,
                        x.visual,
                        CWColormap | CWBackPixel | CWBorderPixel | CWEventMask,
                        &attrs);
  } else {
    x.visual = DefaultVisual(x.d, x.screen);
    x.depth = DefaultDepth(x.d, x.screen);
    attrs.background_pixel = BlackPixel(x.d, x.screen);
    attrs.border_pixel = BlackPixel(x.d, x.screen);
    x.w = XCreateWindow(x.d, DefaultRootWindow(x.d), 0, 0, anchoPantalla,
                        altoPantalla, 0, (unsigned int)x.depth, InputOutput,
                        x.visual, CWBackPixel | CWBorderPixel | CWEventMask,
                        &attrs);
  }
  if (x.w == 0) {
    fprintf(stderr, "x4: no se pudo crear la ventana X11\n");
    XCloseDisplay(x.d);
    return 0;
  }

  XStoreName(x.d, x.w, "x4");
  Atom fullscreen = XInternAtom(x.d, "_NET_WM_STATE_FULLSCREEN", False);
  Atom above = XInternAtom(x.d, "_NET_WM_STATE_ABOVE", False);
  Atom estados[2] = {fullscreen, above};
  cambiarPropiedadAtomos(x.d, x.w, "_NET_WM_STATE", estados, 2);
  Atom motif = XInternAtom(x.d, "_MOTIF_WM_HINTS", False);
  unsigned long hints[5] = {2, 0, 0, 0, 0};
  XChangeProperty(x.d, x.w, motif, motif, 32, PropModeReplace,
                  (unsigned char *)hints, 5);
  x.wmDelete = XInternAtom(x.d, "WM_DELETE_WINDOW", False);
  XSetWMProtocols(x.d, x.w, &x.wmDelete, 1);

  x.gc = XCreateGC(x.d, x.w, 0, NULL);
  x.cursor = XCreateFontCursor(x.d, XC_crosshair);
  XDefineCursor(x.d, x.w, x.cursor);

  app->marcarSucio = marcarSucio;
  app->ctx = &x;

  XMapRaised(x.d, x.w);
  XFlush(x.d);

  /* Esperar a que la ventana sea visible antes de pedir foco y teclado. */
  for (;;) {
    XEvent e;
    XNextEvent(x.d, &e);
    if (e.type == MapNotify && e.xmap.window == x.w) {
      break;
    }
    if (e.type == Expose) {
      x.dirty = 1;
    }
    if (e.type == DestroyNotify && e.xdestroywindow.window == x.w) {
      app->salir = 1;
      break;
    }
  }
  if (app->salir) {
    goto fin;
  }

  XSetInputFocus(x.d, x.w, RevertToPointerRoot, CurrentTime);
  XRaiseWindow(x.d, x.w);
  XSync(x.d, False);

  int grabTeclado = XGrabKeyboard(x.d, x.w, False, GrabModeAsync,
                                  GrabModeAsync, CurrentTime);
  if (grabTeclado != GrabSuccess) {
    fprintf(stderr,
            "x4: aviso: no se pudo capturar el teclado X11 (código %d)\n",
            grabTeclado);
  }
  int grabPuntero = XGrabPointer(x.d, x.w, False,
                                 ButtonPressMask | ButtonReleaseMask |
                                     PointerMotionMask,
                                 GrabModeAsync, GrabModeAsync, x.w, x.cursor,
                                 CurrentTime);
  if (grabPuntero != GrabSuccess) {
    fprintf(stderr,
            "x4: aviso: no se pudo capturar el puntero X11 (código %d)\n",
            grabPuntero);
  }
  XSync(x.d, False);

  XWindowAttributes wat;
  if (XGetWindowAttributes(x.d, x.w, &wat)) {
    if (!crearImagen(&x, wat.width, wat.height)) {
      fprintf(stderr, "x4: no se pudo crear el buffer de imagen X11\n");
      goto fin;
    }
  } else if (!crearImagen(&x, (int)anchoPantalla, (int)altoPantalla)) {
    fprintf(stderr, "x4: no se pudo crear el buffer de imagen X11\n");
    goto fin;
  }
  x.dirty = 1;

  while (!app->salir) {
    if (x.dirty) {
      presentar(&x);
    }
    XEvent e;
    XNextEvent(x.d, &e);
    switch (e.type) {
    case Expose:
      if (e.xexpose.count == 0) {
        x.dirty = 1;
      }
      break;
    case ConfigureNotify:
      if (e.xconfigure.width != x.ancho ||
          e.xconfigure.height != x.alto) {
        if (crearImagen(&x, e.xconfigure.width, e.xconfigure.height)) {
          x.dirty = 1;
        }
      }
      break;
    case MotionNotify:
      aplicacionPunteroMover(app, e.xmotion.x, e.xmotion.y);
      break;
    case ButtonPress:
      if (e.xbutton.button == Button1) {
        aplicacionPunteroPulsar(app, e.xbutton.x, e.xbutton.y);
      }
      break;
    case ButtonRelease:
      if (e.xbutton.button == Button1) {
        aplicacionPunteroSoltar(app, e.xbutton.x, e.xbutton.y);
      }
      break;
    case KeyPress: {
      KeySym ks = XLookupKeysym(&e.xkey, 0);
      if (ks != NoSymbol) {
        aplicacionTecla(app, (uint32_t)ks);
      }
      break;
    }
    case ClientMessage:
      if ((Atom)e.xclient.data.l[0] == x.wmDelete) {
        app->salir = 1;
      }
      break;
    case FocusOut:
      /* Si el gestor de ventanas intenta quitar el foco, recuperarlo. */
      if (!app->salir && x.w != 0) {
        XSetInputFocus(x.d, x.w, RevertToPointerRoot, CurrentTime);
      }
      break;
    default:
      break;
    }
  }

fin:
  XUngrabKeyboard(x.d, CurrentTime);
  XUngrabPointer(x.d, CurrentTime);
  destruirImagen(&x);
  if (x.cursor != 0) {
    XFreeCursor(x.d, x.cursor);
  }
  if (x.gc != NULL) {
    XFreeGC(x.d, x.gc);
  }
  if (x.w != 0) {
    XDestroyWindow(x.d, x.w);
  }
  if (x.tieneColormap) {
    XFreeColormap(x.d, x.colormap);
  }
  XCloseDisplay(x.d);
  return 1;
}
