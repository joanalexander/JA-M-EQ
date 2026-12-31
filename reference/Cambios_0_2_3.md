# JA M4-EQ 0.2.3

Lectura activa con fondo azul oscuro translúcido, bordes difuminados y ancho ajustado al valor. Se conservan las posiciones del editor, el DSP y el banco de presets.

# JA M4-EQ 0.2.2

Ajuste visual. Visor de presets de 102 unidades de alto en lugar de 86, mismo ancho. Tornillos con ángulos pseudoaleatorios estables y mayor separación del visor. Metal azul ligeramente más claro y valores alejados de las escalas. Mismo tamaño de perillas, parámetros, presets y DSP. Compila el ZIP completo en modo Release x64.

# JA M4-EQ 0.2.1

Compilación local con JA Beats VST Builder. Añade el ZIP completo y pulsa Compilar VST3. Visor 6,3 % más ancho, perillas menos abombadas, esquinas de interruptores ajustadas y lectura local de las siete perillas. Se conservan DSP, parámetros, presets e identificadores de la versión 0.2.0.

# JA M4-EQ 0.2.0 — Beta de preproducción

- Selector B3 de altura intermedia, cristal oscuro integrado, borde fino, categoría y flechas discretas. Estrella únicamente en el navegador.
- Título único JA M4-EQ al pie; conserva el ajuste de salida.
- Iluminación de LED tipo lente convexa, señal de intensidad gradual, indicador de pico con retención y botones iluminados.
- 25 presets originales, incluido Init; categorías, favoritos persistentes, presets del usuario, guardar, renombrar y eliminar con confirmación.
- Engine.h sin modificaciones; conserva la respuesta, el modelo Smooth, el identificador VST3 y los diez IDs de parámetros de 0.1.2.
- Añadida validación de presets; checkEQ compila también verifyEQ y checkPresets para que el workflow existente ejecute los tres tests sin modificación.

## Actualizar

Extrae el ZIP de actualización y carga todos los archivos visibles en la raíz de la rama main del repositorio existente. Conserva .github/workflows/windows.yml. Confirma con Commit changes. Sigue el flujo JA M-EQ Windows en Actions y descarga el artefacto JA-M-EQ-Windows-x64 cuando termine correctamente. El módulo se llama JA M4-EQ.vst3.

Cierra FL Studio, guarda el VST3 anterior fuera de las rutas de plugins y coloca el nuevo módulo completo en su lugar. Evita duplicados. Reescanea y prueba un proyecto anterior, además de una instancia nueva.

## Qué no cambia

Smooth es una modificación estática del realce de Air y 2,5 kHz; no es un de-esser, limitador ni un modelo medido del producto de Antelope. El DSP sigue usando las curvas analíticas y las hipótesis descritas en README.md. Smooth_AB.csv contiene los resultados previos/del motor sin modificaciones.

## Pendientes

Consulta Produccion.md. Esta versión no es todavía el lanzamiento comercial.
