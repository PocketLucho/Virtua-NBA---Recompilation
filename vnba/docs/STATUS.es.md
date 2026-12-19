# Estado — Virtua NBA Recomp

Última actualización: 2026-12-18

## Funciona

- **Pipeline de recompilación completo**: dynarec de Flycast (decodificador SH-4 → SHIL) +
  emisor C++ (`aot_emit.cpp`) → ~30.000 bloques C++ → compilados en el binario.
- **Ejecutor AOT sin JIT** (`aot_executor.cpp`): ejecuta los bloques precompilados; el
  intérprete sólo actúa como red de seguridad para código no cubierto, con el mismo coste en
  ciclos que tendría el bloque del dynarec (timing idéntico).
- **Juego completo jugable en la build AOT**: arranque de BIOS NAOMI, logos, attract mode,
  selección, partido completo con marcador y reloj (verificado con entrada simulada durante
  12.000 frames ≈ 3 min 20 s de juego).
- **Overlays / código que se reescribe**: soportado. Virtua NBA sobreescribe código dentro de
  la región del programa; hay ≥235 direcciones con varias versiones. Versión por hash FNV-1a
  y páginas de 4 KB protegidas contra escritura para re-verificar.
- **Verificación**:
  - *Lockstep por bloque* (`VNBA_AOT_VERIFY=1`): AOT vs intérprete, reproduciendo los accesos
    a memoria. Sin discrepancias reales (sólo 2 conocidas y benignas: bit Q en la fusión de
    `div1` del dynarec, y una interrupción que el intérprete toma dentro de `ldc sr`).
  - *Traza por timeslice* (`VNBA_SLICE_TRACE` / `VNBA_SLICE_DIGEST`): registros, PC, ciclos y
    hash de la RAM en tiempo de guest; idéntica a Flycast en 360.000 timeslices.
- **Build de Windows** por compilación cruzada (llvm-mingw, clang 21) del frontend standalone
  de Flycast con el AOT dentro.

## Novedades (2026-12-19) — DirectX 11 (Windows)

- Tercer motor gráfico, **DirectX 11** (Ajustes > Gráficos: OpenGL → Vulkan → DirectX 11), pensado para tarjetas
  Intel en Windows, donde su controlador suele rendir más que el de OpenGL. Es el mismo renderizador
  (`base/core/vnba/render/vnba_d3d11.cpp`): A-buffer por píxel con vistas de acceso desordenado, modo rápido de
  transparencias, volúmenes modificadores con stencil, niebla, paletas, render a textura, profundidad nativa.
  Las tiras de triángulos se convierten en listas con el último vértice primero (Direct3D toma el sombreado
  plano del primero). Los shaders HLSL se compilan al arrancar con d3dcompiler_47.dll; si algo falla, se usa
  OpenGL y el motivo queda en `data/graphics.log`. Si un arranque con Vulkan o DirectX 11 se cae antes de mostrar
  el juego (marca `data/graphics_starting`), el siguiente usa OpenGL solo.
- Probado aquí solo en compilación (mingw) y con el compilador HLSL de glslang: Wine no funciona en este
  entorno. La prueba real es en Windows.

## Novedades (2026-12-18, noche) — rendimiento en tarjetas lentas (Intel)

- **"Transparencias precisas" ya funciona**: antes la opción se ignoraba y siempre se ordenaba por píxel.
  Desactivada, las transparencias se ordenan por polígono (de lejos a cerca, por la z media) y se dibujan
  con mezcla fija en una sola pasada, sin las listas por píxel ni la resolución final. OpenGL y Vulkan
  (en Vulkan una tubería por combinación de mezcla, creada al usarse). Diferencia visual pequeña
  (attract: 2 % de píxeles, en reflejos); en llvmpipe el fotograma tarda la mitad.
- **Ajuste automático de calidad**: tras 600 fotogramas de juego se miden 480; por debajo de 45 FPS se
  desactivan las transparencias precisas y la resolución baja a 1,5x, y si sigue lento a 1x (aviso en
  pantalla, `auto_quality` en la configuración guarda el paso). No actúa en red ni en el menú.
- **Interpolación de profundidad nativa** (la opción de Flycast que arreglaba los suelos de HOTD2 en
  Intel), activada por defecto (`native_depth`): el vértice sale con w = 1/z y la GPU interpola en
  perspectiva. La niebla toma 1/w de `gl_FragCoord.w` (con una z sin perspectiva, los suelos de HOTD2
  pegados a la cámara, con vértices en z = 100000 y coordenadas de miles de millones, salían enteros
  con niebla al recortarlos la GPU). Los volúmenes modificadores usan la misma cuenta, para que su
  profundidad coincida bit a bit con la escena. Imagen idéntica en VNBA y en HOTD2.

## Novedades (2026-12-18, tarde) — base común para las recompilaciones de NAOMI

- **`base/`** reúne todo lo que comparten las recompilaciones: runtime (`base/core/vnba`, `base/core/hw/sh4/aot`),
  generador de código, programa (`base/program`: menús, juego en red, actualizador), las cabeceras y dependencias
  de Flycast que aún se usan, plantillas del constructor (`base/builder`, con `@GAME_*@`), empaquetado
  (`base/tools/package_windows.sh|package_linux.sh <carpeta del juego>`), herramientas de prueba y los fuzzers
  (con los intérpretes de Flycast como referencia en `base/tools/flycast_ref`). Ver `base/README.md`.
- **Perfil del juego** (`base/core/vnba/game/vnba_game.h`): nombres, juegos de ROM, BIOS, punto de entrada y zona
  del programa, ventanas de la BIOS, entradas, trucos y parches de panorámico. El de Virtua NBA es
  `vnba/game/game.cpp`; los nombres compartidos con el constructor y los paquetes están en `vnba/game.env`.
