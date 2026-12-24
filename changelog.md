# Changelog

## Versiones

### Versión 1.1.0 - Diciembre 2026
- Backend nativo Wayland con `wlr-layer-shell` (overlay a pantalla completa en
  la capa overlay, foco de teclado exclusivo y buffers `wl_shm` ARGB).
- El backend X11 queda como respaldo (con captura de teclado y puntero).
- `x4.conf` se busca junto al ejecutable y, si no, en las rutas de configuración
  del usuario; si no existe se usan valores por defecto. Parser reescrito con
  comentarios, validación y mensajes de error con línea.
- Historial vectorial en lugar de capturas de pantalla: deshacer incluye
  números, el dibujo se conserva al redibujar (`Expose`) y no usa XOR.
- Teclas por keysym (independientes del layout): Ctrl/c rectángulo, Shift/a
  flecha, 1..5 o r/b/y/g/w colores, n número, u/Retroceso deshacer, Esc/q salir.
  Las teclas desconocidas se ignoran.
- Números de paso dibujados con trazo vectorial propio (sin depender de
  fuentes X11); nueva clave `tamTexto` (36 px por defecto). Eliminada la clave
  `fuente`, que ya no se usaba. Paréntesis de 3 segmentos y el `1` centrado.
- Eliminado el comportamiento indefinido en los índices de deshacer y los
  avisos de compilación con `-Wall -Wextra -Wpedantic`.

### Versión 1.1.4 - Noviembre 2025
- Adaptado a Wayland
- Se modifican las teclas que se usan (Ctrl y Shift se usan para rectángulos y flechas respectivamente)
- Los colores se eligen ahora con Ctrol+1, Ctrol+2, etc..

### Versión 1.0.3 - Junio 2021
- Añadido un fichero de configuración x4.conf
- Opción de leer del fichero de configuración los aspectos básicos:
  - Ancho del borde de las herramientas
  - Tamaño de la flecha
  - Fuente
    - La fuente por defecto es -*-*-*-*-*-*-60-*-*-*-*-*-iso8859-*
    - Se puede saber las fuentes disponibles en el sistema con la orden xlsfont o xfontsel -scaled
    - No se pueden usar fuentes TTF
  - Número de niveles de deshacer
  

### Versión 1.0.2 - Junio 2021
- Añadida la función de dibujar números que indican "pasos" de un procedimiento

### Versión 1.0.1b - Junio 2021
- Se mejora la función de deshacer, evitando las rotaciones de Pixmap

### Versión 1.0.1 - Junio 2021
- Añadida la función de deshacer (tecla u)

### Versión 1.0.0 - Mayo 2021

- Funcionalidad básica:
  - Dibujar rectángulos
  - Dibujar flechas
  - Cambiar color
- Gif animado como demo en Github
- Proyecto subido a Github
- Fichero README.md

