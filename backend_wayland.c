#define _GNU_SOURCE

#include "backend_wayland.h"

#include <errno.h>
#include <fcntl.h>
#include <linux/input-event-codes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include <wayland-client.h>
#include <xkbcommon/xkbcommon.h>

#include "wlr-layer-shell-client-protocol.h"

typedef struct Wayland Wayland;

typedef struct SlotBuffer {
  Wayland *wl;
  int indice;
} SlotBuffer;

struct Wayland {
  Aplicacion *app;
  struct wl_display *display;
  struct wl_registry *registry;
  struct wl_compositor *compositor;
  struct wl_shm *shm;
  struct wl_seat *seat;
  struct wl_keyboard *keyboard;
  struct wl_pointer *pointer;
  struct zwlr_layer_shell_v1 *layer_shell;
  struct wl_surface *surface;
  struct zwlr_layer_surface_v1 *layer_surface;

  struct wl_surface *cursorSurface;
  struct wl_buffer *cursorBuffer;
  uint32_t *cursorDatos;
  size_t cursorTam;
  uint32_t pointerEnterSerial;

  struct wl_buffer *buffers[2];
  uint32_t *datos[2];
  size_t tamanos[2];
  int ocupados[2];
  SlotBuffer slots[2];

  int ancho;
  int alto;
  int configurado;
  int necesita_buffers;
  int dirty;

  int pointerX;
  int pointerY;
  int pointerDown;

  struct xkb_context *xkbCtx;
  struct xkb_keymap *xkbMapa;
  struct xkb_state *xkbEstado;
};

static void marcarSucio(void *ctx) { ((Wayland *)ctx)->dirty = 1; }

/* ------------------------------------------------------------------ */
/* Teclado                                                             */
/* ------------------------------------------------------------------ */

static void tecladoKeymap(void *data, struct wl_keyboard *keyboard,
                          uint32_t format, int32_t fd, uint32_t size) {
  (void)keyboard;
  Wayland *w = data;
  if (format != WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1) {
    close(fd);
    return;
  }
  char *buff = NULL;
  void *mapa = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
  if (mapa == MAP_FAILED) {
    close(fd);
    return;
  }
  buff = malloc((size_t)size + 1);
  if (buff != NULL) {
    memcpy(buff, mapa, size);
    buff[size] = '\0';
  }
  munmap(mapa, size);
  close(fd);

  if (buff == NULL) {
    return;
  }
  if (w->xkbCtx == NULL) {
    w->xkbCtx = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
  }
  if (w->xkbCtx != NULL) {
    struct xkb_keymap *nuevo = xkb_keymap_new_from_string(
        w->xkbCtx, buff, XKB_KEYMAP_FORMAT_TEXT_V1,
        XKB_KEYMAP_COMPILE_NO_FLAGS);
    if (nuevo != NULL) {
      struct xkb_state *estado = xkb_state_new(nuevo);
      if (estado != NULL) {
        if (w->xkbEstado != NULL) {
          xkb_state_unref(w->xkbEstado);
        }
        if (w->xkbMapa != NULL) {
          xkb_keymap_unref(w->xkbMapa);
        }
        w->xkbMapa = nuevo;
        w->xkbEstado = estado;
      } else {
        xkb_keymap_unref(nuevo);
      }
    }
  }
  free(buff);
}

static void tecladoEnter(void *data, struct wl_keyboard *keyboard,
                         uint32_t serial, struct wl_surface *surface,
                         struct wl_array *keys) {
  (void)data;
  (void)keyboard;
  (void)serial;
  (void)surface;
  (void)keys;
}

static void tecladoLeave(void *data, struct wl_keyboard *keyboard,
                         uint32_t serial, struct wl_surface *surface) {
  (void)data;
  (void)keyboard;
  (void)serial;
  (void)surface;
}

