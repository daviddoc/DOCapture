# Arquitectura de escritorio · 0.33.0

## Inicio y ciclo de vida

El punto de entrada en main.cpp configura la instancia única y las órdenes del proceso. Resident conserva la bandeja y los atajos. El primer acceso al editor ejecuta prepareEditor y construye los widgets. Al cerrar la ventana, Resident conserva el estado editable si se puede usar la bandeja. La salida completa sigue pasando por la confirmación del proyecto.

| Archivo de src | Responsabilidad |
|---|---|
| main.cpp | Arranque, opciones de línea de órdenes, comprobaciones e instancia única |
| resident.h | Bandeja, entrega de órdenes y suspensión del editor |
| editor.h | Declaración y estado de Editor |
| editor.cpp | Construcción de la ventana, conexiones, controles y sincronización |
| editor_tools.cpp | Iconos, herramientas, propiedades, apariencia y diálogos de edición |
| editor_document.cpp | Apertura, confirmación, guardado, recuperación, exportación y copia |
| editor_capture.cpp | Monitores, series, entrega de capturas, Studio y cierre |
| canvas.cpp y effects.cpp | Documento, historial, gestos y composición |
| standby.h y recovery.h | Compresión en memoria y copias persistentes, respectivamente |

## Invariantes de mantenimiento

- Las modificaciones persistentes pasan por commit o load. Cada revisión identifica el contenido de la página en la sesión. Deshacer y rehacer recuperan sus revisiones anteriores. No modificar una marca en silencio y volver a usar la misma revisión para datos diferentes.
- La selección actualiza la fila del inspector incluso cuando no se regeneran las etiquetas. Las etiquetas se invalidan al sustituir el documento. No se almacenan etiquetas provisionales durante un arrastre.
- Standby solo modifica el documento en el hilo de interfaz. El trabajador consulta un contador atómico antes y después de comprimir. Si la sesión cambió, descarta el resultado. La entrega vuelve a comprobar el contador en el hilo de interfaz. Una compresión en curso puede terminar después de reabrir el editor.
- La recuperación automática escribe revisiones independientes. Las copias y los proyectos conservan originales. Para distribuir documentos anonimizados hay que comprobar una imagen exportada.
- El editor de producción se compila en docapture-editor y sus objetos se enlazan con la aplicación y las pruebas que lo utilizan. No incluir archivos .cpp desde una prueba. Las instrucciones históricas de 0.19 se refieren a una organización anterior.

## Cómo verificar

Con las dependencias de Linux indicadas en el flujo de escritorio, ejecutar desde la raíz de las fuentes.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
cmake --build build --target bench-selection
QT_QPA_PLATFORM=offscreen ./build/bench-selection
```

El ensayo opcional mide 100 cambios de selección síncronos con 20, 200 y 1000 pasos numerados. Descarta una tanda inicial y devuelve la mediana de siete. El repintado pendiente se procesa fuera del cronómetro. No fija un umbral de aprobación. Con DOCAPTURE_UI_PREVIEW=1 escribe selection.png en el directorio actual. Comparar máquinas, configuración y carga equivalentes.

La construcción de la ventana sigue siendo extensa. Si se divide, conservar el orden de inicialización de menús, accesos directos y controles y verificar las señales antes de cambiar el comportamiento.

## Recuperación y distribución en 0.33.0

Recovery utiliza un único escritor por documento y conserva la revisión más reciente que llega durante una escritura. Las copias rotan entre tres archivos. Si la plataforma impide sustituir uno de los archivos ya confirmados de esta sesión, se intenta otra posición de la rotación, como máximo una vez por posición. La serialización se reutiliza. No se repite una escritura incompleta. La generación se comprueba antes de confirmar para que un descarte no reactive una copia. Si se agotan las posiciones se mantiene el aviso de fallo.

La prueba recovery-files fuerza una sustitución bloqueada con un lector de Windows o un directorio en Linux. Interrumpe además un proceso antes de confirmar QSaveFile. En Linux recovery-restart comprueba el ciclo de recuperación con el editor, el guardado y la limpieza tras finalizar de forma abrupta el proceso escritor.

Portable centraliza configuración, migración y rutas relativas. El proceso de distribución conserva por separado el binario de Linux y el ZIP de Windows. packaging/combined.py exige archivos de la versión indicada en CMake, valida manifiestos y combina los paquetes con portable.ini y la guía de uso. La tarea combined usa ambos artefactos de la misma ejecución. Para reproducirla con los dos artefactos de Actions ya extraídos se necesita Python 3.11 o posterior.

```bash
python3 packaging/combined.py linux windows dist
(cd dist && sha256sum -c SHA256SUMS-combined.txt)
```

El ejecutable Linux usa las bibliotecas de Qt del sistema. Qt PDF se utiliza en la vista y validación de documentos, Multimedia en Studio y las capturas, Network en las descargas y la instancia única, DBus en los portales, X11 y XFixes en la ruta nativa. Los motores externos se ejecutan bajo demanda. La distribución Windows incluye los complementos de Qt, las dependencias transitivas detectadas por objdump, OCR y herramientas PDF.

Desde 0.33.2 el punto de entrada habilita el perfil portable automáticamente en carpetas escribibles y los paquetes ya no incluyen el marcador. Los programas auxiliares de prueba mantienen la configuración aislada. El buscador Commands::open separa los campos en tres columnas de un QTreeWidget. La misma función conserva la puntuación y los recientes.