- Se quita el resto del árbol de Flycast (ya no se compilaba). `base/` pasará a su propio repositorio y volverá
  como submódulo; después House of the Dead 2 usará la misma base.
- Actualizador: ya no depende del nombre de la carpeta del paquete, y salir durante una búsqueda o descarga ya no
  cierra el programa con error.
- Validado: hashes de RAM idénticos en 12.100 fotogramas y en el arranque con BIOS; fuzzers de SH-4 y ARM7;
  paquetes de Windows y Linux; constructor de Linux de punta a punta; actualización completa en Linux.

## Novedades (2026-12-18) — actualizador y paquete de Linux con el programa propio

- **Ajustes > Sistema > Actualizaciones** (`vnba/native/updater.cpp`): consulta
  `api.github.com/repos/PocketLucho/Virtua-NBA---Recompilation/releases/latest` (WinHTTP en Windows,
  curl/wget en Linux), descarga el paquete de su sistema en `update/` e instala con un script aparte
  (PowerShell + robocopy en Windows, sh + tar en Linux) que espera a que el programa se cierre, copia
  encima sin tocar `vnba.ini` y lo vuelve a abrir. "Buscar al iniciar" (`update_check`) avisa en el menú.
- Versión del programa: la etiqueta `v*` entra al compilar (`VNBA_VERSION` → `VNBA_RELEASE_TAG`) y se ve
  en el menú. Hay versión nueva si la etiqueta cambia y la release es del mismo día de compilación o
  posterior (así una compilación local no se "actualiza" a una release antigua).
- Versión del generador (`core/vnba/gen/vnba_gen_version.h`, ahora 2): queda grabada en el módulo del
  juego (`vnba_game_gen_version`); si el módulo es de un generador anterior el menú propone
  **Reconstruir el código del juego**, que abre CONSTRUIR_JUEGO.bat / build_game.sh y cierra el programa.
- **Paquete de Linux**: todavía compilaba el motor de Flycast; ahora lleva el programa propio
  (runtime estático, libstdc++/libgcc estáticas; sólo necesita libc/libm). `build_game.sh` genera con
  `VNBA_GENERATE` como en Windows. Probado de punta a punta: paquete → build_game.sh (5,5 min) → partido.
- Probado en Linux contra la API real: comprobar, descargar e instalar en una copia de prueba.

## Novedades (2026-12-13) — juego en red para dos jugadores

- **`vnba/native/netplay.cpp`**: lockstep con retardo de entrada sobre UDP (un puerto, 19713 por defecto).
  Saludo con comprobación de juego (nº de bloques + tamaño de la ROM), región y panorámico; el anfitrión hace un
  inicio limpio (reset + 1 fotograma), lo serializa, lo comprime (76 MB → ~1 MB) y lo envía en trozos de 1100 bytes
  (el invitado pide el primero que le falta); los dos cargan ese estado. Cada fotograma se ejecuta con las entradas
  de los dos (anfitrión = jugador 1, invitado = jugador 2); cada paquete repite las últimas entradas; cada 120
  fotogramas se compara un hash de la RAM principal (si difiere, la sesión termina avisando). Ping en la etiqueta.
- El renderizado en otro hilo se desactiva durante la sesión (`retro_vnba_set_threaded`) para que la emulación sea
  determinista; al terminar vuelve. Sin pausa, estados, trucos, reinicio ni cambio de panorámico/región en sesión.
- Menú: opción "Juego en red" en el lanzador y pestaña EN RED (estado, crear, dirección, unirse, retardo, puerto,
  salir); filas de texto (`K_TEXT`) que se escriben con el teclado; `vnba_menu_toast` para el aviso al terminar.
- Pruebas: dos programas en 127.0.0.1 (`work/nettest.sh`, `VNBA_NET_TEST_INPUT=1` mete monedas, Start y juego
  aleatorio en cada lado); simulación de red `VNBA_NET_LAG=<ms>`, `VNBA_NET_LOSS=<%>`. Sin retardo: 29 comparaciones
  de hash iguales en 3.480 fotogramas, partida a dos jugadores (1P y 2P en pista); con 40-60 ms y 5 % de pérdida,
  iguales. Fallo encontrado y corregido: el invitado avanzaba fotogramas entre cargar el estado y el START.
- Pendiente posible: rollback (GGPO) encima de esto, UPnP para abrir el puerto solo.

## Novedades (2026-12-12, noche) — velocidad del código generado (−53 % de CPU)

Medido en el hilo de emulación (muestras de perf, 800 fotogramas, sin contar el renderizado):
módulo propio anterior 18.345 → 8.667 (SHIL de referencia: 11.625). Sesión de 12.100 fotogramas,
arranque por BIOS y modo panorámico: RAM idéntica.

- **Instrucciones en línea** (`inlineOp` en `core/vnba/gen/vnba_gen.cpp`): unas 70 instrucciones frecuentes
  (enteras, cargas/guardados con `aot_read*/aot_write*`, `fmov` en SZ=0/1, `fadd/fsub/fmul/fcmp` con PR=0, bt/bf)
  se escriben en C++ con la semántica exacta del intérprete; el 86 % de las llamadas al intérprete desaparecen.
  Ojo: `fschg` cambia SZ dentro de un bloque (no lo termina): el generador sigue el SZ instrucción a instrucción.
- **Época de escrituras + caché de saltos** (`aot_executor.cpp`): `writeEpoch` sube con cada escritura en una
  página de código protegida (y al reiniciar el estado); un bloque confirmado en la época actual se ejecuta sin
  revisar páginas, y una caché directa de 8.192 entradas (pc, fpu, época) evita la cadena de búsquedas.
