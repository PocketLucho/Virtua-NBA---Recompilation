# Encuesta de la placa NAOMI (fase 2, hito 5)

Qué usan Virtua NBA y la BIOS de la placa, para dimensionar el código propio de `core/vnba/naomi`,
`core/vnba/board/vnba_holly.cpp`, `vnba_nvmem.cpp` y `core/vnba/sound/vnba_aica_if.cpp`.

Herramientas:
- `VNBA_MMIO_LOG=<fichero>`: cuenta accesos por dirección (registros de placa).
- `VNBA_NAOMI_SURVEY=<fichero>`: cuenta comandos Maple / MIE / JVS (ganchos en los módulos de
  Flycast, así que solo informa con `VNBA_OWN_MAPLE=OFF`; el fichero se reescribe cada 2.000 eventos).

Sesiones: la partida de prueba completa (12.100 fotogramas, `input2.txt`, arranque sin BIOS) y
2.500 fotogramas arrancando con la BIOS real (`VNBA_BIOS_BOOT=1`).

## Cartucho (placa de ROM tipo "M2", 0x5F7000-0x5F70FF)
| Registro | Juego | BIOS |
|---|---|---|
| 0x5F7000/04 offset PIO | 115 escrituras (solo para el bit de modo plano) | 54 |
| 0x5F7008 dato PIO | — | ~1.050.000 lecturas (suma de comprobación de la ROM) |
| 0x5F700C/10/14 offset y cuenta de DMA | 114 transferencias | 49 |
| 0x5F703C DIMM (sin placa DIMM) | 12.513 lecturas (0xFFFF) | 1.415 |
| 0x5F7050-5C, 0x5F7070/74 multiplaca / UART | — | sondeo (valores fijos) |
| 0x5F7068 LED | 12.617 | 1.471 |
| 0x5F7078/7C chip de ID de la placa de ROM (X76F100) | — | 2.914 / 476 |
| 0x5F7018-28 placa de comunicaciones M3 | — | — |
| Puerto de descifrado (0x4001FFFE) | — | — |

DMA del cartucho por el bus G1 (SB_GDSTAR/GDLEN/GDDIR/GDEN/GDST): todo el juego carga sus
datos así. El chip de ID de la placa base se lee por el puerto PDTRA del SH-4 (solo la BIOS).

## Maple / JVS (solo bus A; los buses B-D nunca se usan)
| Comando Maple | Partida | BIOS |
|---|---|---|
| 0x01 petición de dispositivo | 4 | 8 |
| 0x03 reinicio | 1 | 2 |
| 0x80 subida del programa del MIE | 342 | 684 |
| 0x82 identificación | 2 | 4 |
| 0x86 comando JVS | 15.832 | 5.995 |

Subcomandos 0x86 del MIE: 0x01, 0x03 (leer EEPROM), 0x13 (petición repetida), 0x15 (recibir),
0x17 y 0x21 (transmitir), 0x27 (varias transmisiones, BIOS), 0x31 (interruptores DIP). La
escritura de EEPROM (0x0B) no aparece con una EEPROM ya configurada (la BIOS la escribe la primera vez).

JVS (placa 837-13551, nodo 1): 0xF0 reinicio, 0xF1 dirección, 0x10-0x14 identificación y
características; cada fotograma 0x20 (interruptores, 2 jugadores x 2 bytes), 0x21 (2 monederos)
y 0x22 (8 canales analógicos).

## Bus del sistema / Holly
Estado e interrupciones (0x5F6900/08, máscaras 0x5F6910-0x5F6954), DMA del canal 2 al TA
(0x5F6800-08), Maple (0x5F6C04-8C), G1 (0x5F7404-18 y tiempos 0x5F7480-B8, 0x5F74E4), DMA G2
del sonido y externos solo desactivados (0x5F7814/34/54/74, 0x5F78BC), PVR-DMA desactivado
(0x5F7C14).

## Otros
- RTC (0x00710000/04): 687 lecturas en la partida.
- SRAM de respaldo (0x00200000, 32 KB): ~24.000 escrituras (contabilidad y récords).
- RAM de sonido: el SH-4 la escribe directamente (sin DMA G2).
- Bus G2 externo (0x01000000-): la BIOS sondea placas de red / DIMM y no encuentra nada.
