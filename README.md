# x4

A draw-on-screen tool for teachers using Linux (KDE Wayland and X11).

![Demo](./img/demo.gif)

# How to compile

## Dependencies

Runtime libraries (installed by default on any KDE Wayland desktop):

    libwayland-client0 libxkbcommon0

To compile you also need a C compiler and Xlib headers (for the X11 fallback):

    sudo apt install build-essential libx11-dev

The Wayland/xkbcommon headers needed to compile are bundled in `third_party/`,
so the `-dev` packages for Wayland are not required.

## Compile

    ./compile.sh

Or directly:

    gcc -Wall -Wextra -Wpedantic -std=gnu11 \
      -Ithird_party/wayland -Ithird_party/xkbcommon \
      x4.c configuracion.c lienzo.c aplicacion.c \
      backend_wayland.c backend_x11.c \
      third_party/wayland/wlr-layer-shell-protocol.c \
      third_party/wayland/xdg_popup_stub.c \
      -o x4 -l:libwayland-client.so.0 -l:libxkbcommon.so.0 -lX11 -lm

# Configuration

`x4.conf` is searched next to the executable (for example
`~/.config/bin/x4.conf` if the binary is `~/.config/bin/x4`), then in
`$XDG_CONFIG_HOME/x4/x4.conf`, `~/.config/x4/x4.conf` and `./x4.conf`.
If no file is found, built-in defaults are used.

You can also pass an explicit path with `--config RUTA`. The accepted keys are:

    nivelesDeshacer 10   # maximum consecutive undo steps
    tamFlecha 20         # arrow head size in pixels
    anchoBorde 5         # line thickness
    tamTexto 36          # step number height in pixels

Lines starting with `#` are comments; `clave valor` and `clave = valor` are
both accepted. Invalid values are reported and the default is kept.

# How to use it

Create a global keyboard shortcut in KDE (or your desktop environment) to run
`x4` (for example Meta+4). On KDE Wayland `x4` creates an overlay using the
`wlr-layer-shell` protocol with exclusive keyboard focus, so keystrokes go to
`x4` and not to the window underneath. It falls back to an X11 window if the
Wayland compositor does not support `wlr-layer-shell` (or with `--x11`).

Keys:

- `Ctrl` or `c`: rectangle tool
- `Shift` or `a`: arrow tool
- `1` or `r`: red
- `2` or `b`: blue
- `3` or `y`: yellow
- `4` or `g`: green
- `5` or `w`: white
- `n`: draw the step number (auto-increments from 1 to 9)
- `u` or `Backspace`: undo
- `Esc` or `q`: quit

Drag with the left mouse button to draw. The arrow head is at the starting
point of the drag and the tail at the ending point. Any other key is ignored.
The drawing is kept in a vector history, so it survives redraws, window
resizes and undo operations. Step numbers are drawn with a built-in stroke font
(7-segment digits, centered `1` and 3-segment parentheses), so no X11 fonts are
needed. The old shortcut keys (`c`, `a`, `r`, `b`, `y`, `g`, `w`, `u`, `n`) are
still supported in addition to the new ones.

# Changelog

See [changelog.md](./changelog.md).

# TODO

See [TODO.md](./TODO.md) for pending tasks and the original analysis.

# ¿Cómo compilar?

## Dependencias

Bibliotecas de ejecución (ya instaladas normalmente en cualquier escritorio
KDE Wayland):

    libwayland-client0 libxkbcommon0

Para compilar también hacen falta un compilador de C y las cabeceras de Xlib
(para el respaldo X11):

    sudo apt install build-essential libx11-dev

Las cabeceras de Wayland/xkbcommon necesarias para compilar están incluidas en
`third_party/`, así que no hace falta instalar sus paquetes `-dev`.

## Compilar

    ./compile.sh

# Configuración

`x4.conf` se busca junto al ejecutable (por ejemplo `~/.config/bin/x4.conf` si
el binario es `~/.config/bin/x4`), después en `$XDG_CONFIG_HOME/x4/x4.conf`,
`~/.config/x4/x4.conf` y `./x4.conf`. Si no se encuentra ninguno se usan los
valores por defecto. También se puede indicar una ruta con `--config RUTA`.

# Manual de uso

Crea un atajo de teclado global en KDE (o tu entorno de escritorio) para
ejecutar `x4`, por ejemplo Meta+4. En KDE Wayland `x4` usa una superficie
`wlr-layer-shell` en la capa overlay con foco de teclado exclusivo, de modo que
las teclas van a `x4` y no a la ventana de fondo. Si el compositor no soporta
`wlr-layer-shell` (o si se usa `--x11`) utiliza una ventana X11.

Teclas:

- `Ctrl` o `c`: herramienta rectángulo
- `Shift` o `a`: herramienta flecha
- `1` o `r`: rojo
- `2` o `b`: azul
- `3` o `y`: amarillo
- `4` o `g`: verde
- `5` o `w`: blanco
- `n`: dibuja el número de paso (se autoincrementa del 1 al 9)
- `u` o `Retroceso`: deshacer
- `Esc` o `q`: salir

Arrastra con el botón izquierdo del ratón para dibujar. La punta de la flecha
queda en el punto inicial del arrastre y la cola en el punto final. El resto de
teclas se ignoran. El dibujo se guarda en un historial vectorial, por lo que se
conserva al redibujar, al cambiar el tamaño de la ventana y al deshacer.
Los números de paso se dibujan con una tipografía vectorial propia de trazo
(dígitos de 7 segmentos, `1` centrado y paréntesis de 3 segmentos), sin
depender de fuentes X11.