- **Enlace de bloques**: al final de cada bloque (salvo los que comprueban interrupciones o llevan `rte`), si el
  PC es uno de sus sucesores estáticos, quedan ciclos en el intervalo y el modo FPU coincide, se llama
  directamente a la versión del sucesor cuya celda `vnba_link[i]` tiene la época actual (la escribe el ejecutor
  al confirmar el bloque; nunca en el arranque, con diagnósticos ni para los bloques con gancho del panorámico).
  El módulo exporta `vnba_game_links` (opcional: módulos anteriores siguen funcionando sin enlace).
  `VNBA_NO_LINK=1` lo desactiva; `VNBA_BLOCK_TRACE=<f> VNBA_BLOCK_TRACE_FROM=<intervalo>` traza bloque a bloque.

## Novedades (2026-12-12, noche) — reasignación de controles

- Página **Ajustes > Controles** en el programa propio: botones 1-4, Start, Moneda y las cuatro direcciones, cada
  uno con una tecla y un botón del mando (también LT/RT). Se elige la fila, se pulsa la tecla o el botón nuevo
  (Esc o Guide cancela); si estaba en otra acción, se intercambian. Se guarda al momento en `vnba.ini`
  (`key_<id>` = scancode SDL, `pad_<id>` = botón SDL o 100 + eje). El stick izquierdo siempre mueve; la navegación
  de los menús no cambia. "Restablecer los controles" vuelve a los de siempre. Test y Service siguen en F2/F3.
- El menú se desplaza cuando una página tiene más filas de las que caben (flechas ▲/▼).
- Pruebas: `VNBA_MENU_KEYS` admite letras (pulsa esa tecla) para probar la asignación.

## Novedades (2026-12-12, tarde) — suavizar imágenes 2D y contador de FPS

- **Suavizar imágenes 2D** (Ajustes > Vídeo, `smooth_2d`, se aplica al momento): fuerza el filtrado bilineal en las
  texturas que el juego pide sin filtrar (`config::TextureFiltering = 2`, opción `reicast_texture_filtering`), también
  en las paletizadas. En la demo son unas decenas de polígonos translúcidos 2D por fotograma (logos, rótulos) frente a
  miles filtrados. OpenGL y Vulkan.
- **Mostrar FPS** (`show_fps`): fotogramas del juego por segundo (medidos cada medio segundo) en una etiqueta en la
  esquina superior izquierda, dibujada con la fuente de los menús (`vnba_menu_osd`). OpenGL y Vulkan.

## Novedades (2026-12-12) — opción gráfica Vulkan

- **Renderizador propio en Vulkan 1.3** (`core/vnba/render/vnba_vk.cpp`): el mismo que el de OpenGL paso a paso
  (z = 1/w con depth clamp, modos de profundidad y culling del hardware, volúmenes modificadores con stencil,
  translúcidos ordenados por píxel en un A-buffer, paletas, niebla, render a textura). Renderizado dinámico y
  estado dinámico; sombreadores en `core/vnba/render/vk`, SPIR-V generado por `vnba/tools/vk_shaders.py`
  (`vnba_vk_spirv.h`, en el repositorio). Memoria con VulkanMemoryAllocator.
- **Presentación Vulkan en el programa** (`vnba/native/vk_present.cpp`): instancia, dispositivo, swapchain, copia o
  FXAA, menús encima, vsync, capturas. Sin bibliotecas nuevas: el cargador de Vulkan del sistema vía SDL.
- Opción **Ajustes > Gráficos: OpenGL / Vulkan** (`gfx` en vnba.ini), se aplica al reiniciar; si Vulkan no está,
  vuelve a OpenGL.
- Validación (lavapipe vs llvmpipe, `VNBA_SYNC_RENDER=1`, `VNBA_SHOT=f1,f2,...:prefijo`): 8 escenas de 300 a
  10.000 frames con 45–60 dB y como mucho un 0,2 % de píxeles distintos; tras corregir el borde, el frame 2.000 es
  idéntico píxel a píxel. Menús iguales. Capas de validación de Khronos: sin errores.
- Corregido de paso en OpenGL: la presentación muestreaba fuera de la imagen en la fila superior y la columna
  derecha (línea de un píxel); ahora se limita a la imagen.

## Novedades (2026-12-11, noche) — fase 2, hito 6: generador de código propio

- **Generador propio** (`core/vnba/gen/vnba_gen.cpp`): explora el programa igual que antes
  (semillas, punteros a código, sucesores, variantes SZ=1) con el decodificador propio
  (`vnba_block`, que ahora da también destino y siguiente dirección de cada bloque) y escribe cada
  bloque como C++ que llama a la tabla de opcodes: resta de ciclos al principio, cada instrucción
  con `ctx->pc = A+2`, saltos con hueco de retardo resueltos en línea, `aot_update_intc()` al final
  de los bloques que comprueban interrupciones. Ya no se usa el dynarec/SHIL de Flycast.
- Dos detalles para que el resultado sea idéntico: la división fusionada (DIV0 + 32×ROTCL/DIV1)
  va por funciones propias (`vnba_gen_prelude.h`) que replican div32u/div32s/div32p2, y `rte`
  conserva el contador de ciclos (el intérprete suma los ciclos de su hueco).
- 76.064 bloques (los 76.057 de antes + 7 en `0x0C0BD3A0..C0`, alcanzables por el nuevo cálculo de
  sucesores). Sesión de 12.100 frames con el módulo nuevo: hash de RAM idéntico.