static void tecladoKey(void *data, struct wl_keyboard *keyboard, uint32_t serial,
                       uint32_t time, uint32_t key, uint32_t state) {
  (void)keyboard;
  (void)serial;
  (void)time;
  Wayland *w = data;
  if (state != WL_KEYBOARD_KEY_STATE_PRESSED || w->xkbEstado == NULL) {
    return;
  }
  xkb_keysym_t sym = xkb_state_key_get_one_sym(w->xkbEstado, key + 8);
  if (sym != XKB_KEY_NoSymbol) {
    aplicacionTecla(w->app, (uint32_t)sym);
  }
}

static void tecladoModifiers(void *data, struct wl_keyboard *keyboard,
                             uint32_t serial, uint32_t modsDepressed,
                             uint32_t modsLatched, uint32_t modsLocked,
                             uint32_t group) {
  (void)keyboard;
  (void)serial;
  Wayland *w = data;
  if (w->xkbEstado != NULL) {
    xkb_state_update_mask(w->xkbEstado, modsDepressed, modsLatched, modsLocked,
                          0, 0, group);
  }
}

static const struct wl_keyboard_listener tecladoListener = {
    .keymap = tecladoKeymap,
    .enter = tecladoEnter,
    .leave = tecladoLeave,
    .key = tecladoKey,
    .modifiers = tecladoModifiers,
};

/* ------------------------------------------------------------------ */
/* Puntero                                                             */
/* ------------------------------------------------------------------ */

static int fixedAInt(wl_fixed_t v) {
  int entero = wl_fixed_to_int(v);
  if (v >= 0 && (v & 0xff) >= 0x80) {
    entero++;
  } else if (v < 0 && (v & 0xff) < 0x80) {
    entero--;
  }
  return entero;
}

static void punteroEnter(void *data, struct wl_pointer *pointer,
                         uint32_t serial, struct wl_surface *surface,
                         wl_fixed_t sx, wl_fixed_t sy) {
  (void)surface;
  Wayland *w = data;
  w->pointerEnterSerial = serial;
  if (w->cursorSurface != NULL && w->cursorBuffer != NULL) {
    wl_pointer_set_cursor(pointer, serial, w->cursorSurface, 16, 16);
  }
  w->pointerX = fixedAInt(sx);
  w->pointerY = fixedAInt(sy);
  aplicacionPunteroMover(w->app, w->pointerX, w->pointerY);
}

static void punteroLeave(void *data, struct wl_pointer *pointer,
                         uint32_t serial, struct wl_surface *surface) {
  (void)pointer;
  (void)serial;
  (void)surface;
  Wayland *w = data;
  if (!w->pointerDown) {
    aplicacionPunteroCancelar(w->app);
  }
}

static void punteroMotion(void *data, struct wl_pointer *pointer,
                          uint32_t time, wl_fixed_t sx, wl_fixed_t sy) {
  (void)pointer;
  (void)time;
  Wayland *w = data;
  w->pointerX = fixedAInt(sx);
  w->pointerY = fixedAInt(sy);
  aplicacionPunteroMover(w->app, w->pointerX, w->pointerY);
}

static void punteroButton(void *data, struct wl_pointer *pointer,
                          uint32_t serial, uint32_t time, uint32_t button,
                          uint32_t state) {
  (void)pointer;
  (void)serial;
  (void)time;
  Wayland *w = data;
  if (button != BTN_LEFT) {
    return;
  }
  if (state == WL_POINTER_BUTTON_STATE_PRESSED) {
    w->pointerDown = 1;
    aplicacionPunteroPulsar(w->app, w->pointerX, w->pointerY);
  } else if (state == WL_POINTER_BUTTON_STATE_RELEASED) {
    w->pointerDown = 0;
    aplicacionPunteroSoltar(w->app, w->pointerX, w->pointerY);
  }
}

static void punteroAxis(void *data, struct wl_pointer *pointer, uint32_t time,
                        uint32_t axis, wl_fixed_t value) {
  (void)data;
  (void)pointer;
  (void)time;
  (void)axis;
  (void)value;
}

