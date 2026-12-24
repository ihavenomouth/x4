# TODO y estado de x4

Estado tras la versión 1.1.0. La mayor parte de los errores detectados en el
análisis inicial ya están corregidos; al final quedan las tareas pendientes y
limitaciones conocidas.

## Hecho

### Wayland y foco/teclado
- [x] Backend nativo Wayland (`backend_wayland.c`) con `wl_shm` ARGB8888 y
      `zwlr_layer_shell_v1` (capa overlay, anclada a los cuatro bordes,
      `exclusive_zone = -1` y `keyboard_interactivity = exclusive`). En KDE
      Wayland las teclas llegan a x4 y no a la ventana de fondo.
- [x] Entrada de teclado con `libxkbcommon` (keymap que envía el compositor y
      keysyms, independiente del layout).
- [x] Puntero Wayland (`wl_pointer`) con botón izquierdo, movimiento y
      coordenadas de superficie.
- [x] Cursor personalizado en Wayland (cruz blanca con borde negro) mediante
      `wl_pointer.set_cursor`; sin él el compositor ocultaba el cursor.
- [x] Backend X11 de respaldo corregido: ventana gestionada (sin
      `override_redirect`), espera a `MapNotify`, `XGrabKeyboard`,
      `XGrabPointer`, cursor en cruz y redibujado en `Expose`.
- [x] Selección de backend: Wayland si `WAYLAND_DISPLAY` está definido, si no
      X11; opciones `--wayland` y `--x11`. Si Wayland falla y hay `DISPLAY`,
      se intenta X11.
- [x] Comprobación de errores de conexión y de protocolos; sin segfault si no
      hay sesión gráfica.

### Teclado y configuración
- [x] Atajos unificados y documentados: `Ctrl`/`c` rectángulo, `Shift`/`a`
      flecha, `1..5` o `r/b/y/g/w` colores, `n` número, `u`/Retroceso
      deshacer, `Esc`/`q` salir. Las teclas desconocidas se ignoran en vez de
      cerrar el programa.
- [x] `x4.conf` se busca junto al ejecutable (`/proc/self/exe`), después en
      `$XDG_CONFIG_HOME/x4/x4.conf`, `~/.config/x4/x4.conf` y `./x4.conf`.
      Si no se encuentra ninguno se usan valores por defecto sin fallar.
      También se puede indicar `--config RUTA`.
- [x] Parser de configuración reescrito: línea a línea, comentarios `#`,
      `clave valor` o `clave = valor`, validación de rangos y avisos con
      número de línea. Corregido el mensaje `config.conf` → `x4.conf`.
      Nuevos valores por defecto y clave `tamTexto` (36 por defecto).
- [x] Validación de los valores (evita VLA inválidos y tamaños imposibles).

### Dibujo, deshacer y recursos
- [x] Historial vectorial y composición sobre un buffer ARGB propio
      (`lienzo.c`): sin capturas de pantalla completas en el stack, sin
      variables no inicializadas y sin XOR (el predibujado ya no altera el
      canal alfa).
- [x] Deshacer incluye rectángulos, flechas y números; sin comportamiento
      indefinido en los índices y respetando el límite configurado de pasos
      de deshacer consecutivos.
- [x] Redibujado correcto tras `Expose`/redimensionado y al recomponer cada
      fotograma; validación de límites del puntero y cancelación de arrastres.
- [x] Números de paso con tipografía vectorial propia de 7 segmentos
      (`tamTexto`, 36 px por defecto), `1` centrado y paréntesis de 3
      segmentos; sin `XLoadQueryFont`, sin fugas de fuente y con la clave
      `fuente` eliminada. Secuencia 1..9 sin dibujar `0` y contador restaurado
      al deshacer un número.
- [x] Limpieza de recursos y comprobación de errores de X11, Wayland y
      configuración. Eliminados avisos con `-Wall -Wextra -Wpedantic`.

### Compilación y documentación
- [x] `compile.sh` ejecutable, con `set -euo pipefail`, flags de aviso y
      cabeceras de Wayland/xkbcommon incluidas en `third_party/` para no
      depender de paquetes `-dev` de Wayland.
- [x] `README.md`, `changelog.md` y `x4.conf` actualizados con el
      comportamiento real.

## Pendiente / limitaciones conocidas

### Wayland
- [ ] Escalado HiDPI/fraccional: actualmente `buffer_scale = 1`; en monitores
      con escala fraccional el trazo puede verse algo escalado. Habría que
      usar `wl_surface.set_buffer_scale` o `wp_fractional_scale` y escalar
      coordenadas.
- [ ] Multi-monitor: se crea una sola superficie y el compositor elige la
      salida (o el modo `--output`/superficie por salida). En varios monitores
      convendría cubrir todas las salidas o permitir elegir una.
- [ ] Inhibir atajos globales del compositor
      (`zwp_keyboard_shortcuts_inhibit_manager_v1`) si se quiere que ni KDE
      intercepte combinaciones como Meta+... mientras x4 está activo.
- [ ] Soporte táctil/lápiz (`wl_touch`, `zwp_tablet`), opcional.
- [ ] Si el compositor no tiene `wlr-layer-shell` (fuera de KDE/wlroots) se
      recurre a X11; se podría añadir un respaldo `xdg-shell` fullscreen.

### Configuración y funcionalidad
- [ ] Leer colores y atajos desde `x4.conf`.
- [ ] Exportar el dibujo a PNG / copiar al portapapeles.
- [ ] Borrador, limpiar todo sin salir, pausar overlay y ayuda en pantalla.
- [ ] Texto libre además de los números de paso.
- [ ] Indicador de herramienta/color actual.

### Calidad y mantenimiento
- [ ] Añadir `.gitignore` y dejar de versionar el binario `x4` (actualmente
      sigue en el repositorio).
- [ ] Pruebas automáticas/CI (las comprobaciones actuales de lienzo,
      aplicación y configuración se han hecho de forma manual).
- [ ] Probar en otros compositores/gestores de ventanas y layouts de teclado.
- [ ] Usar linter/formateador (`clang-format`, `cppcheck`, etc.).