- El constructor usa ahora el propio programa (`VNBA_GENERATE`): la primera vez arranca la BIOS
  (unos 50 s), luego segundos. El SDK del constructor ya no lleva cabeceras del dynarec; cada
  fichero generado compila en ~2 s.
- **El paquete ya no incluye el ejecutable de Flycast**: `VirtuaNBA-Recompiled.exe` es el programa
  propio (antes `VirtuaNBA-Native.exe`). Sin juego online ni reasignación de botones por ahora.

## Novedades (2026-12-11, noche) — fase 2, hito 6: plataforma propia y programa sin DLL

- **Capa de plataforma propia** (`core/vnba/platform/vnba_platform.cpp`): protección de páginas de la
  RAM (mprotect / VirtualProtect) y manejador de fallos (señal SIGSEGV / manejador vectorizado de
  Windows) para el código que el juego sobrescribe; nombres de hilo. Sustituye core/linux, core/windows
  y mem_watch de Flycast.
- **El runtime ya no lleva JIT ni el decodificador de Flycast**: el juego corre desde su módulo
  recompilado y el resto (BIOS, código no cubierto) con el intérprete propio. Generar el código del
  juego es cosa del constructor. De Flycast en el runtime solo queda `sh4_opcode_list.cpp` (tabla de
  instrucciones, que el generador propio sustituirá). `vnba_core.so` pasa de 13 MB a 1,4 MB.
- **VirtuaNBA-Native lleva el runtime dentro** (`VNBA_STATIC_RUNTIME`, por defecto): ya no hay
  `vnba_core.dll` en el paquete. El runtime se compila también como `vnba_core` para el host de pruebas.
- **Validación**: sesión 12.100 y BIOS 3.000 idénticas, guardar/cargar exacto; el programa propio
  arranca y juega (probado en Linux con Xvfb).

## Novedades (2026-12-11) — fase 2, hito 6: runtime propio (sin la capa de Flycast)

- **`vnba_core` se compila ahora con su propio CMake** (`vnba/runtime/CMakeLists.txt`), con la lista
  exacta de lo que lleva: el código del proyecto (`core/vnba`) y lo poco de Flycast que queda, cada
  cosa con el paso del plan que la sustituye. De ~127.000 líneas compiladas en el núcleo anterior a
  ~16.700 propias + ~7.100 de Flycast + dependencias (zlib, nowide, xxHash, el cargador de OpenGL de
  libretro). El DLL de Windows pasa de 16,6 MB a 2,6 MB.
- **Nuevo en `core/vnba/front/`**:
  - `vnba_libretro.cpp`: punto de entrada libretro (opciones con los mismos nombres de antes, mandos
    NAOMI, sonido, contexto OpenGL 4.3, estados, RAM para los trucos, registro).
  - `vnba_emulator.cpp`: ciclo de vida (mismo orden de inicio, así los eventos simultáneos se
    resuelven igual) y estados con **el mismo formato**: las secciones de piezas de Dreamcast que ya
    no existen (GD-ROM, módem, imagen de disco, BIOS HLE, logros) se escriben con los bytes que
    siempre tenían en una NAOMI y se saltan al cargar. Los estados, la instantánea de arranque y las
    partidas guardadas de versiones anteriores siguen valiendo.
  - `vnba_loader.cpp`: lector de zip propio (zlib), los cuatro juegos de ROM de Virtua NBA (virnba,
    virnbao, virnbap, virnbapa; los hijos toman de virnba.zip lo que no traen), la BIOS NAOMI de
    naomi.zip según la región y los valores iniciales de la EEPROM.
  - `vnba_options.cpp`, `vnba_util.cpp`: ajustes y utilidades que antes daba Flycast.
  - El bus Maple propio ya no necesita la lista de dispositivos de Flycast; el área 0 propia ya no
    pasa por `sb_mem.cpp`.
- **Fuera del runtime**: la capa libretro de Flycast, emulator.cpp, los demás cartuchos y placas
  (Atomiswave, System SP, GD-ROM, M1/M4, multiplaca, tarjetas, impresora…), la tabla de juegos, red,
  GGPO, GD-ROM, módem, BBA, imágenes de disco, BIOS HLE, archivos comprimidos, Lua, logros, trucos de
  Flycast, mandos de Dreamcast, renderizadores y caché de texturas.
- **Queda de Flycast** (paso del plan que lo quita): decodificador/SHIL/SSA/emisor/gestor de bloques/
  JIT (paso 5, generador propio) y la capa de plataforma (protección de páginas, manejador de fallos).
  El programa constructor (`VirtuaNBA-Recompiled.exe`) sigue siendo la build de Flycast hasta el paso 5.
- **Validación** (frente a la versión anterior): RAM idéntica en la sesión de 12.100 fotogramas, el
  arranque con BIOS real (3.000) y el primer arranque sin datos (mismos ficheros EEPROM/SRAM escritos);
  sonido idéntico byte a byte (1.500 fotogramas); capturas idénticas (14); guardar/cargar exacto; un
  estado guardado por el núcleo anterior es byte a byte el del nuevo (salvo un puntero del host que ya
  variaba entre ejecuciones) y se carga igual; modo de render en hilo aparte probado.

## Novedades (2026-12-09) — fase 2, hito 6 (quitar Flycast): CPU y vídeo propios

