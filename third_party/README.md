# Dependencias incluidas en third_party

Para compilar x4 sin necesidad de instalar los paquetes `-dev` de Wayland y
xkbcommon se incluyen aquí las cabeceras y el código de protocolo necesarios.
El enlazado usa las bibliotecas de ejecución del sistema
(`libwayland-client.so.0` y `libxkbcommon.so.0`).

- `wayland/wayland-client*.h`, `wayland-util.h`, `wayland-version.h`:
  cabeceras del cliente Wayland 1.26 (MIT).
- `wayland/wlr-layer-shell-unstable-v1.xml` y los ficheros generados con
  `wayland-scanner` (`wlr-layer-shell-client-protocol.h`,
  `wlr-layer-shell-protocol.c`): protocolo wlr-layer-shell (MIT).
- `wayland/xdg_popup_stub.c`: símbolo mínimo para enlazar el código generado
  de wlr-layer-shell sin incluir todo xdg-shell; x4 no usa `get_popup`.
- `xkbcommon/xkbcommon/*.h`: cabeceras de libxkbcommon 1.13 (MIT/HPND).
  Solo se usan para leer el mapa de teclado que envía el compositor Wayland.
