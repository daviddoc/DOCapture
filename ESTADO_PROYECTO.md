# DOCapture · Estado del proyecto

## Escritorio 0.39.0 en desarrollo · Captura y OCR
Base desktop/0.38.0. Sin integración en main ni publicación. Se retiran PDF, Poppler y preparación de documentos. OCR conserva selección, tablas, idiomas y revisión. Studio y Android quedan fuera de esta fase.
En Linux se añade acceso a DOCFiles mediante el portal XDG para Capturar, OCR y perfiles. Prueba aislada con dbus-run-session. Pendiente validación visual en Plasma Wayland.
Pruebas del commit 68f3b39aab200eebbaac2400fefc65ee0b058480 en [Actions 90](https://github.com/daviddoc/DOCapture/actions/runs/53349328901). Linux 20/20 y Windows 13/13. OCR comprobado en ambos sistemas y ZIP combinado validado. RSS Linux en MiB, bandeja inicial 34,9, editor vacío 52,6, imagen 4K 84,7 y bandeja tras diez ciclos 80,9. Pendiente el recorte ajustable y los selectores gráficos.


## Escritorio 0.38.0 en desarrollo · SVG nativo
Base 0.37.0 f062937709632ac97afb115aa94e4bfd7a8505d7. Rama desktop/0.38.0, sin integrar ni publicar. SVG como único formato de proyecto en escritorio. No hay migración DOCAP. Se ha cambiado Abrir, Guardar, Guardar como, recientes, bandeja y recuperación. La copia aplanada es PNG. Android sigue pendiente.

Los objetos sencillos se exportan como SVG editable. Escenas complejas, coberturas y marcas ocultas utilizan recursos PNG en defs, propiedades en metadata y vista renderizada. El editable conserva originales. No distribuir para anonimizar. El lector comprueba la estructura y rechaza cambios no representables. Hay un editor de prueba independiente en tests/preview-svg.cpp y pruebas nativas en tests/native-svg.cpp. La revisión acea63ef74bdfea67ae1f83b6cd58a82282f73d3 superó las 20 pruebas de Linux y las 14 de Windows en [Actions 87](https://github.com/daviddoc/DOCapture/actions/runs/53327675109). Compilados y verificados los paquetes independientes y el combinado. Las pruebas anteriores se adaptaron a SVG y a la copia PNG. En el ensayo local 4K de texto y flecha el SVG pasó de 608600 a 536372 bytes al evitar copiar los píxeles RGB32. El proceso de CI midió 34,8 MiB RSS al iniciar en bandeja, 85,0 MiB con imagen 4K y 81,3 MiB tras diez ciclos. Comparar con 0.37.0 en condiciones idénticas antes de decidir si existe regresión. Pendiente probar Wayland físico, móvil y tablet, revisar la documentación de distribución y comprobar el canal desde 0.37.0 si se autoriza el lanzamiento. No activar publicación desde esta rama.


**Escritorio 0.37.0 · Memoria al volver a la bandeja**

Comparación con 0.36.3. Standby espera 120 ms, identifica filas repetidas y evita comprimir si las ocho muestras resultan poco compresibles. El muestreo es heurístico y puede dejar una imagen en memoria sin comprimir. Sin cambios en .docap ni en Android. Ejecutar bash tests/standby-bench.sh con la ruta del árbol que se quiere medir y check-resident para el editor. Pendiente verificar interacción en equipos físicos.

**Escritorio 0.36.3 · Indicador en Inicio**

La esquina inferior derecha muestra versión, consulta, resultado y progreso. Abre el mismo diálogo que Archivo y la bandeja. La prueba de interfaz verifica posición y ocultación. La transición se ensaya desde 0.36.2. Pendiente validación física en Wayland y Windows. Sin cambios en Android.

**2 de enero de 2027 · Escritorio 0.36.2**

0.36.1 publicada. Se limita la consulta automática tras reiniciar, se protege la confirmación y se reduce el trabajo del indicador de descarga. El flujo mide memoria con check-resident y ensaya el actualizador anterior contra el canal publicado. Pendientes firma independiente y pruebas físicas en Plasma y Windows. Android sin cambios.

**2 de enero de 2027 · Escritorio 0.36.1 · Actualizaciones**

Acerca de y actualizaciones en Archivo y bandeja. Consulta GitHub Releases al iniciar y cada seis horas, desactivable. Instalación con confirmación por plataforma y comprobación de tamaño y SHA-256 de GitHub. Cada sistema actualiza su parte. Pendiente prueba entre publicaciones reales, firma independiente y validación física. No publicar desde una rama de pruebas.

## Escritorio 0.36.0 · Recuperación y privacidad

0.35.0 integrada en main. Archivo → Guardar copia aplanada crea un nuevo .docap de una imagen sin capas anteriores. Guardar editable con Cubrir requiere confirmación. Al guardar una revisión recuperada se retira solo esa copia. Validación de PNG y coordenadas, pruebas de historial y archivos interrumpidos. Revisar originales locales antes de compartir. Sin cambios en Android.

## Escritorio 0.35.0 · Integración del escritorio

0.34.1 integrada en main. Bandeja con Más capturas, --scroll y retorno en segundo plano al copiar, fijar o cancelar. En Wayland se elige el comando por acción. Registro opcional del lanzador Plasma con confirmación. Sin asignación automática de teclas. La espera inicial en bandeja sin retardo para región, escritorio, elemento y repetición baja a 120 ms. Pendiente comprobar permisos y tiempos reales de composición en Plasma y Windows, y escalas mixtas.

## Escritorio 0.34.1 · Navegación y preferencias

Ctrl+, abre Preferencias. Atajos filtra herramientas sin distinguir acentos y avisa de conflictos antes de guardar. F9 devuelve el foco a herramientas. Lens incorpora F6 y zoom por teclado. Studio ofrece Alt+1 a Alt+6. Se conservan las preferencias y el formato de proyecto. Pendientes las pruebas con teclado físico, lectores de pantalla y escalas mixtas.

## Escritorio 0.34.0 · Flujo de captura

0.33.3 integrada en main por avance directo. Inicio con accesos a repetición, desplazamiento y opciones. Bandeja agrupada por tareas. Ctrl+Mayús+N selecciona región con el editor activo. En Wayland se puede copiar el comando de región para crear un atajo del sistema. Aviso visible sobre los PNG originales, indicaciones en Lens, Studio y buscador. Prueba check-interface para geometría y registro del atajo.

Pendiente verificar físicamente Plasma y Windows, revisar el inspector y los diálogos con fuentes grandes, medir memoria y probar grabaciones largas. Android separado. Tutoriales automáticos quedan fuera de esta versión.

## Escritorio 0.33.3

Guías discontinuas antes y después de seleccionar, resaltado de controles y actualización del cursor en varias pantallas. Prueba regionGuides en tests/editor.cpp.

## Escritorio 0.33.2

- Buscador de comandos en tres columnas alineadas y tipografía proporcional. Se conservan búsqueda, selección, filtros y recientes. La comprobación de interfaz valida la ventana de producción.
- Portable automático junto al ejecutable, sin portable.ini. El marcador anterior sigue reconocido. Linux admite --system-profile para mantener un perfil personal y lo usa por defecto en directorios del sistema no escribibles. Los paquetes nuevos no incluyen marcador.
- Próximo trabajo 0.34 de interfaz. Android separado.

## Escritorio 0.33.1

- Paquete portable con lanzador nativo Windows en la raíz y dependencias, motores y datos incluidos en runtime. Linux mantiene su ELF independiente. Configuración y proyectos siguen en la raíz.
- Capturas confirmadas PNG en captures con opción para desactivar el archivo automático de originales. No se archivan importaciones ni cancelaciones. Ver docs/PORTABLE.md.
- Antes de actualizar, copiar config, captures y projects a la nueva carpeta y conservar la anterior. Próxima fase 0.34 de interfaz. Android separado.

## Escritorio 0.33.0

La rama desktop/0.33.0 parte de 0783520 e integra el trabajo de 0.28 a 0.32. La base anterior de main era 9d01a0a. Las solicitudes #2 a #7 se cerraron después de comprobar que sus commits ya pertenecían a main. Para confirmar la integración consulta el historial de main y la última ejecución de DOCapture Desktop. Android continúa separado.

- [Arquitectura](docs/ARQUITECTURA.md) y [paquete compartido](docs/PORTABLE.md). El empaquetado valida ambos artefactos, sus versiones y los archivos internos, sin incluir perfiles de usuario.
- La recuperación evita perder una revisión si un lector bloquea la copia más antigua. Revisar las pruebas recovery-files, recovery-restart, editor, audit-regressions y portable. No se ha establecido que el bloqueo fuera la única causa de los fallos de la ejecución 54.
- Mantener la compatibilidad con .docacap y .docap y las advertencias sobre originales. No hay migración de formato.
- Próximo trabajo propuesto para 0.34, auditoría de interfaz y flujos. Pendientes las pruebas con dos equipos en una misma unidad física, permisos reales de Plasma Wayland, multimonitor y grabaciones prolongadas.

## Escritorio 0.32.0

Rama desktop/0.32.0 sobre 5905e4c de desktop/0.31.0. Main sigue en 0.27.0. Android permanece separado. Revisar la cadena completa antes de integrar.

- [Modo portable](docs/PORTABLE.md) activado por portable.ini. Configuración común y preferencias de plataforma independientes, originales conservados, modelos verificados y recientes relativos. Los paquetes individuales mantienen sus rutas si falta el marcador.
- Ejecutar CTest, incluido portable, en ambos sistemas. Verificar el paquete conjunto cambiando de unidad entre Linux y Windows, el arranque en bandeja, permisos, atajos, perfiles Studio y la recuperación separada. Pendiente validación física en Wayland y Windows.
- No cambia el formato .docap. Mantener el aviso sobre imágenes originales.

## Escritorio 0.31.0

Rama desktop/0.31.0 sobre a70de54 de desktop/0.30.0. La ejecución 52 validó la base en Linux y Windows. Main continúa en 0.27.0. Android se mantiene separado. Consultar Actions, ramas, solicitudes abiertas y archivos recientes antes de continuar.

- Se separaron el arranque, las operaciones de documento, las herramientas y el flujo de captura. Las pruebas usan el editor de producción sin incluir main.cpp. Véase [arquitectura](docs/ARQUITECTURA.md).
- Una selección avisa una sola vez. Las etiquetas de las capas se sincronizan al cambiar la revisión del documento. Los resultados de compresión de sesiones caducadas se descartan en segundo plano.
- Verificar editor-workflow, resident y el resto de CTest en cada integración. Mantener el formato .docap, la carga diferida y las advertencias de privacidad. Antes de la beta, revisar manualmente el portal de Plasma Wayland, multimonitor, cambios de dispositivo en Studio y las dos plataformas de distribución.
- Siguiente fase prevista, consolidar la historia y la distribución de escritorio. Las ramas desde 0.28.0 se encadenan, por lo que hay que comparar la última contra main antes de integrar.

## Escritorio 0.30.0

Rama desktop/0.30.0 sobre 66ad497 de desktop/0.29.0. La ejecución 51 validó la base en Linux y Windows. Main continúa en 0.27.0. Android sigue separado. Antes de integrar, comprobar Actions y las pruebas manuales de la rama más reciente.

- En 0.29.0 se reprodujo una copia de datos descubiertos durante el movimiento de Cubrir, aun cancelándolo después. Se bloquean copia, Lens, OCR, PDF buscable y fijación del lienzo durante un gesto. Las copias anteriores y el historial de gestores de portapapeles pueden seguir conteniendo datos. Los proyectos y recuperaciones conservan originales.
- Se corrigió el caso de tabla con título que impide detectar todas las columnas cuando hay evidencia suficiente en el cuerpo. CSV conserva saltos y tabulaciones. TSV mantiene la estructura de filas y columnas mediante espacios.
- Studio comprueba si siguen disponibles la entrada de voz y la cámara elegidas. Probar también el cambio físico de dispositivos, permisos Wayland y grabaciones prolongadas.
- Nuevas pruebas de arrastre y copia, cierre inesperado de un proceso con recuperación activa, tutorial 4K de 200 objetos y archivo truncado, selección de fuentes ausentes y tablas. La recuperación protege las revisiones ya escritas. No garantiza persistir la edición en curso al finalizar el proceso.

## Escritorio 0.29.0

Rama desktop/0.29.0 sobre abc81da de desktop/0.28.0. La ejecución 50 de GitHub Actions completó Linux, OCR y Windows en 0.28.0. Main sigue en 0.27.0. Android se mantiene separado.

- Inicio con descripciones de captura y avisos visibles. Etiquetas de la barra superior por prioridad y controles más altos. Las ayudas de edición distinguen proyecto y exportación. Ctrl+K omite herramientas de dibujo sin documento.
- Lens copia el fragmento resaltado en la vista previa, o la selección completa si no se ha resaltado nada. Studio aclara la transición entre previsualizar y grabar.
- Probar el portapapeles sin imagen en workflow_probe y los dos modos de copia en lensRectangles. Revisar la ejecución de la rama antes de integrar. Pendiente validación manual con pantalla táctil, Plasma Wayland y Windows físico.

### Punto de partida

Actualizar este archivo en cada versión. Antes de continuar, contrastar ramas, PR, biblioteca y resultados de Actions. La rama desktop/0.28.0 parte de main en 9d01a0a (PR #8 integrada, escritorio 0.27.0). Android 0.13.3 se desarrolla por separado y sus fuentes recientes no se incluyen en esta actualización.

## Escritorio 0.28.0

- El desenfoque y el pixelado podían extender el color de una imagen insertada bajo Cubrir. Cada efecto aplica las coberturas a su área de muestreo. La lupa copia solo el recorte necesario. El archivo editable conserva los originales. Revisar y volver a exportar imágenes afectadas.
- El inspector acoplado se pliega por debajo de 420 píxeles lógicos útiles de lienzo y vuelve cuando quedarían al menos 460. El botón Inspector y F8 permiten control manual. Ver → Ajustar inspector al espacio disponible recupera el automatismo. F6 alterna los paneles.
- En Linux con glibc, tras 100 ms sin cambios en una imagen de 16 MiB o más, el editor devuelve memoria libre si no hay un gesto activo. La primera comprobación 4K de la corrección bajó de 102,8 a 71,2 MiB RSS. El ensayo local de cinco lupas 4K pasó de 73,2 a 51,1 ms de mediana con idéntico PNG.
- Pruebas nuevas en tests/editor.cpp, compactInspector y coveredEffects. En Qt local, los seis casos de efectos con cobertura al principio o al final conservan el fondo negro. A 800 × 600 el lienzo mide 694 píxeles de ancho. Comprobar Actions para Linux y Windows antes de integrar. Falta validar en sesiones físicas de Plasma Wayland y Windows con varios monitores.
- Se mantiene la pausa de nuevas funciones. Priorizar estabilidad y usabilidad antes de 1.0.

## Distribución 0.27.0

- No cambian el editor, la captura, el formato de proyecto ni Android. Cambian la versión de escritorio, el empaquetado y el flujo de compilación.
- Linux mantiene el ELF dinámico. Windows pasa de la receta automática MSVC a MinGW UCRT64. El empaquetador común packaging/windows/portable.py necesita Python 3.11 o posterior y objdump. Crea una carpeta temporal vacía, recorre las importaciones PE, incorpora complementos Qt y motores OCR/PDF, valida los modelos y genera un manifiesto SHA-256. No copia configuraciones del usuario.
- El flujo desktop.yml separa los trabajos Linux, datos de Tesseract y Windows. Está preparado para probar el ZIP extraído con una ruta que contiene espacios y sin MSYS2 en PATH. Los paquetes de MSYS2 pueden cambiar. Conservar packages.txt en cada compilación.
- Comprobación local con GCC y MinGW, reutilizando recursos y archivos generados de Qt. Tras reiniciar el entorno, las pruebas se ejecutaron con Qt 6.10.2. Pasaron 18 ejecuciones en Linux, la validación del ZIP completo, tres pruebas de rechazo de entradas incorrectas y una conversión OCR a PDF en Linux con los modelos extraídos. El ZIP local contiene 146 PE x64. La validación local de YAML y Bash no acredita una ejecución remota.
- Las bibliotecas de ejecución de esta tanda difieren de las históricas. Comparativa RSS en MiB con la misma versión de Qt y el mismo guion de prueba.

| Versión | Inicio | Editor | 4K | Retorno | 10 ciclos |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0.26.1 | 22,0 | 39,8 | 71,2 | 37,0 | 37,4 |
| 0.27.0 | 22,0 | 39,7 | 71,2 | 37,0 | 37,4 |

## Alcance

C++20 y Qt 6.8 o posterior. Binario Linux dinámico x86-64 sin AppImage y Windows x64 portable. Inicio en bandeja, carga diferida y procesamiento local. Entorno prioritario Kubuntu, Plasma y Wayland. Mantener congeladas las funciones nuevas mientras se estabiliza la distribución. Android Java se mantiene separado. Consultar [primeros pasos](docs/PRIMEROS-PASOS.md) y [formato editable](docs/DOCAP.md).

## Correcciones de 0.26.1

- src/main.cpp conserva la serie de desplazamiento hasta confirmar el cambio. Cancelar o fallar el guardado vuelve a la revisión. Cancelar la propia vista previa descarta la serie.
- src/recovery.h guarda la última revisión solicitada durante una escritura, con una sola página en espera. El hilo termina las escrituras sin depender de eventos pendientes de la interfaz. Limpiar invalida la generación completa. Sigue existiendo un intervalo entre la edición y la solicitud de copia.
- src/lenstable.h protege el cierre por botón, Escape y aspa. Cancelar permite volver a editar o exportar. Guardar correctamente en CSV o Markdown desactiva el aviso hasta la siguiente edición.
- El formato .docap y sus copias de recuperación conservan la imagen original. Para difundir material con datos personales, cubrir con relleno opaco, exportar un PNG aplanado y verificarlo antes de compartir. No distribuir el editable.

## Verificación histórica de 0.26.1

Compilación incremental local con GCC y MinGW UCRT64, reutilizando objetos sin cambios de 0.26.0. Linux con Qt offscreen, 18 ejecuciones correctas. El editor superó 64 casos y los dos de pantallas se ejecutaron aparte con sus configuraciones virtuales. Se probó Tesseract en español. La nueva prueba verificaciones/audit_probe.cpp se registra como audit-regressions en CTest. Incluye cancelación y reintento de captura, escrituras seguidas al salir, limpieza y cierre de tablas. El fallo físico de escritura no se simuló.

RSS de una ejecución en MiB, en orden de inicio, editor vacío, imagen 4K, vuelta a bandeja y diez ciclos.

| Versión | Inicio | Editor | 4K | Retorno | 10 ciclos |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0.26.0 | 20,9 | 38,3 | 69,8 | 35,6 | 35,9 |
| 0.26.1 | 21,0 | 38,3 | 69,8 | 35,5 | 35,9 |

Windows portable incluye OCR español e inglés. Verificados 146 archivos PE x64 y 21 396 referencias internas, sin símbolos ausentes entre módulos incluidos. Falta ejecutar en Windows real y probar en Plasma Wayland con varias escalas, permisos de captura y bandeja reales.

## Validación de la integración en la PR #8

El segundo intento de la ejecución 45 pasó Linux, datos de OCR y Windows, incluido el arranque del ZIP extraído con PATH reducido. En la comprobación adicional con Qt 6.10.2, el ELF generado en esa ejecución se cerró al arrancar. Se observaron 49 reubicaciones de copia, incluida QCoreApplication::self. La compilación local con -fPIC no presentaba esas reubicaciones y superó las pruebas. Se aplica -fPIC a los destinos C++ de Linux con GCC o Clang y se comprueba el ELF antes de distribuirlo. No usar el ELF de la ejecución 45.

Para cerrar cada entrega, verificar los artefactos del último commit, las licencias y versiones de las bibliotecas y el comportamiento en Plasma Wayland y Windows físicos. Mantener Android en pausa. La auditoría de interfaz ha identificado riesgos en borradores, correcciones de tablas, exportación PNG y cancelación de recortes en Android.