- **CPU SH-4 propia** (`core/vnba/cpu/`, CMake `VNBA_OWN_SH4`): semántica de las 212 formas de instrucción
  (`vnba_sh4_isa.cpp`, comprobada con el fuzzer `vnba/tools/sh4_fuzz/run.sh`), intérprete y bancos de
  registros, modo de la FPU (`vnba_sh4_cpu.cpp`), registros internos y periféricos, store queues
  (`vnba_sh4_mmr.cpp`), planificador de eventos (`vnba_sh4_sched.cpp`), espacio de direcciones y mapa de
  memoria NAOMI (`vnba_mem.cpp`), MMU (`vnba_mmu.cpp`), tabla de senos de FSCA (`vnba_sh4_rom.cpp`) y el
  análisis de bloques del código sin bloque precompilado, como la BIOS (`vnba_block.cpp`;
  `VNBA_BLOCK_VERIFY=1` lo compara con el decodificador de Flycast).
- **Vídeo propio** (`core/vnba/render/`, CMake `VNBA_OWN_VIDEO`): registros del PowerVR2 y sus DMA del bus
  del sistema (`vnba_pvr.cpp`), generador de sincronismo con sus interrupciones de línea (`vnba_spg.cpp`),
  acceso a la VRAM por las ventanas de 64 y 32 bits y conversor YUV (`vnba_pvr_mem.cpp`), entrada del
  tile accelerator con su máquina de estados e interrupciones de fin de lista, y contextos de listas
  (`vnba_ta_fifo.cpp`), y la parte del emulador del renderizado: cola de dibujo, presentación, volcado del
  frame buffer (`vnba_renderer_if.cpp`). Sin Elan (eso es NAOMI 2).
- **El renderizador propio es el único** en la build libretro/OpenGL: fuera los de Flycast (OpenGL,
  OpenGL por píxel, Vulkan, DirectX), su analizador de listas y sus utilidades; fuera también los modos de
  comparación `VNBA_TA_VERIFY` / `VNBA_TEX_VERIFY` (ya cumplieron). El programa propio quita las opciones
  "Gráficos" y "Transparencias precisas". Necesita OpenGL 4.3: sin él el juego no se ve (antes se usaba
  el de Flycast como respaldo).
- **Validación**: RAM idéntica fotograma a fotograma frente a la versión anterior (sesión de 12.100
  fotogramas y arranque con la BIOS real, 3.000), guardar/cargar exacto, y las capturas del renderizador
  propio idénticas píxel a píxel.

## Novedades (2026-12-06, tarde) — fase 2, hito 5: placa NAOMI propia

- **Placa de ROM y registros de la placa** (`core/vnba/naomi/vnba_naomi.cpp`, CMake `VNBA_OWN_NAOMI`):
  offsets PIO y DMA del cartucho (con el modo de 4 MB de las placas "M2"), DMA del cartucho a la RAM por
  el bus G1 con la misma velocidad, registros DIMM / multiplaca / LED, bus G2 externo, y los dos chips de
  número de serie X76F100 (`vnba_x76f100.h`) que la BIOS lee al arrancar. Flycast sigue cargando los
  ficheros de la ROM (eso va en el hito 6).
- **Maple, MIE y placa JVS** (`vnba_maple.cpp`, CMake `VNBA_OWN_MAPLE`): DMA de Maple con su tiempo de
  bus, el puente MIE (subida de su programa, comandos 0x86, EEPROM del juego en `<juego>.eeprom`) y la
  placa de E/S 837-13551 (botones, monederos, 8 analógicos) con el mapeo de botones del juego.
- **Interfaz de sonido** (`core/vnba/sound/vnba_aica_if.cpp`, CMake `VNBA_OWN_SOUND_IF`): RAM de sonido,
  reset del ARM, reloj de tiempo real, DMA del bus G2 y la parte de sonido de los estados guardados.
- **Bus del sistema e interrupciones de Holly** (`core/vnba/board/vnba_holly.cpp`) y **BIOS / SRAM de
  respaldo** (`vnba_nvmem.cpp`, `<juego>.nvmem`), dentro de `VNBA_OWN_BOARD`.
- **Encuesta** `vnba/docs/naomi_survey.md` (`VNBA_NAOMI_SURVEY`): el juego solo usa el bus Maple A; ni
  red, ni DIMM, ni descifrado, ni DMA G2.
- **Validación**: RAM idéntica fotograma a fotograma frente a la versión anterior en la sesión completa
  (12.100 fotogramas), arrancando con la BIOS real (3.000) y en el primer arranque sin EEPROM ni SRAM
  (2.500); los ficheros `.eeprom` y `.nvmem` resultantes son idénticos. Guardar/cargar exacto; los estados
  guardados con versiones anteriores se cargan (se ignoran el mando y la tarjeta de memoria que Flycast
  conectaba en los buses B y C, que el juego no usa). Mismo rendimiento.
- `lr_headless`: `LR_STATE_SAVE=<fichero>@N` / `LR_STATE_LOAD=<fichero>@N` para probar estados entre núcleos.

## Novedades (2026-12-06) — fase 2, hito 4: sonido propio

- **CPU de sonido ARM7 propia** (`core/vnba/sound/vnba_arm7_core.h`, `vnba_arm7.cpp`): intérprete
  validado instrucción a instrucción contra el de Flycast con un fuzzer diferencial
  (`vnba/tools/arm7_fuzz/run.sh`: 3 millones de instrucciones aleatorias, 0 diferencias).
- **Chip AICA propio**: registros, temporizadores e interrupciones (`vnba_aica.cpp`), los 64 canales y
  la mezcla (`vnba_aica_channels.cpp`) y el DSP de efectos (`vnba_aica_dsp.cpp`). Opciones CMake
  `VNBA_OWN_SOUND_CPU` / `VNBA_OWN_SOUND_CHIP` (OFF = Flycast, para comparar).
- **Encuesta** (`vnba/docs/aica_survey.md`, `VNBA_AICA_SURVEY=<fichero>`): ADPCM, PCM 16/8 bits con bucles,
  envolvente, filtro, envíos al DSP, temporizador B; sin DMA ni MIDI.
