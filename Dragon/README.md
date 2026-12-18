# Dragon — VST3 de cuerdas orquestales (Windows / FL Studio)

Instrumento VST3 estilo "librería de cuerdas": Mood, Performance (Portamento, Legato,
Mono True Legato, Con Sordino), Envelope, Stereo Double, Reverb, 6 micrófonos,
Tune, Master, presets y teclado en pantalla. Interfaz oscura con dorado.

## Cómo obtener el Dragon.vst3 (la forma más fácil)

1. Crea un repositorio en GitHub y sube todo el contenido de esta carpeta (incluida `.github`).
2. Pestaña **Actions** → "Build Dragon VST3 (Windows)" → **Run workflow**.
3. Cuando termine (unos 10 min), descarga el artefacto **Dragon-VST3-Windows**.

## Compilar en tu PC (alternativa)

Requisitos: Visual Studio 2022 (carga "Desarrollo para el escritorio con C++"), CMake y Git.

    cmake -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release

El resultado queda en `build\Dragon_artefacts\Release\VST3\Dragon.vst3`.

## Instalar en FL Studio

1. Copia la **carpeta completa** `Dragon.vst3` a `C:\Program Files\Common Files\VST3\`.
2. FL Studio → Options → Manage plugins → **Find installed plugins** (Verify plugins).
3. Añade "Dragon" desde More plugins / Add (aparece como instrumento).

## Sonido

- **Sin samples**: usa un motor de cuerdas sintetizado (osciladores detuneados, filtro
  dinámico, vibrato, ruido de arco). Funciona al instante.
- **Con tus samples**: botón *Samples* → carpeta con WAV/AIFF/FLAC nombrados por nota,
  separando la nota con `_`, `-` o espacio, p. ej. `Violins_C3.wav`, `Violins_A#2.wav`
  o `60.wav` (C4 = 60). Dragon usa la muestra más cercana y la transporta; las muestras
  de más de 1,5 s se reproducen en bucle para notas largas.
- Los samples/arte de Hollywood Strings 2 son propiedad de sus autores y no se incluyen ni se copian aquí.

## Articulaciones

Selector junto a la sección (centro, abajo): **Sustain**, **Staccato**, **Pizzicato** y **Tremolo**.
Staccato y pizzicato son notas cortas y polifónicas; tremolo modula la amplitud a ~9,5 Hz.
Incluye presets de cada una. Con samples propios, las articulaciones siguen usando el mismo
sonido de base (aplican su propia envolvente / modulación sobre tus muestras).

## MIDI

| CC | Función |
|----|---------|
| 1  | Modulation wheel = dinámica |
| 5  | Legato time (escala el knob TIME) |
| 7 / 10 / 11 | Volumen / Pan / Expresión |
| 15 | Con Sordino |
| 22 | Mono True Legato |
| 64 | Pedal de sustain |

Pitch bend ±2 semitonos. Todos los knobs y faders son automatizables desde FL Studio.

## Licencia de JUCE

JUCE se usa bajo AGPLv3 o licencia comercial. Si vas a distribuir o vender Dragon, revisa
https://juce.com/legal/juce-8-licence/