static const struct wl_pointer_listener punteroListener = {
    .enter = punteroEnter,
    .leave = punteroLeave,
    .motion = punteroMotion,
    .button = punteroButton,
    .axis = punteroAxis,
};

/* ------------------------------------------------------------------ */
/* Asiento (seat)                                                      */
/* ------------------------------------------------------------------ */

static void asientoCapabilities(void *data, struct wl_seat *seat,
                                uint32_t capabilities) {
  Wayland *w = data;
  if ((capabilities & WL_SEAT_CAPABILITY_KEYBOARD) && w->keyboard == NULL) {
    w->keyboard = wl_seat_get_keyboard(seat);
    wl_keyboard_add_listener(w->keyboard, &tecladoListener, w);
  }
  if ((capabilities & WL_SEAT_CAPABILITY_POINTER) && w->pointer == NULL) {
    w->pointer = wl_seat_get_pointer(seat);
    wl_pointer_add_listener(w->pointer, &punteroListener, w);
  }
}

static void asientoName(void *data, struct wl_seat *seat, const char *name) {
  (void)data;
  (void)seat;
  (void)name;
}

static const struct wl_seat_listener asientoListener = {
    .capabilities = asientoCapabilities,
    .name = asientoName,
};

/* ------------------------------------------------------------------ */
/* Superficie de capa (layer shell)                                    */
/* ------------------------------------------------------------------ */

static void capaConfigure(void *data, struct zwlr_layer_surface_v1 *capa,
                          uint32_t serial, uint32_t width, uint32_t height) {
  Wayland *w = data;
  zwlr_layer_surface_v1_ack_configure(capa, serial);
  if (width == 0 || height == 0) {
    return;
  }
  if ((int)width != w->ancho || (int)height != w->alto) {
    w->ancho = (int)width;
    w->alto = (int)height;
    w->necesita_buffers = 1;
  }
  w->configurado = 1;
  w->dirty = 1;
}

static void capaClosed(void *data, struct zwlr_layer_surface_v1 *capa) {
  (void)capa;
  Wayland *w = data;
  w->app->salir = 1;
}

static const struct zwlr_layer_surface_v1_listener capaListener = {
    .configure = capaConfigure,
    .closed = capaClosed,
};

/* ------------------------------------------------------------------ */
/* Buffers SHM                                                         */
/* ------------------------------------------------------------------ */

static int crearFdShm(void) {
  int fd = memfd_create("x4-shm", MFD_CLOEXEC);
  if (fd >= 0) {
    return fd;
  }
  char ruta[256];
  snprintf(ruta, sizeof(ruta), "/dev/shm/x4-%ld-XXXXXX", (long)getpid());
  fd = mkstemp(ruta);
  if (fd >= 0) {
    unlink(ruta);
  }
  return fd;
}

static void ponerPixelCursor(uint32_t *buf, int tam, int x, int y,
                             uint32_t color) {
  if (x < 0 || y < 0 || x >= tam || y >= tam) {
    return;
  }
  buf[(size_t)y * (size_t)tam + (size_t)x] = color;
}