- **Validación**: audio (`LR_AUDIO_DUMP`) y RAM idénticos byte a byte en toda la sesión frente a Flycast
  con su intérprete ARM; DSP idéntico con los efectos activados.
- **Cambios que se oyen**: la temporización del ARM es la del intérprete (antes, recompilador), así que el
  sonido y la partida se desarrollan algo distinto desde el fotograma 241; y el **DSP** (efectos como la
  reverberación, que el juego programa) ahora se activa: Audio → «Efectos de sonido (DSP)», activado por
  defecto (Flycast lo traía desactivado).
- **Resuelto**: cargar un estado reproduce exactamente la misma partida (antes, con el recompilador ARM,
  no).

## Novedades (2026-12-05) — fase 2, hito 3 completo: entrada del renderizador propia

- **Parser del TA propio** (`core/vnba/render/vnba_ta.cpp`): convierte las listas de dibujo del juego
  (parámetros de 32/64 bytes) en vértices, polígonos, volúmenes modificadores, pasadas e índice de tiras; como
  máquina de estados sobre bloques de 32 bytes. Incluye los retoques de panorámico del proyecto para los sprites
  y el plano de fondo.
- **Texturas propias** (`vnba_tex.cpp`): twiddled, VQ, planas con stride, 1555/565/4444, paletas de 4 y 8 bits
  (índices para el shader o convertidas), cadenas de mipmaps; paleta y lectura directa del framebuffer.
  Los cambios se detectan por hash del contenido de VRAM (y paleta/stride) la primera vez que se usa la textura
  en cada fotograma, sin proteger páginas de memoria.
- **Transformación TA → pantalla propia** (`vnba_view.cpp`): matriz, panorámico, scissor base y recorte por tesela.
- **Validación**: con `VNBA_TA_VERIFY=1` / `VNBA_TEX_VERIFY=1` el núcleo ejecuta además las piezas de Flycast y
  compara: 11.000 renders con listas idénticas, 34,8 millones de consultas de textura con píxeles idénticos,
  matrices y recortes idénticos (también en panorámico 2×); imágenes iguales a las de antes.

## Novedades (2026-12-04) — fase 2, hito 3: renderizador propio

- **Renderizador PowerVR2 propio** (`core/vnba/render/vnba_gl.cpp`, OpenGL 4.3 + clip control),
  limitado a lo que el juego usa según la encuesta gráfica (`vnba/docs/pvr_survey.md`,
  `VNBA_PVR_SURVEY=<fichero>`): lista opaca, traslúcida con orden por píxel (A-buffer),
  volúmenes modificadores como sombras (también sobre los fragmentos traslúcidos), niebla por
  tabla, render a textura, recorte por tesela y scissor base, paletas con filtrado bilineal.
- Rasteriza como el hardware: sin recorte cercano/lejano, profundidad z = 1/w en búfer float,
  corrección de perspectiva por píxel y sombreado plano desde el último vértice.
- **Programa propio**: Opciones → Vídeo → «Gráficos» elige *Propio* (por defecto) o *Flycast*.
  Si la GPU no tiene OpenGL 4.3, el núcleo vuelve solo al de Flycast.
- Sigue compartido con Flycast (siguientes partes del hito): el parser del TA, la
  decodificación/caché de texturas y la transformación TA → pantalla.
- **Validación** frente al renderizador per-pixel de Flycast (misma instantánea y guion,
  640×480): RAM idéntica en cada fotograma y listas de dibujo idénticas render a render
  (`VNBA_RENDER_TRACE=1`); 48 capturas en 12.100 fotogramas: todas ≥ 42 dB, la mayoría
  ≥ 87 dB o idénticas, ≤ 0,02 % de píxeles con diferencia > 48.
- Herramientas de depuración: `VNBA_POLY_DUMP=<n.º de render>` (vuelca las listas),
  `VNBA_SKIP_FIRST=<índice>` (omite un polígono), `LR_SHOT_RANGE=a,b` en `lr_headless`.

## Novedades (2026-11-07, noche)

- **Primer arranque rápido en el constructor.** Sin instantánea, la BIOS se ejecutaba en el intérprete del
  ejecutor AOT (aún no hay código recompilado) y era varias veces más lenta. Ahora el constructor arranca la BIOS
  con el dynarec de Flycast; al compilar por primera vez el bloque del punto de entrada (0x0C020500, en
  `compilePC`, con todo el estado en memoria) guarda la instantánea, genera el código y termina. En pruebas:
  24 s → 12 s sin limitar la velocidad, y el código generado es idéntico byte a byte.

## Novedades (2026-11-07)

- **Distribución legal: motor + constructor.** El .exe ya no lleva código del juego. Cada usuario ejecuta
  `CONSTRUIR_JUEGO.bat`: descarga llvm-mingw (comprobado por SHA-256), el propio .exe arranca el juego hasta su
  punto de entrada y vuelca todo el programa a C++ (76.057 bloques en ~2 s; `VNBA_GENERATE`), y se compila
  `vnba_game.dll`. El motor la carga con `aot_module.cpp` y le pasa los servicios por `AotHostApi`
  (`aot_dll_api.h`, `aot_dll_shim.cpp`). Validado en Linux con el .so: hash de RAM idéntico en todos los
  fotogramas frente a la versión con los bloques enlazados. Gráficos, sonido y música nunca estuvieron en el
  .exe: se leen de la ROM del usuario.
- **Región**: selector Japón / EE. UU. / Exportación / Corea; una instantánea de arranque por región
  (`vnba_boot_<jp|us|ex|kr>.state`). Japón cambia de verdad las pantallas de aviso y licencia.
