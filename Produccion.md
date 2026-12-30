# Ruta a producción — JA M4-EQ

## 0.2.0 | Beta

- Selector de presets integrado B3 y LED mejorados.
- Banco original, gestión local de usuario y favoritos.
- Mantener compatibilidad de estado e identificadores con 0.1.2.
- Verificar que GitHub Actions compila Windows x64 y que el artefacto escanea correctamente en FL Studio.

## Próximo hito | Fidelidad sonora — obligatorio antes de prometer emulación fiel

El motor implementa curvas matemáticas de referencia y una suma paralela, pero no se dispone de mediciones del circuito físico ni de las curvas del software de Antelope. No es válido afirmar identidad sonora con esos productos.
- Medir hardware de referencia en condiciones seguras y documentadas: convertidores, niveles de línea, ganancia neutra, curva de magnitud y fase, bandas a posiciones intermedias y extremas, interacción y respuesta impulsional.
- Medir respuesta según nivel, distorsión armónica e intermodulación, ruido y headroom; solo incorporar rasgos demostrados y audibles. No añadir saturación genérica por marketing.
- Comparar modo Smooth a volumen igualado, incluido material de voz, platos, bajo, instrumentos y mezcla. Si se dispone de una copia autorizada de Antelope, usarla como referencia de escucha/medición, sin copiar código ni activos.
- Ajustar y versionar el DSP contra las mediciones, reportar desvíos por frecuencia y posición, evitar regresiones. Conservar estado de los proyectos anteriores.

## Siguiente hito | Release candidate

- Validación en Windows: FL Studio y al menos otro host VST3 (por ejemplo Reaper).
- Probar 44,1 / 48 / 88,2 / 96 / 176,4 / 192 kHz, mono/estéreo, tamaños de bloque variables, automatización, bypass, recuperación de sesiones, varias instancias, reapertura del editor, escalado y DPI, cambio de presets y favoritos, exportación y render offline.
- Ejecutar un validador VST3 y pruebas prolongadas de estabilidad, carga de CPU, memoria, ausencia de clics durante automatización, valores no finitos, y señales de gran amplitud. Asegurar que los LEDs reflejen el nivel de salida real.
- Verificar persistencia de presets/favoritos al reiniciar el host y en varias instancias. Probar nombres inválidos, permisos de carpeta, archivo de presets corrupto y acceso desde procesos distintos. Para el lanzamiento, incorporar importación/exportación y respaldo si se requiere.
- Revisar ergonomía al tamaño de apertura real y el contraste a diferentes DPI. Documentar con precisión escalas, comportamiento y control Output (actualmente desde el título). Revisar símbolos y etiquetas que no reflejan la forma matemática exacta.
- Decidir si añadir lectura numérica permanente de Output, Undo/Redo y A/B; no son requisitos bloqueantes. Priorizar audio y estabilidad sobre la vista giratoria/circuitos, que sería una presentación visual opcional.

## 1.0.0 | Lanzamiento

- Auditar las licencias de los componentes, imagen y tipografías; documentar autoría, atribuciones y permisos. Consultar marca JA M4-EQ y evitar afirmar afiliación con otros fabricantes.
- JUCE 8.0.6: revisar los términos específicos de la licencia JUCE aplicable al uso comercial. El SDK VST3 incluido en esta versión declara licencia Steinberg VST3 o GPLv3; revisar los términos de esa versión o migrar a una versión bajo licencia MIT y revalidar. No asumir que los términos de SDK 3.8 se aplican retroactivamente. Véase https://juce.com/legal/juce-8-licence/ y https://github.com/steinbergmedia/vst3sdk (verificar la licencia de la versión usada).
- Empaquetar instalador Windows x64 con desinstalación limpia, actualización y preservación de presets. Considerar firma de código del instalador y del binario para disminuir alertas de Windows.
- Revisar términos de distribución, protección de datos si hubiera telemetría, licencia de usuario, política de soporte y sistema de activación (opcional, no imponerlo sin decidirlo).
- Finalizar manual de usuario, lista de compatibilidad, página de producto, muestras A/B originales/propias, versión demo y sistema de venta y soporte.
- Autorizar comercialización solo tras completar los controles críticos y aprobar la beta en el DAW real. No atribuir identidad sonora a otros productos sin evidencia.
