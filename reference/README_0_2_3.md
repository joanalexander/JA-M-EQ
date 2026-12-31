# JA M4-EQ 0.2.3 — Beta de preproducción

VST3 mono y estéreo. Diseño vertical original de JA Beats con selector B3 integrado, título inferior y biblioteca propia. Las capturas B3_Vocal.png y B3_Browser.png proceden del editor JUCE a 362 × 1086. El editor abre a 264 × 792 y permite cambiar el tamaño.

## Compilar para FL Studio en Windows x64

1. Extrae el ZIP. Para actualizar el repositorio existente, sube los archivos visibles a la raíz de main y conserva la carpeta .github. Para un repositorio nuevo, usa el ZIP completo. No borres el repositorio ni los proyectos de FL Studio.
2. Si usas GitHub Desktop, copia todo el contenido extraído a la raíz del repositorio, incluida la carpeta .github. Haz Commit y Push.
3. Si usas el navegador, entra en Add file → Upload files, sube los archivos visibles extraídos y confirma con Commit changes. Comprueba si aparece .github/workflows/windows.yml. Si falta, usa Add file → Create new file y escribe exactamente `.github/workflows/windows.yml`. Pega todo el contenido de Windows.txt y confirma con Commit changes. Windows.txt es una copia de respaldo.
4. Abre Actions → JA M-EQ Windows. El flujo se inicia con cada push y también permite Run workflow. Ejecuta las pruebas del motor, compila VST3 con Visual Studio 2022 y prepara el artefacto JA-M-EQ-Windows-x64.
5. Descarga y extrae ese artefacto. Copia la carpeta completa JA M4-EQ.vst3 en `C:\Program Files\Common Files\VST3`. Conserva su estructura interna. En FL Studio abre Options → Manage plugins → Find installed plugins. Carga JA M4-EQ como efecto de mezclador.
6. Comienza con monitores a bajo volumen. Air y las otras bandas se suman y pueden sobrepasar 0 dBFS. Baja Output antes de aplicar realces fuertes.

## Uso

- Selector B3: pulsa el nombre para abrir/cerrar el menú, o las flechas laterales para cambiar de preset. Los favoritos solo aparecen dentro del menú. Selecciona ALL, VOX, INST, DRM, BASS, BUS, FAV o USER; desplázate con la rueda, las flechas del teclado o +/−.
- Guarda tus ajustes con Save as y un nombre único; Rename y Delete operan sobre un preset de usuario seleccionado. Delete pide confirmación. Las estrellas y presets propios se guardan en un archivo XML por usuario bajo JA Beats/JA M4-EQ en la ruta de datos de aplicación del sistema (AppData/Roaming en Windows). Haz una copia de este XML antes de reinstalar el sistema. Los estados de audio se guardan independientemente dentro de los proyectos del DAW. Si dos presets tienen valores idénticos, al reabrir puede aparecer otro nombre equivalente.
- Los 25 presets (incluido Init) son propios de JA Beats, creados para usos comunes. No se afirma que correspondan a parámetros de UAD/Plugin Alliance. La selección aplica los diez parámetros, incluido Output, Smooth y EQ IN. Ajusta el nivel de salida para cada señal.

- Arrastra verticalmente, usa la rueda o haz doble clic para restablecer. Mantén Shift desde el inicio del arrastre para ajuste fino.
- El nombre JA M4-EQ al pie funciona como control de salida de −12 a +12 dB. Al pasar sobre una perilla o arrastrarla se muestra su posición debajo, sobre un fondo oscuro difuminado. AIR FREQ muestra la frecuencia. OUT aparece sobre el título, a la izquierda. Doble clic restablece la salida.
- EQ IN conmuta entre señal procesada y directa. Smooth reduce un 18 % el realce nominal en dB de Air y un 8 % el realce de 2,5 kHz. Puede afectar levemente otras frecuencias por la suma en paralelo. Es una opción de JA Beats sin calibración de Antelope.
- El indicador SIGNAL detecta picos de salida desde −40 dBFS con intensidad gradual y PEAK a partir de 0 dBFS con retención visual de aproximadamente 0,5 s. Son referencias digitales. El plugin no limita la salida.
- Primer ensayo de escucha sobre una voz con agudos suaves. Prueba Air en 10 kHz, ganancia 2 y las cinco bandas a cero. Iguala el volumen con Output antes de comparar Smooth o bypass.

