# Nion Double

Doubler de 4 voces (JUCE 8). Formatos: VST3, CLAP, LV2 y Standalone.
La primera configuración necesita Internet y Git (descarga JUCE y clap-juce-extensions).

## Windows
Instala Visual Studio 2022 (Desarrollo de escritorio con C++), CMake y Git.

    cmake -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release --parallel 2

## Linux (Ubuntu/Debian)

    sudo apt install build-essential cmake git libasound2-dev libx11-dev libxext-dev libxrandr-dev \
      libxinerama-dev libxcursor-dev libxcomposite-dev libfreetype-dev libfontconfig1-dev
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel 2

Con poca RAM: usa --parallel 1 (el enlazado con LTO es lo más pesado).
Sin fast-math: añade -DNION_FAST_MATH=OFF.

## Compilar sin usar tu PC
Sube la carpeta a un repositorio de GitHub. En la pestaña Actions, al terminar "build",
descarga el artefacto de tu sistema (incluye los plugins).

## Instalar y cargar en REAPER
Los binarios quedan en build/NionDouble_artefacts/Release/.

| Formato | Windows | Linux |
|---|---|---|
| VST3 | C:\Program Files\Common Files\VST3 | ~/.vst3 |
| CLAP | C:\Program Files\Common Files\CLAP | ~/.clap |
| LV2  | C:\Program Files\Common Files\LV2  | ~/.lv2 |

Copia la carpeta/archivo completo. En REAPER: Options > Preferences > Plug-ins > VST
(o CLAP) > Re-scan. Luego en la pista: FX > Add > "Nion Double".
FL Studio: Options > Manage plugins > Find installed plugins. Ableton Live: solo VST3 de los tres.

## Decisiones de diseño
- ALIGN = YES: los LFO de las 4 voces arrancan en fase. NO: desfasados 90 grados.
- OCT y DETUNE usan un pitch shifter de 2 cabezales (ventana 30 ms): añade hasta 30 ms
  de retardo variable a esa voz, y en octavas tiene la coloración típica de los shifters ligeros.
  Con OCT 0 y DETUNE 0 el retardo es exacto.
- DEPTH 100 % = +/- 2 ms. GAIN de voz en -60 dB = -inf (la voz no consume CPU).
- La gráfica central muestra DELAY (X) y la modulación del LFO (Y): con DEPTH 0 queda en 0.

## Prueba del DSP (sin JUCE)

    g++ -std=c++17 -O3 tests/dsp_test.cpp -o dsp_test && ./dsp_test

JUCE tiene licencia AGPLv3 o comercial: revísala antes de distribuir el plugin.
