# THE MANAGER FACTORY – STUDIO MASTER
VST3 de monitoreo para masterización. El audio pasa sin cambios.

## Compilar en tu PC (Windows 10/11 64 bits)
Requisitos: Visual Studio 2022 (Desarrollo para escritorio con C++), CMake y Git.

    cmake -S . -B build -A x64
    cmake --build build --config Release

Resultado: build/StudioMaster_artefacts/Release/VST3/THE MANAGER FACTORY STUDIO MASTER.vst3
Copia esa carpeta completa a C:\Program Files\Common Files\VST3\

## Compilar sin instalar nada (GitHub Actions)
Sube esta carpeta a un repositorio (incluida .github). En la pestaña Actions, al terminar,
descarga "StudioMaster-Windows64": trae el instalador .exe y el .vst3.

## Notas de medición
- LUFS según ITU-R BS.1770-4; True Peak con sobremuestreo 4x.
- PSR = true peak de los últimos 3 s menos LUFS short term.
- Las referencias tonales y metas de cada preset son puntos de partida, no un estándar del género:
  ajústalas con tus propias referencias (automatizables desde el DAW).
- Pro Tools no carga VST3; requiere formato AAX (SDK y firma de Avid).
- JUCE tiene licencia propia (AGPLv3 o comercial): revísala antes de vender el plugin.