- **Trucos**: reloj de partido infinito (0x0C198068, en fotogramas) y reloj de posesión infinito (0x0C19E008).
  El código "All-NBA team" (Start sobre Cleveland, Nueva York, Boston y Atlanta) se probó en la selección de
  equipos y no aparece ningún equipo nuevo en esta versión arcade.
- **Menú**: botón Reiniciar (vuelve a arrancar desde la instantánea), Salir a la izquierda.
- **Idioma español** completo (705 textos de Flycast + los propios).
- **FXAA** (DirectX 11 y OpenGL), además del supermuestreo de la resolución interna.
- **Créditos**: enlace a https://buymeacoffee.com/pocket_lucho en Acerca de.
- Documentación y comentarios en inglés (README.md, vnba/docs/TECHNICAL.md); repositorio en GitHub.
- Descartado: ray tracing (el juego no describe la escena en 3D, envía triángulos ya proyectados al PowerVR) e
  interpolación a más de 60 fps (la lógica va a 60 Hz; inventar fotogramas intermedios produciría artefactos).

## Novedades (2026-10-31, noche)

- Icono propio (pelota de baloncesto) en el .exe (`shell/windows/vnba/vnba.rc`, con versión =
  fecha de compilación y autoría en las propiedades del archivo) y en la ventana/barra de tareas
  (`core/vnba_icon.h`, 64×64).

## Novedades (2026-10-31, mañana)

- Pantallas 2D en 4:3: los laterales se rellenan con la columna de píxeles del borde de la
  imagen (se añade un sprite extra por cada sprite que toca el borde de la pantalla).
  `VNBA_2D_NOFILL=1` lo desactiva.
- Ventana titulada "VIRTUA NBA - RECOMP"; en Settings → About, datos de esta compilación
  (versión = fecha de compilación, autor Pocket_lucho con Claude, nº de bloques recompilados),
  además de la información de Flycast en que se basa.

## Novedades (2026-10-31)

- **Panorámico limpio: cámara 16:9 + HUD 4:3.** El juego vuelve a generar la vista 16:9 él
  mismo (sin descartes en los bordes) y el HUD ya no sale estirado. El HUD de Virtua NBA se
  dibuja entero con *sprites* del PowerVR (marcador, nombres, logos, reloj, minimapa, textos);
  los marcadores 1P/COM y el 3D son polígonos normales. Así que al decodificar cada sprite
  (`ta_vtx.cpp`, `AppendSpriteVertexB`) se comprime su X hacia el centro (×0,75); al estirar la
  imagen a 16:9 recupera sus proporciones. Las pantallas 2D salen centradas en 4:3.
  `VNBA_HUD_STRETCH=1` vuelve al HUD estirado.
- **Por qué no la otra vía** (dejar la cámara en 4:3 y ensanchar sólo el descarte): el juego
  descarta en varios sitios distintos. Localizados y documentados: planos laterales del
  frustum (`0x0C2DD5F0`, función `0x0C0C1E36`), escala de proyección de recorte
  (`0x0C18E860` → `0x0C2DD630`, usada por los renderizadores `0x0C0C91F0` y `0x0C0CCxxx` que
  escriben en el TA por store queues) y el bucle de visibilidad de jugadores para las flechas de
  borde (`0x0C057110`, fr14/fr15 = tan del FOV). Aun ensanchando todo eso, los jugadores (que
  van por listas DMA) se seguían cortando. Queda como modo experimental `VNBA_WS_MODE=cull`.
- **Menús de Flycast limpiados** en el producto: fuera idioma/emisión/región/cable de
  Dreamcast, puertos Dreamcast y VMU, carpeta de juegos y carátulas, carpetas de BIOS/VMU,
  RetroAchievements, trucos, "Insertar disco", pestaña Advanced (CPU/dynarec/depuración),
  VMU en pantalla, framebuffer completo, video routing y los ajustes genéricos de panorámico
  (sustituidos por una sola casilla "Widescreen 16:9").
- **Online (GGPO)**: compatible con el ejecutor AOT. El rollback de GGPO protege toda la RAM
  por páginas igual que el AOT protege las páginas de código: las escrituras del código
  recompilado fallan, GGPO guarda la página y luego el AOT invalida lo que toque. Al restaurar un
  estado, GGPO copia páginas sin pasar por esa vigilancia, así que ahora el AOT re-valida las
  versiones de bloque tras cada rollback. Requisito: los dos jugadores con el mismo .exe, romset
  y opción de panorámico (el panorámico parchea datos del juego en RAM). Pendiente de probar
  entre dos PCs.

## Novedades (2026-10-30, noche)

- **Bloqueo del attract corregido.** No era del juego: cuando aparecía código sin recompilar, el
  fallback lo decodificaba con el decodificador del dynarec y éste lo registraba en su gestor de
  páginas con un puntero a un objeto temporal; la siguiente escritura en esa página disparaba un
  `verify` (en Windows, un debug break = cuelgue). Ahora el fallback no registra nada. El attract
  completa ciclos enteros (intro, título, aviso, ranking, demos, tutoriales) sin colgarse.
- **Extracción del código desde la ROM**: el código del juego es `program.bin` tal cual (sin
  compresión ni overlays). Las "versiones distintas" vistas en `0x0C020000–0x0C05FFFF` eran el
  programa propio de la BIOS (pantalla NAOMI), que usa esa zona antes de cargar el juego.
  `aot_static.cpp` (`VNBA_AOT_STATIC=semillas.txt`) decodifica todo lo alcanzable desde las
  funciones de Ghidra, los bloques observados y los punteros a código válidos (cadenas sin
  opcodes inválidos), siguiendo saltos, caídas y retornos. Resultado: **63.459 bloques**
  (33.000 nunca vistos en ejecución). 0 fallbacks en attract; 4 en una partida con entradas
  nunca vistas (una función a la que se llega por una dirección calculada).