## Modelo y límites

El manual de referencia se encuentra en https://maag.audio/user_manual/Maag_EQ4_500_User_Manual.pdf . Consulta también https://maag.audio/eq4500/ . Se tomó como guía la sección técnica de rangos y el comportamiento interactivo. El proyecto es independiente.

Engine.h suma en paralelo la señal directa y residuos filtrados con estados de doble precisión. Para 10, 40, 160 y 650 Hz usa cuatro filtros de banda de pico unitario, ponderados por G−1. La Q inicial es 0,68 en SUB y 0,73 en las tres siguientes. Para una posición x de −5 a +5, el modelo de ganancia en dB usa 0,9x al recortar y 1,5x + 0,3x² al realzar. Estos valores de Q y la ley intermedia son hipótesis de trabajo. El objetivo nominal va de −4,5 a +15 dB.

El estante de 2,5 kHz y los de Air usan un polo fijo por frecuencia. La magnitud cuadrática analógica de referencia es 1 + (G²−1)f²/(f²+fc²). Un ajuste digital a dos frecuencias aproxima esa curva y conserva la contribución audible de Air en 40 kHz incluso a 44,1 kHz. El selector 40 kHz designa la curva analógica de referencia, no una señal digital a 40 kHz en esas sesiones. Air ofrece OFF y 2,5 / 5 / 10 / 20 / 40 kHz con objetivo nominal de hasta +20 dB. Las ramas permanecen activas y los pesos cambian gradualmente durante 20 ms. Se leen parámetros por bloque. Sin búfer de anticipación ni latencia declarada.

La suma simula la interacción entre bandas. No se ha medido el aumento global de nivel propio del equipo, la fase real, la tolerancia de componentes, la respuesta a diferentes niveles ni la distorsión. No se añadió saturación arbitraria. Los símbolos impresos de SUB y 2,5 kHz se conservaron de la referencia visual. El procesamiento real de SUB es de campana y el de 2,5 kHz es de estante. La escala del panel representa posiciones.

## Validación y calibración

- Probado en Linux x86-64 con JUCE 8.0.6, CMake 3.31.6 y GCC. Se compiló el módulo VST3 y se generó su manifiesto. Las pruebas del editor se hacen contra el código compartido JUCE. La compilación de Windows de esta nueva versión, el escaneo, la prueba de reemplazo de la versión previa y la automatización desde FL Studio están pendientes.
- test.cpp mide impulsos y comprueba los extremos de las campanas, Air OFF, Smooth y aislamiento. measurements.csv recoge los resultados para Air 40 kHz en posición 5, medidos a 10 kHz.
- verify.cpp comprueba 990 combinaciones de magnitud para los estantes Air, además de automatización en bloques de tamaño variable y bypass. Air.csv incluye fase digital y error de magnitud respecto de la fórmula, sin mediciones físicas. La mayor desviación absoluta de esta cuadrícula fue 0,309 dB redondeando hacia arriba.
- Smoke.cpp procesa audio, guarda y recupera parámetros, abre varias veces el editor, prueba las acciones del navegador de presets contra un archivo temporal aislado y exporta capturas. Para repetir localmente usa CMake con la opción EDITOR_CHECK.
- TestPresets.cpp verifica los 25 presets en seis frecuencias de muestreo. Preset_Responses.csv recoge la respuesta matemática (no mediciones del hardware).
- Abre Calibrar.html en un navegador actual para generar un WAV de prueba de 31 segundos y comparar tres capturas. Se comprobó la generación y extracción de magnitudes en JavaScript. Falta validar la importación con grabaciones reales. Empieza por las cinco frecuencias de Air con ganancia 5 y las demás bandas a cero. Después mide cada banda a −5, −2, +2 y +5. Incluye una toma con todos los controles neutros. Conserva WAV y CSV por ajuste. Para estudiar fase, conserva sincronización de muestras y el retardo de la ruta de conversión. La herramienta HTML solo compara magnitudes.

## Compilación local opcional

Con las dependencias de JUCE del sistema y acceso a Internet para descargar JUCE, ejecuta desde la raíz del proyecto

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DEDITOR_CHECK=ON
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

Para probar exclusivamente el motor sin descargar JUCE usa -DTEST_ONLY=ON en una carpeta de compilación nueva.