static int crearCursor(Wayland *w) {
  const int tam = 32;
  const size_t stride = (size_t)tam * 4;
  const size_t bytes = stride * (size_t)tam;
  int fd = crearFdShm();
  if (fd < 0) {
    return 0;
  }
  if (ftruncate(fd, (off_t)bytes) < 0) {
    close(fd);
    return 0;
  }
  void *datos = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  if (datos == MAP_FAILED) {
    close(fd);
    return 0;
  }
  uint32_t *pix = datos;
  memset(pix, 0, bytes);

  /* Cruz blanca con borde negro para que se vea sobre cualquier fondo. */
  for (int y = 4; y <= 27; y++) {
    for (int x = 14; x <= 17; x++) {
      ponerPixelCursor(pix, tam, x, y, 0xFF000000);
    }
  }
  for (int y = 14; y <= 17; y++) {
    for (int x = 4; x <= 27; x++) {
      ponerPixelCursor(pix, tam, x, y, 0xFF000000);
    }
  }
  for (int y = 6; y <= 25; y++) {
    for (int x = 15; x <= 16; x++) {
      ponerPixelCursor(pix, tam, x, y, 0xFFFFFFFF);
    }
  }
  for (int y = 15; y <= 16; y++) {
    for (int x = 6; x <= 25; x++) {
      ponerPixelCursor(pix, tam, x, y, 0xFFFFFFFF);
    }
  }

  struct wl_shm_pool *pool =
      wl_shm_create_pool(w->shm, fd, (int32_t)bytes);
  if (pool == NULL) {
    munmap(datos, bytes);
    close(fd);
    return 0;
  }
  struct wl_buffer *buffer = wl_shm_pool_create_buffer(
      pool, 0, tam, tam, (int32_t)stride, WL_SHM_FORMAT_ARGB8888);
  wl_shm_pool_destroy(pool);
  close(fd);
  if (buffer == NULL) {
    munmap(datos, bytes);
    return 0;
  }
  struct wl_surface *surface = wl_compositor_create_surface(w->compositor);
  if (surface == NULL) {
    wl_buffer_destroy(buffer);
    munmap(datos, bytes);
    return 0;
  }
  wl_surface_attach(surface, buffer, 0, 0);
  wl_surface_damage(surface, 0, 0, tam, tam);
  wl_surface_commit(surface);

  w->cursorSurface = surface;
  w->cursorBuffer = buffer;
  w->cursorDatos = pix;
  w->cursorTam = bytes;
  return 1;
}

static void liberarBuffers(Wayland *w, int forzar) {
  for (int i = 0; i < 2; i++) {
    if (w->buffers[i] != NULL) {
      if (!forzar && w->ocupados[i]) {
        continue;
      }
      wl_buffer_destroy(w->buffers[i]);
      w->buffers[i] = NULL;
    }
    if (w->datos[i] != NULL) {
      munmap(w->datos[i], w->tamanos[i]);
      w->datos[i] = NULL;
      w->tamanos[i] = 0;
    }
    w->ocupados[i] = 0;
  }
}

static void bufferRelease(void *data, struct wl_buffer *buffer) {
  (void)buffer;
  SlotBuffer *slot = data;
  Wayland *w = slot->wl;
  w->ocupados[slot->indice] = 0;
  w->dirty = 1;
}

static const struct wl_buffer_listener bufferListener = {
    .release = bufferRelease,
};

