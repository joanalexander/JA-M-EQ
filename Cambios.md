# JA M4-EQ 0.1.2

Para actualizar el repositorio existente, sube el contenido del ZIP de actualización a la raíz de la rama main y confirma con Commit changes. Conserva .github/workflows/windows.yml y el resto de archivos. La acción y el ZIP de Windows conservan sus nombres originales. El paquete VST3 interno se llama JA M4-EQ.vst3.

El identificador VST3 y el estado de parámetros se mantienen. Cierra FL Studio, guarda el VST3 anterior fuera de las rutas de plugins y coloca la nueva carpeta completa en su lugar. Evita que el escáner encuentre ambas versiones al mismo tiempo. Vuelve a escanear y comprueba el nombre en una instancia nueva. El mezclador puede conservar su propio alias.

## Medición de Smooth

Resultados en Smooth_AB.csv. La prueba Smoke.cpp usa el procesador de JUCE, entrada senoidal a −40 dBFS y RMS relativo de la segunda mitad de cada segundo. Se prueba cada frecuencia con Smooth apagado y encendido, sin cambios de nivel adicionales. El ajuste aproximado de la captura es SUB −2,7, 40 Hz, 160 Hz, 650 Hz y 2,5 kHz a −5, selector Air en 2,5 kHz, Air Gain en 10, salida en 0 dB y EQ IN encendido.

Smooth modifica el realce de Air y de la banda de 2,5 kHz. Es estático. No detecta sibilancias ni limita picos. Con Air Gain en cero y sin realce de 2,5 kHz no habrá diferencia. Se conserva el algoritmo de la versión anterior. Para comparar, empieza con el volumen de escucha bajo, la salida sin saturación y ajusta la ganancia antes del plugin si PEAK se enciende.
