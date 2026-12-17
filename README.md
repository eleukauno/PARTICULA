# LOUDMASTERZ — cadena de master (111)

> **Antes se llamaba PARTICULA.** Es el mismo plugin (mismo código interno), así que tus proyectos lo abren igual. Al instalar la versión nueva, borrá el `PARTICULA.vst3` viejo para que no aparezca dos veces.

![](capturas/loudmasterz.png)

**Novedades v2.0:** nombre nuevo, interfaz negra y dorada con tipografía serif, y ventana escalable (arrastrá la esquina de abajo a la derecha, 60 % a 200 %).

Cadena de mastering de una sola perilla principal, en la línea del God Particle: ponés **INPUT** y vas empujando hasta llegar al volumen que querés. Por dentro tiene EQ de color, control de graves, compresión de bus, saturación y un limitador con look-ahead a 4x.

## Cadena

`INPUT → EQ (Low / Presencia / Air) → TIGHT + BASS MONO (<120 Hz) → WIDTH (>120 Hz) → GLUE → SATURACIÓN (4x) → LIMITADOR (4x) → CEILING`

| Control | Qué hace |
|---|---|
| **INPUT** | Cuánto empujás la mezcla contra el limitador = cuánto volumen ganás. |
| **LOW** | Shelf en 90 Hz (bombo / 808). |
| **PRESENCIA** | Campana en 2.5 kHz (voz al frente). |
| **AIR** | Shelf en 11 kHz (brillo). |
| **WIDTH** | Apertura estéreo, solo arriba de 120 Hz. |
| **GLUE** | Compresor de bus 2:1 con detector sin graves (no bombea con el kick). Tiene ganancia de compensación automática. |
| **TIGHT** | Comprime solo lo que está abajo de 120 Hz: 808 y sub parejos. |
| **SATURACIÓN** | Redondea los picos antes del limitador (más volumen con menos limitación) y suma armónicos. |
| **CEILING** | Techo de salida. -1 dB para streaming. |
| **BASS MONO** | Pone en mono todo lo que está abajo de 120 Hz. |
| **A/B IGUALADO** | Escuchás el original **al mismo volumen** que el procesado, así comparás sin que te engañe el volumen. |

El medidor marca LUFS **momentáneo, de corto plazo e integrado** (BS.1770 / EBU R128). RESET reinicia el integrado.

## Presets

Neutro, Trap Fuerte, Drill Oscuro, Rap/Boom Bap, Reggaetón, Pop Brillante, R&B Cálido, Rock, Streaming (-14 LUFS), Transparente, Club/Máximo.

Están pensados para una mezcla que pica entre **-6 y -3 dBFS** en el master. Siempre ajustá INPUT mirando el LUFS integrado.

## Descargar

- **Windows:** https://github.com/eleukauno/PARTICULA/raw/main/descargas/LOUDMASTERZ-Windows.zip
- **Mac:** https://github.com/eleukauno/PARTICULA/raw/main/descargas/LOUDMASTERZ-macOS.zip

Se actualizan solos cada vez que se compila una versión nueva.

## Instalar

- **Windows:** copiá `PARTICULA.vst3` a `C:\Program Files\Common Files\VST3`
- **Mac:** `PARTICULA.vst3` → `/Library/Audio/Plug-Ins/VST3` y `PARTICULA.component` → `/Library/Audio/Plug-Ins/Components`

## Compilar a mano

```
cmake -B build
cmake --build build --config Release
```