static int crearBuffer(Wayland *w, int indice, int width, int height) {
  size_t stride = (size_t)width * 4;
  size_t tam = stride * (size_t)height;
  int fd = crearFdShm();
  if (fd < 0) {
    return 0;
  }
  if (ftruncate(fd, (off_t)tam) < 0) {
    close(fd);
    return 0;
  }
  void *datos = mmap(NULL, tam, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  if (datos == MAP_FAILED) {
    close(fd);
    return 0;
  }
  struct wl_shm_pool *pool = wl_shm_create_pool(w->shm, fd, (int32_t)tam);
  if (pool == NULL) {
    munmap(datos, tam);
    close(fd);
    return 0;
  }
  struct wl_buffer *buffer = wl_shm_pool_create_buffer(
      pool, 0, width, height, (int32_t)stride, WL_SHM_FORMAT_ARGB8888);
  wl_shm_pool_destroy(pool);
  close(fd);
  if (buffer == NULL) {
    munmap(datos, tam);
    return 0;
  }
  w->buffers[indice] = buffer;
  w->datos[indice] = datos;
  w->tamanos[indice] = tam;
  w->ocupados[indice] = 0;
  w->slots[indice].wl = w;
  w->slots[indice].indice = indice;
  wl_buffer_add_listener(buffer, &bufferListener, &w->slots[indice]);
  return 1;
}

static int prepararBuffers(Wayland *w) {
  if (w->ancho <= 0 || w->alto <= 0) {
    return 0;
  }
  for (int i = 0; i < 2; i++) {
    if (w->ocupados[i]) {
      return 0;
    }
  }
  liberarBuffers(w, 0);
  if (!crearBuffer(w, 0, w->ancho, w->alto)) {
    liberarBuffers(w, 0);
    return 0;
  }
  if (!crearBuffer(w, 1, w->ancho, w->alto)) {
    liberarBuffers(w, 0);
    return 0;
  }
  return 1;
}

static void presentar(Wayland *w) {
  if (!w->configurado || w->ancho <= 0 || w->alto <= 0) {
    return;
  }
  if (w->necesita_buffers) {
    if (!prepararBuffers(w)) {
      return;
    }
    w->necesita_buffers = 0;
    aplicacionRedimensionar(w->app, w->ancho, w->alto);
  }
  int idx = -1;
  for (int i = 0; i < 2; i++) {
    if (!w->ocupados[i] && w->buffers[i] != NULL) {
      idx = i;
      break;
    }
  }
  if (idx < 0) {
    return;
  }
  aplicacionComponer(w->app, w->datos[idx], w->ancho, w->alto);
  wl_surface_attach(w->surface, w->buffers[idx], 0, 0);
  wl_surface_damage(w->surface, 0, 0, w->ancho, w->alto);
  wl_surface_commit(w->surface);
  w->ocupados[idx] = 1;
  w->dirty = 0;
}

/* ------------------------------------------------------------------ */
/* Registro de globales                                                */
/* ------------------------------------------------------------------ */

static void registroGlobal(void *data, struct wl_registry *registry,
                           uint32_t name, const char *interface,
                           uint32_t version) {
  Wayland *w = data;
  if (strcmp(interface, wl_compositor_interface.name) == 0) {
    uint32_t v = version < 4 ? version : 4;
    w->compositor =
        wl_registry_bind(registry, name, &wl_compositor_interface, v);
  } else if (strcmp(interface, wl_shm_interface.name) == 0) {
    w->shm = wl_registry_bind(registry, name, &wl_shm_interface, 1);
  } else if (strcmp(interface, wl_seat_interface.name) == 0) {
    w->seat = wl_registry_bind(registry, name, &wl_seat_interface, 1);
    wl_seat_add_listener(w->seat, &asientoListener, w);
  } else if (strcmp(interface, zwlr_layer_shell_v1_interface.name) == 0) {
    uint32_t v = version < 4 ? version : 4;
    if (v < 1) {
      v = 1;
    }
    w->layer_shell = wl_registry_bind(
        registry, name, &zwlr_layer_shell_v1_interface, v);
  }
}

static void registroGlobalRemove(void *data, struct wl_registry *registry,
                                 uint32_t name) {
  (void)data;
  (void)registry;
  (void)name;
}

static const struct wl_registry_listener registroListener = {
    .global = registroGlobal,
    .global_remove = registroGlobalRemove,
};

static void liberarWayland(Wayland *w) {
  if (w->display != NULL) {
    if (w->layer_surface != NULL) {
      zwlr_layer_surface_v1_destroy(w->layer_surface);
    }
    if (w->surface != NULL) {
      wl_surface_destroy(w->surface);
    }
    if (w->cursorSurface != NULL) {
      wl_surface_destroy(w->cursorSurface);
    }
    if (w->cursorBuffer != NULL) {
      wl_buffer_destroy(w->cursorBuffer);
    }
    if (w->cursorDatos != NULL) {
      munmap(w->cursorDatos, w->cursorTam);
    }
    if (w->keyboard != NULL) {
      wl_keyboard_destroy(w->keyboard);
    }
    if (w->pointer != NULL) {
      wl_pointer_destroy(w->pointer);
    }
    liberarBuffers(w, 1);
    if (w->layer_shell != NULL) {
      struct wl_proxy *proxy = (struct wl_proxy *)w->layer_shell;
      if (wl_proxy_get_version(proxy) >= 3) {
        zwlr_layer_shell_v1_destroy(w->layer_shell);
      } else {
        wl_proxy_destroy(proxy);
      }
    }
    if (w->seat != NULL) {
      wl_proxy_destroy((struct wl_proxy *)w->seat);
    }
    if (w->shm != NULL) {
      wl_proxy_destroy((struct wl_proxy *)w->shm);
    }
    if (w->compositor != NULL) {
      wl_proxy_destroy((struct wl_proxy *)w->compositor);
    }
    if (w->registry != NULL) {
      wl_proxy_destroy((struct wl_proxy *)w->registry);
    }
    wl_display_flush(w->display);
    wl_display_disconnect(w->display);
    w->display = NULL;
  }
  if (w->xkbEstado != NULL) {
    xkb_state_unref(w->xkbEstado);
  }
  if (w->xkbMapa != NULL) {
    xkb_keymap_unref(w->xkbMapa);
  }
  if (w->xkbCtx != NULL) {
    xkb_context_unref(w->xkbCtx);
  }
}

int ejecutarWayland(Aplicacion *app) {
  Wayland w;
  memset(&w, 0, sizeof(w));
  w.app = app;
  w.ancho = 0;
  w.alto = 0;

  w.display = wl_display_connect(NULL);
  if (w.display == NULL) {
    fprintf(stderr, "x4: no se pudo conectar al compositor Wayland\n");
    return 0;
  }

  w.registry = wl_display_get_registry(w.display);
  wl_registry_add_listener(w.registry, &registroListener, &w);
  wl_display_roundtrip(w.display);

  if (w.compositor == NULL || w.shm == NULL || w.layer_shell == NULL) {
    fprintf(stderr,
            "x4: el compositor Wayland no ofrece los protocolos necesarios "
            "(wl_compositor, wl_shm y wlr-layer-shell)\n");
    liberarWayland(&w);
    return 0;
  }

  if (!crearCursor(&w)) {
    fprintf(stderr,
            "x4: aviso: no se pudo crear el cursor personalizado\n");
  }

  w.surface = wl_compositor_create_surface(w.compositor);
  if (w.surface == NULL) {
    liberarWayland(&w);
    return 0;
  }
  w.layer_surface = zwlr_layer_shell_v1_get_layer_surface(
      w.layer_shell, w.surface, NULL, ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY, "x4");
  if (w.layer_surface == NULL) {
    liberarWayland(&w);
    return 0;
  }
  zwlr_layer_surface_v1_add_listener(w.layer_surface, &capaListener, &w);
  zwlr_layer_surface_v1_set_anchor(
      w.layer_surface,
      ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP | ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM |
          ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT |
          ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT);
  zwlr_layer_surface_v1_set_exclusive_zone(w.layer_surface, -1);
  zwlr_layer_surface_v1_set_keyboard_interactivity(
      w.layer_surface, ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_EXCLUSIVE);
  zwlr_layer_surface_v1_set_size(w.layer_surface, 0, 0);
  wl_surface_commit(w.surface);

  wl_display_roundtrip(w.display);
  if (!w.configurado) {
    /* Puede que el configure llegue en el siguiente ciclo de eventos. */
    if (wl_display_dispatch(w.display) < 0 || !w.configurado) {
      fprintf(stderr, "x4: el compositor no configuró la superficie\n");
      liberarWayland(&w);
      return 0;
    }
  }

  app->marcarSucio = marcarSucio;
  app->ctx = &w;
  w.dirty = 1;

  while (!app->salir) {
    if (w.dirty) {
      presentar(&w);
      if (wl_display_flush(w.display) < 0) {
        fprintf(stderr, "x4: error al enviar datos al compositor Wayland\n");
        break;
      }
    }
    if (app->salir) {
      break;
    }
    if (wl_display_dispatch(w.display) < 0) {
      fprintf(stderr, "x4: conexión con el compositor Wayland perdida\n");
      break;
    }
  }

  liberarWayland(&w);
  return 1;
}
