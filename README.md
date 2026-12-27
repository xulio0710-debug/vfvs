# VFCS v1.0.0 by Prod Gebe  (estado: Milestone 02)

## Compilar en Windows
Requisitos: Visual Studio 2022 (Desarrollo para escritorio con C++), CMake 3.22+, Git.

    cmake -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release
    build\Release\VFCSTests.exe

Copia `build\VFCS_artefacts\Release\VST3\VFCS.vst3` a `C:\Program Files\Common Files\VST3\`
y en FL Studio usa Options > Manage plugins > Find installed plugins.

Sin Visual Studio: sube todo a un repositorio de GitHub (incluida la carpeta .github),
abre Actions y descarga el artefacto VFCS-VST3-Windows-x64.

## Uso
CAPTURE, reproduce la voz, STOP, selecciona en la onda, PREVIEW y DRAG TO DAW (clic: guardar como).
Engranaje: presets, duracion de captura, formato WAV, oversampling y tamano.
Los WAV quedan en Documentos/VFCS/Exports; no los borres si FL los esta usando.

## DSP
Orden: Stutter, Tape Stop (frena al final de la seleccion), Distortion, Phone, Modulation,
Backverb (reverb invertida antes de la frase). Los efectos se aplican a la seleccion, no al audio en directo.

## Pendiente de verificar
Prueba en FL Studio (carga, automatizacion, arrastre) e instalador en Windows.
