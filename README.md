# VocalDarkSide — vocal strip

Plugin de voz todo en uno (AU / VST3) hecho con JUCE 8.

![VocalDarkSide en el preset "Gilmour – Comfortably Numb (coro)"](docs/screenshot.png)

En la cabecera, la voz entra al prisma como una línea blanca y sale como seis haces de colores que
ondulan con la señal procesada. Cada módulo se ve como un equipo de rack: placa frontal propia, perillas de
hardware, VU de aguja en la consola y el compresor, y bobinas que giran en la cinta mientras el DAW reproduce.
Los módulos van en una franja con scroll horizontal, así que se pueden seguir agregando sin agrandar la ventana.

## Descargar

La versión compilada para Mac (AU + VST3 universales, Intel y Apple Silicon, macOS 10.13 o superior)
está en **[Releases](https://github.com/chichorivera/vocaldarkside/releases/latest)** como
`VocalDarkSide-mac.zip`. Para instalarla, mira [Instalar en Mac](#instalar-en-mac).

Para Windows hay un VST3 de 64 bits, `VocalDarkSide-windows.zip`, compilado automáticamente pero todavía
**sin probar en un DAW de Windows**. Para instalarlo:

1. Descomprime el zip. Trae `VocalDarkSide.vst3`, que en Windows es una carpeta (el formato estándar de VST3).
2. Copia `VocalDarkSide.vst3` completo, sin abrirlo ni sacar nada de adentro, a `C:\Program Files\Common Files\VST3`
   (Windows pedirá permiso de administrador).
3. Abre el DAW y, si no lo detecta solo, haz un escaneo de plugins.

No hace falta instalar el Visual C++ Redistributable: el runtime va incluido en el plugin.

**Cadena:** Input → Console → EQ → Compresor → Tape → Sat/ADT → Doubler → Echo y Plate en paralelo → Output

Sigue el orden de un estudio de los 70: la voz entra a la consola, se ecualiza y comprime, se graba en cinta y
en la mezcla se dobla y se manda al eco y a la placa.

| Sección | Controles |
|---|---|
| **Console** | Preamp y consola de época. **Drive** empuja la entrada contra la saturación (con la ganancia compensada); **Valve / TG** va de válvula (asimétrica, armónicos pares, cálida) a transistor (simétrica, impares, con mordida, como las consolas de Abbey Road de los 70); **Warmth** engorda graves y medios bajos y suaviza los agudos. Sobremuestreo 2x |
| **EQ** | HPF 20–500 Hz (12 o 24 dB/oct), low shelf, lo-mid y hi-mid paramétricos con Q, "air" (high shelf) |
| **Compressor** | Tres estilos: **Clean** (picos, transparente), **Opto** (detector RMS, ataque suave y release en dos etapas que se alarga cuanto más comprime) y **FET** (ataque de 20 µs a 0,8 ms, rodilla dura y armónicos que crecen con la compresión). Threshold, ratio, knee, attack, release, makeup, mix paralelo y VU de reducción |
| **Tape** | Grabadora de cinta: velocidad 7.5 / 15 / 30 ips (cambia el head bump y cuántos agudos se pierden), **Drive** con pre/de-énfasis (los agudos saturan antes), **Bump** (realce de graves), **Wow** y **Flutter** (variaciones lentas y rápidas de velocidad) |
| **Sat / ADT** | Saturación asimétrica y ADT: dos copias retrasadas que derivan lentamente, abiertas en estéreo (doblaje artificial al estilo Abbey Road) |
| **Doubler** | Dos tomas extra de la voz: una unos cents más grave y otra más aguda, con retrasos distintos y una pequeña deriva. **Separación** en 0 no dobla nada; al subir, las voces aparecen al centro y se abren hasta quedar una a la izquierda y otra a la derecha. También Level, Detune (cents) y Delay. La voz original pasa sin latencia |
| **Echo** | Delay de cinta con tiempo libre o sincronizado al tempo del DAW, filtros en las repeticiones, wow/flutter, ping-pong y "> Plate" para mandar el eco a la reverb |
| **Plate** | Reverb de placa (topología Dattorro) con pre-delay, decay, damping, low/high cut y ancho estéreo |

Acepta mono→estéreo (pista de voz mono en Logic/MainStage), mono→mono y estéreo→estéreo.

## Presets

18 de fábrica: Init, 8 de Gilmour (Comfortably Numb coro, Time, Money, Us and Them, Wish You Were Here,
Dogs, Echoes, High Hopes) y 7 de Waters (Comfortably Numb estrofas, Brain Damage, Another Brick pt.2,
Pigs, Shine On, Mother, The Final Cut), más 2 del doubler (Doble abierto L/R y Doble sutil). Cada preset
muestra una nota breve en la interfaz.

Son **puntos de partida inspirados** en esas voces, no recreaciones exactas de las mezclas.
Los de Gilmour y Waters usan la consola y la cinta según la época: carácter de transistor para los discos de
Abbey Road de 1971 a 1975, mesas más neutras para Animals y The Wall, y cinta a 30 ips casi sin wow para High Hopes.
Lo primero que conviene ajustar es el **Threshold** del compresor según tu micrófono y tu nivel de entrada.
Los ecos sincronizados toman el tempo del proyecto: pon el BPM de la canción en Logic/MainStage.

- Los presets de usuario se guardan con **GUARDAR** como archivos `.vdspreset` (XML) en
  `~/Library/Audio/Presets/JJRC/VocalDarkSide` en Mac, o en `%APPDATA%\JJRC\VocalDarkSide\Presets` en Windows.
- Las flechas `<` `>` recorren todos los presets (de fábrica y de usuario).
- El DAW también ve los presets de fábrica como "programas".
- Para crear o modificar presets de fábrica, edita `Source/presets/FactoryPresets.cpp`. Solo se listan los
  parámetros que cambian respecto del valor por defecto.

## Compilar

### Opción fácil: GitHub Actions
1. Sube esta carpeta a un repositorio de GitHub (puede ser privado).
2. Cada push compila automáticamente. En **Actions → Build VocalDarkSide → Artifacts** quedan:
   - `VocalDarkSide-mac.zip`: AU + VST3 universales (Intel y Apple Silicon), macOS 10.13 o superior
   - `VocalDarkSide-windows.zip`: VST3

### Opción local (Mac)
Requiere Xcode y CMake 3.22 o superior (`brew install cmake`):
```bash
cmake -B build -G Xcode
cmake --build build --config Release
```
JUCE se descarga solo. Si ya lo tienes, usa `-DJUCE_PATH=/ruta/a/JUCE`.

### Instalar en Mac
Descomprime `VocalDarkSide-mac.zip` (el de Releases trae directamente `VocalDarkSide.component` y
`VocalDarkSide.vst3`) y, en esa carpeta:
```bash
cp -R VocalDarkSide.component ~/Library/Audio/Plug-Ins/Components/
cp -R VocalDarkSide.vst3 ~/Library/Audio/Plug-Ins/VST3/
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/VocalDarkSide.component
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/VocalDarkSide.vst3
killall -9 AudioComponentRegistrar 2>/dev/null
```
Luego abre Logic: **Logic Pro → Ajustes → Plug-in Manager**, busca VocalDarkSide y, si aparece como fallido,
usa "Reset & Rescan Selection". En MainStage aparece en **Audio Units → JJRC → VocalDarkSide**.

El plugin informa una latencia fija de 1,5 ms (la necesita el wow de la cinta). Logic y MainStage la compensan
solos.

El build usa firma ad-hoc (no notarizada). Para distribuirlo a terceros sin pasos manuales necesitas una
cuenta de Apple Developer y notarizar.

## Pruebas
```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DVOCALDARKSIDE_BUILD_TESTS=ON
cmake --build build
./build/VocalDarkSideTest_artefacts/Release/VocalDarkSideTest build/VocalDarkSide_artefacts/Release/VST3/VocalDarkSide.vst3 /tmp/mv
```
`VocalDarkSideTest` carga el VST3, pasa una voz sintética por cada preset y revisa NaN/Inf, niveles, cola y CPU.
También prueba guardar y restaurar el estado. `VocalDarkSideUISnap <dir> [ancho]` saca capturas de la interfaz
(con ancho, también una sin scroll). `VocalDarkSideDSPTest` mide cada módulo con señales de prueba: que el doubler
no toque la señal con separación 0, el head bump y la pérdida de agudos de la cinta, el wow, y los armónicos pares
(válvula) e impares (transistor) de la consola.

## Estructura
```
Source/
  PluginProcessor.*      cadena de audio y parámetros
  PluginEditor.*         interfaz
  Parameters.h           IDs de parámetros (no los cambies si ya tienes presets guardados)
  dsp/                   consola, EQ, compresor, cinta, sat/ADT, doubler, echo, plate
  presets/               presets de fábrica y gestor de presets
  ui/                    look & feel y widgets
tools/                   pruebas offline
```

## Ideas para la próxima versión
De-esser, oversampling en la saturación, interfaz escalable
y medidores de entrada/salida en dB.