- Los bloques del código propio de la BIOS se excluyen (en modo sin BIOS no se ejecutan; el
  primer arranque con BIOS los ejecuta por el fallback, correcto y con el mismo timing).

## Hallazgos que corrigen el análisis anterior

- (Corregido) `program.bin` **sí** es el código del juego. Lo que difería en `0x0C020000–0x0C05FFFF`
  durante los primeros ~650 frames era el programa de la BIOS, que usa esa zona antes de cargar
  el juego.
- El runtime anterior (`runtime/`) no ejecutaba el juego: 354 funciones, el resto stubs, bucle
  principal fijo de 5 frames, y el `frame.bmp` era un triángulo de prueba.
- Flycast lee el reloj del host al arrancar (RTC de AICA); para comparar ejecuciones hay que
  fijarlo (`VNBA_FIXED_RTC=1`).
- Queda una sensibilidad de Flycast a la velocidad del host: la palabra de RAM `0x0C2993D4`
  vale 5 o 7 según lo rápido que corra la emulación (afecta igual a la referencia y al AOT).
  Bajo las mismas condiciones, referencia y AOT dan RAM idéntica byte a byte. Pendiente de
  localizar para tener comparaciones largas 100 % deterministas.

## Novedades (2026-10-30, tarde)

- **Rendimiento**: el ejecutor AOT era ~40 % más lento que el dynarec de Flycast (build -O1 +
  `unordered_map` por bloque + memoria siempre por `addrspace`). Ahora: tabla de despacho directa
  (directorio de páginas → slot por dirección), lectura/escritura de RAM en línea sobre la vista
  protegida de la memoria, y -O2 en el código generado → a la par con el dynarec en la medición
  (21–23 s frente a 21 s para 1.500 frames). Traza idéntica a la referencia en 897.000 timeslices.
- **Arranque sin BIOS** (`aot_boot.cpp`): la primera vez arranca con la BIOS y, en `gamePC`
  (0x0C020500), guarda el estado completo de la máquina (`data/vnba_boot.state`, 1,5 MB). Las
  siguientes veces arranca desde ahí sin `naomi.zip`: directo al logo de SEGA.
  Tras la entrada el juego no ejecuta código de la BIOS; sólo lee 4 zonas de datos (tabla de
  servicios en 0x60000–0x66FFF, bloque de identificación 0x1FFD00, una cadena en 0x10FAB y dos
  bytes por punteros nulos), que se guardan en la instantánea. Si alguna vez lee fuera de esas
  ventanas se registra un aviso. Verificado: la traza arrancando sin BIOS es idéntica a la
  continuación de la traza con BIOS durante 6,6 millones de timeslices (salvo el instante del
  próximo evento del planificador en 8 de ellos, sin efecto en registros ni RAM).
- **Lanzador / producto** (`-DVNBA_PRODUCT=ON`): `VirtuaNBA-Recompiled.exe`, título propio, abre
  `roms/virnba.zip` sin pasar por el menú del emulador, mensajes claros si falta el juego o (sólo
  la primera vez) la BIOS.
- **Panorámico y resolución** por defecto en el producto: 16:9 (Hor+, el 3D del juego llena los
  lados y el HUD queda centrado sin deformar), resolución interna 960p, anisotrópico 4x.
  Pantallas 2D (logos, selección de equipo) quedan en 4:3.
- **Cobertura**: 31.568 bloques. Cada pabellón/equipo carga su propio código; 3 pasadas
  aleatorias añadieron 751 bloques. 0 bloques sin cubrir en 6.000 frames de una partida repetida.

## Panorámico nativo (2026-10-30, noche)

- Causa de que público, jugadores y canasta desaparecieran en los bordes: el **culling** del juego
  usa su campo de visión 4:3; el suelo es una pieza grande y siempre se dibuja.
- La cámara rellena descriptores de viewport (`0x0C13ACA4` pantalla completa, `0x0C13AE0C` y
  `0x0C13AF74` medias pantallas) con un **aspecto** tomado de literales (`0x0C04F0CC` = 4/3,
  `0x0C04F0D8` = 2/3) en `0x0C04EFA0`. Poniendo 16/9 y 8/9 el propio juego proyecta y descarta con
  un campo Hor+; el renderizador estira 4:3→16:9 (`ScreenStretching` 133). Activo por defecto en el
  producto (`VNBA_NATIVE_WS=0` para el modo anterior). Las flechas "1P/COM" quedan en el borde real.
- Contrapartida: HUD y pantallas 2D salen 33 % más anchos. El HUD usa la misma transformación de
  viewport que el 3D (comprobado: ampliar el viewport desplaza/escala el HUD; las variables globales
  `0x0C2E19D0..DC` = 1/alto, 1/ancho, alto, ancho escalan el HUD de forma uniforme en x e y).
  Para un HUD sin estirar hace falta un hook en el código recompilado al dibujar el HUD.
- Herramientas: `VNBA_POKE` / `VNBA_PEEK` (forzar/leer RAM cada timeslice), `VNBA_TA_LOG`
  (envíos al TA con el bloque de origen).

## Pendiente (por orden)

1. **HUD sin estirar en panorámico nativo**: hook al dibujar el HUD para restaurar la escala 4:3
   (o anclarlo a los bordes sin deformar); pantallas 2D a 4:3 con bandas.
2. **Rendimiento**: encadenar bloques con salto estático; medir en Windows con GPU real.
3. **Linux**: empaquetado (AppImage) del producto.
