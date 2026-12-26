# Limiter JM — By Jezoar Martinez

Limitador VST3 (JUCE 8.0.6, C++17).

## Compilar en Windows
Necesitas Visual Studio 2022 (carga "Desarrollo para el escritorio con C++"), CMake 3.22+ y Git.
En una terminal, dentro de la carpeta `LimiterJM`:

    cmake -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release

La primera vez descarga JUCE (tarda varios minutos).

## Instalar
Copia la carpeta completa `build\LimiterJM_artefacts\Release\VST3\Limiter JM.vst3`
a `C:\Program Files\Common Files\VST3\` y reescanea plugins en tu DAW.
La versión Standalone queda en `build\LimiterJM_artefacts\Release\Standalone\`.

## Pruebas del DSP
    cmake -B build -DLIMITERJM_TESTS=ON
    cmake --build build --config Release --target dsp_test
    build\Release\dsp_test.exe

## Notas técnicas
- Latencia fija de 5 ms, informada al DAW. Mover Lookahead no cambia la compensación.
- Limita picos de muestra (sample peak), no true peak. Para entregas a streaming usa Ceiling -1 dB.
- Soft Knee: 3 dB. Detección estéreo enlazada. Funciona en mono y estéreo.
- Mode: solo "Transparent" (al haber un único modo no aparece en la automatización).
- Presets propios: botones guardar/abrir (archivos .ljm).

## Licencia de JUCE
JUCE tiene licencia dual (AGPLv3 o comercial). Revísala antes de distribuir o vender el plugin.
