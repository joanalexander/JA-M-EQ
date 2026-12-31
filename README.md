# JA M4-EQ 0.3.0 Beta · Circuit Lab

Código fuente completo para generar el VST3 de Windows x64. JUCE 8.0.6 y CMake 3.22 o superior.
JUCE 8.0.6 está incluido como archivo comprimido original. CMake comprueba el SHA-256 y lo extrae durante la configuración. Deja JUCE-8.0.6.tar.gz junto a CMakeLists.txt sin descomprimirlo. Si falta, CMake intentará descargarlo. La herramienta de compilación y Visual Studio con el SDK de Windows deben estar instalados.

## Compilar

1. Añade el RAR en JA Beats VST Builder si tu versión acepta RAR. Para versiones que solo aceptan ZIP, extrae el RAR y comprime en ZIP el contenido de la carpeta que contiene CMakeLists.txt. Conserva los nombres.
2. Elige Release x64. Para un i5 con 16 GB, empieza con dos tareas.
3. Conserva una copia del VST3 anterior fuera de las carpetas que escanea la DAW. Cierra la DAW antes de sustituir el módulo completo. Prueba una copia de un proyecto anterior antes de sobrescribirlo.

GitHub Actions incluye el flujo .github/workflows/windows.yml. Si tu repositorio ya tiene un flujo que compila checkEQ y JAMEQ_VST3 puedes conservarlo. Windows.txt contiene una copia del nuevo flujo. La compilación local no requiere subirlo.

Como alternativa, desde la carpeta del proyecto con Visual Studio 2022 y el componente de desarrollo de escritorio con C++ instalados, ejecuta Compilar_Windows.cmd. Para una carpeta JUCE local puedes definir la variable de entorno JA_JUCE_SOURCE con la ruta que contiene el archivo CMakeLists.txt de JUCE 8.0.6.

## Primer uso

El frontal abre al 50 % (180 × 540). Pulsa el botón BLUE 50% o usa el botón derecho para cambiar a Black o ampliar. Las preferencias se guardan en la carpeta de datos del usuario, en JA Beats/JA M4-EQ/Interface.xml. La altura se limita al área disponible al abrir. Los parámetros se guardan con la sesión y los presets de usuario en Presets.xml. Haz copia de ese archivo antes de actualizar o volver a una versión anterior.

Pulsa CIRCUIT LAB. También puedes arrastrar horizontalmente más de 55 píxeles sobre un área sin controles. El giro se representa por proyección animada en cuatro vistas. La cara posterior y el chasis son decorativos. Escape regresa al frontal.

En COLOR activa ANALOG, selecciona 2x y sube DRIVE desde 0 hasta 6 dB. Empieza con MIX a 50 % y compara apagando ANALOG. Usa un volumen cómodo y deja margen en el canal de salida. Los trimmers se arrastran verticalmente. Shift permite ajustes finos, la rueda avanza por pasos y el doble clic restablece un control continuo. A/B y Undo/Redo funcionan mientras el editor está abierto.

- ANALOG activa saturación, armónicos, bias, tolerancia, mezcla, ruido y recorte suave. El ruido tiene interruptor y nivel independientes. Oversampling actúa en la etapa no lineal. 8x requiere más CPU.
- Headroom y Calibration fijan el umbral de saturación. Harmonics y Bias modifican la asimetría. Tolerance varía el umbral entre canales. Soft Clip suaviza la señal saturada por encima de 0,8. No garantiza un techo de salida.
- SMOOTH funciona incluso con ANALOG apagado. Su intensidad reduce el realce de AIR y de presencia. Con esos realces en cero es normal no escuchar cambios.
- SIGNAL incluye atenuación de entrada, ajuste de salida, AIR BYPASS, AIR 15, filtros de paso alto y bajo, Auto Gain, Stereo/Mid/Side, Width y Mono Maker. Los tres filtros se apagan al ajustar a cero. Auto Gain estima la compensación de la curva EQ en 16 frecuencias y la limita a ±6 dB. No mide LUFS.
- FREQUENCIES cambia el banco de 10/40/160/650/2500 Hz a 15/60/220/800/3200 Hz. Q cambia las cuatro campanas. Mid o Side afecta a la ecualización, los demás procesos son globales.
- AIR 15 es un parámetro adicional para mantener la automatización de las seis posiciones anteriores. Al automatizar desde la DAW desactiva AIR 15 para volver a la frecuencia base.
- EQ IN apaga o activa todo el procesamiento con transición suavizada. El plugin comunica 16 muestras de latencia fija al host, incluso en bypass, para alinear los modos de sobremuestreo. A 48 kHz son 0,33 ms.

## Validación

El archivo Pruebas.txt recoge los resultados del DSP independiente. Para repetirlos usa CMake con -DTEST_ONLY=ON y ejecuta CTest. La opción -DEDITOR_CHECK=ON agrega un test de editor JUCE para un entorno con escritorio. En esta entrega faltan la compilación Windows del VST3, la inspección visual del editor y la prueba en una DAW real. Los documentos de reference corresponden a la versión anterior.

Es una aproximación propia mediante filtros en paralelo y una etapa no lineal. La placa es una ilustración del concepto. No se ha medido una unidad física de referencia. Antes de publicar, comprueba la respuesta y nivel con material real, la automatización, la compatibilidad de proyectos, las licencias y la distribución.
