# DOCapture

Captura y anotación de pantalla para Windows portable y Linux con Qt 6. La versión 0.19.1 permite seleccionar texto sobre una imagen con DOCapture Lens mediante **Ctrl + Mayús + T**. Guarda proyectos en `.docap` y abre también archivos anteriores `.docacap`.

- [Primeros pasos, atajos y configuración de OCR](docs/PRIMEROS-PASOS.md)
- [Plan de desarrollo](docs/PLAN.md)
- [Diseño de DOCapture Studio](docs/STUDIO.md)
- [Compilaciones de escritorio](../../actions/workflows/desktop.yml)

## Paneles, temas y recuperación en 0.19.1

- En **Ver → Tema** elige Oscuro, Claro o Automático. Oscuro sigue siendo el predeterminado. Automático utiliza el esquema que comunica Qt y mantiene el oscuro si el sistema no indica su preferencia.
- Usa **Ver → Separar herramientas** o **Separar inspector** para colocar los paneles en otra pantalla. Puedes volver a acoplarlos a cualquiera de los lados. **Ver → Restablecer paneles** devuelve la disposición inicial. La posición se guarda al cerrar normalmente.
- En **Ver → Barra superior** y **Barra de herramientas** puedes ocultar botones individualmente. Capturar, sus opciones y Mover permanecen accesibles. Los comandos ocultos mantienen sus atajos y se pueden localizar con **Ctrl + K**.
- **F6** muestra u oculta los paneles. **F7** devuelve el foco al lienzo. **F8** pasa a las propiedades.
- En **Archivo → Recuperación automática** configura el intervalo de 15, 30, 60, 120 o 300 segundos, o desactívala. Cada 30 segundos por defecto, el editor comprueba si hay cambios pendientes y conserva hasta tres copias por sesión en la subcarpeta local recovery. Los cambios posteriores a la última copia pueden perderse. Esta opción no recupera grabaciones de Studio ni revisiones de OCR.
- Las copias editables incluyen los originales, incluso zonas cubiertas. Al guardar, cambiar de documento, desactivar la recuperación o cerrar normalmente se eliminan las copias de la sesión actual. Tras un cierre inesperado, abre una revisión desde el diálogo inicial o desde **Archivo → Recuperar trabajo**. Guarda el resultado con Ctrl + S. Las revisiones aplazadas de otras sesiones se conservan hasta que las recuperes y guardes o las elimines.

## Navegación y perfiles en 0.19.0

- Abre **Ver → Buscar comando** con **Ctrl + K**. Escribe una herramienta o una acción del menú, con o sin tildes. Las flechas recorren la lista. Intro ejecuta el comando, Esc cierra el buscador. Se recuerdan los ocho últimos comandos ejecutados desde el buscador.
- Con el foco en el lienzo usa **Ctrl + rueda** para ampliar alrededor del puntero, **Mayús + rueda** para desplazamiento horizontal y **Espacio + arrastre** para mover la vista sin dibujar. **Ctrl + 0** ajusta el documento y **Ctrl + 1** muestra el tamaño real en píxeles lógicos.
- La flecha a la derecha de cada grupo permite elegir otra herramienta. El botón principal repite la última herramienta elegida. En **Ver → Agrupar herramientas** puedes recuperar la barra completa. Para cambiar el tamaño del inspector, arrastra la división vertical. El menú Ver permite restablecer su ancho.
- Para conservar una configuración abre **Archivo → Perfiles de trabajo → Guardar actual**. Elige un nombre y pulsa **Aplicar perfil** para activarlo. Exportar genera un JSON del perfil seleccionado. Importar permite darle un nombre y revisarlo antes de aplicarlo.
- Se incluyen nombres e iconos de herramientas, agrupación, ancho del inspector, guías, cuadrícula, atajos de letras, grosor inicial, separación de imágenes, retardo, región, cursor, mira, opciones de Lens, ampliación de OCR y formato de exportación. Se excluyen rutas de motores, atajos globales, datos de proyectos y credenciales. El grosor inicial se aplica en el siguiente arranque.

## Estabilización 0.18.1

- Cada guardado se comprueba con el lector antes de reemplazar el archivo. El límite es 256 MiB. Si abres un proyecto anterior de entre 256 y 512 MiB, DOCapture pide confirmación para intentar recuperarlo. Conserva el original y guarda una copia.
- El orden de las imágenes y anotaciones se refleja en la composición. Los proyectos antiguos se importan respetando el orden visual anterior. Cubrir siempre protege el resultado final. El proyecto editable conserva los originales.
- Las flechas usan el mismo trazado para dibujar, seleccionar y recortar. Los pasos invisibles dejan de contar en la lista. Deshacer recupera el estado de guardado y pegar cancela el gesto pendiente.
- Cerrar la revisión OCR permite guardar, descartar o seguir editando. Al cancelar una extracción PDF por lotes, se elimina la carpeta temporal de esa operación.
- La selección recuerda el origen de captura. Studio espera hasta tres segundos a que el codificador acepte los bloques de audio pendientes y avisa si falla.

## Anotaciones y formatos 0.18

- Abre o añade WebP, HEIC y HEIF. DOCapture trabaja con una imagen fija. Para HEIC se necesita libheif con un decodificador HEVC en Linux o las extensiones HEIF y HEVC de Windows. La lectura alternativa de HEIC admite hasta 64 Mpx. No se exporta a HEIC.
- **Exportar…** (Ctrl + Mayús + S) guarda PNG, JPEG con fondo blanco, WebP sin pérdida o un PDF de una página con la composición aplanada. También funciona al guardar una región. La extensión escrita tiene prioridad sobre el filtro. Para un PDF con texto reconocible usa **Texto y OCR → Exportar PDF buscable**.
- Haz doble clic en un texto o bocadillo. Selecciona una parte para cambiar la fuente, el tamaño, la negrita, la cursiva o el subrayado. Sin selección se aplica a todo el texto. Alinea por párrafos y confirma con Ctrl + Intro.
- Con **Mover**, arrastra los puntos amarillos de una flecha curva (uno o dos controles) o de un bocadillo. El menú del botón derecho permite restablecerlos.
- Arrastra desde una zona vacía para seleccionar los objetos incluidos por completo. Las capas ocultas, bloqueadas o agrupadas y las herramientas Cubrir y Lupa se mantienen fuera de la selección múltiple.
- En **Propiedades → Sombra** ajusta el desplazamiento, color, desenfoque y opacidad. **Estilos → Guardar estilo como…** conserva estilos por herramienta en las preferencias locales. El estilo de un texto mixto utiliza el formato del primer fragmento. El proyecto conserva todos los fragmentos.

Se leen proyectos .docap de las versiones internas 1 a 6. Se escribe la versión 5 y se usa la 6 cuando varias capas comparten la misma imagen para evitar repetir los datos. Guarda una copia si necesitas volver a editar el original con una versión anterior.

## Edición conjunta 0.17

1. Con **Mover** (V), selecciona un objeto. Mantén **Ctrl** y haz clic en otros para añadirlos o quitarlos. Usa **Esc** para cancelar la selección.
2. Arrastra para mover, usa las esquinas para escalar y el tirador circular para girar. Con **Mayús**, el giro avanza en pasos de 15°. El tirador cambia de lado si falta espacio en el borde superior.
3. En **Propiedades → Alinear y distribuir** puedes alinear dos objetos o repartir el espacio entre tres o más. Agrupar para mover crea un grupo persistente. Desagrupa en **Capas → Organizar** antes de volver a transformar sus miembros.
4. Las guías ajustan bordes y centros al mover. Mantén **Alt** para ignorarlas o desactívalas en **Archivo → Preferencias → Editor**.

La selección conjunta admite objetos visibles, desbloqueados y sin agrupar que se pueden girar. Quedan fuera Cubrir y Lupa. El escalado respeta los límites de grosor y tamaño de texto. Las guías y los tiradores solo aparecen durante la edición.

En **Propiedades → Estilo favorito** puedes guardar y aplicar un estilo por herramienta compatible. Incluye la variante, el color, el grosor y, según el objeto, el relleno, el trazo y el tamaño de letra del bocadillo. Las flechas admiten punta sólida y los bocadillos pueden llevar la cola arriba o abajo.

**Archivo → Preferencias → Atajos** permite asignar una letra de A a Z a cada herramienta, quitar la asignación o restaurar los valores iniciales. Los atajos de herramienta funcionan con el foco en el lienzo.

## Interfaz 0.16

En **Archivo → Preferencias** puedes probar el tamaño y los nombres de las herramientas, ocultar la cuadrícula, elegir la mira de la lupa y configurar Lens. Para copiar el nombre de un solo icono, activa **Rectángulo** y arrastra alrededor de sus líneas tras el reconocimiento. Con Ctrl puedes sumar otras zonas.

La revisión de texto muestra el original, los cambios y la propuesta en columnas. Por debajo de 960 píxeles de ancho se convierten en pestañas. En el lector de PDF puedes ocultar las miniaturas para ampliar el área de lectura.

Prueba el marco degradado antes de aplicarlo, compara los ajustes de color con el original y reordena las imágenes antes de componerlas.

## Studio 0.15

Cambia de Captura a Studio en la cabecera o pulsa Ctrl + Mayús + R. El editor conserva el proyecto abierto. El cambio cierra la sesión rápida de capturas. También puedes abrir Studio desde la bandeja, el lanzador de Linux o con `--studio`. «Iniciar grabación» y `--record` solicitan la vista previa y el destino antes de iniciar la cuenta atrás. El micrófono, la cámara y el audio del equipo están desactivados al abrir Studio.

1. Elige Pantalla, Cámara y Audio antes de iniciar la vista previa. En Wayland, el sistema muestra las fuentes disponibles. Para cambiar el dispositivo, cierra la vista previa.
2. En Pantalla puedes recortar y aplicar el encuadre. En Cámara, arrastra la imagen del locutor o cambia el tamaño con el tirador inferior derecho. La posición libre se guarda en el perfil.
3. En Salida elige formato, tamaño máximo, FPS y cuenta atrás. Durante la grabación puedes pausar, detener, silenciar la voz, silenciar toda la mezcla y apagar la cámara si estaba seleccionada.
4. Si no activaste Anotar, al iniciar la cuenta atrás Studio se reduce a una barra que puedes minimizar. El escritorio decide si permanece encima. Ampliar recupera el panel. Anotar abre la previsualización con el lápiz activo. Los trazos se hacen en la vista previa. Coloca la barra y el panel fuera del área capturada para evitar incluirlos en el vídeo.
5. Cuando termine la grabación, abre el archivo o vuelve a Captura. Los dispositivos deben elegirse al entrar de nuevo.

## Lens 0.14

Una vez reconocido el texto, selecciona **Rectángulo** y arrastra desde cualquier punto de la imagen. Se incluyen las palabras cuyo centro está dentro de la zona. La vista previa muestra el texto que se copiará. Las marcas naranjas señalan palabras con baja confianza.

Para iconos o columnas, dibuja un rectángulo por etiqueta. Mantén **Ctrl** al arrastrar para añadir zonas sin duplicar palabras. Se copian en el orden de selección. **Unir líneas de cada zona** deja una etiqueta por línea. Desmarca esta opción para conservar los saltos de línea de cada bloque. **Limpiar** permite empezar de nuevo sin repetir el reconocimiento.

Para documentos, selecciona **Texto** y arrastra de una palabra a otra. Un doble clic selecciona la línea. **Mayús + arrastrar** permite delimitar una zona temporalmente. **Todo** usa el orden de lectura original del OCR. Lens recuerda el modo y la opción de unir líneas, sin guardar las zonas marcadas.

## Editor y captura 0.13

La flecha junto a Capturar permite elegir «Todas las pantallas». Una región puede empezar en un monitor y acabar en otro. Ctrl+A selecciona todo. Con un escritorio de geometría desconocida, la selección se hace sobre una vista conjunta. Se conservan las preferencias explícitas de monitor en Wayland. El portal puede requerir autorización.

En el editor, F6 oculta los laterales. En Archivo > Preferencias puedes mostrar los nombres de las herramientas. El menú Texto y OCR agrupa Lens y las funciones de PDF. La versión 0.13 usaba el formato interno 4 de .docap. Para conservar un original anterior, guarda una copia con otro nombre.

| Herramienta | Controles |
| --- | --- |
| Mover | Esquinas para redimensionar, tirador superior para girar, Mayús para intervalos de 15 grados. Flechas para desplazar 1 píxel o 10 con Mayús. |
| Recortar | Libre, cuadrado, 16:9 o 4:3. |
| Flecha | Extremos, seis trazados, color, grosor y rotación. |
| Rectángulo | Trazo, relleno con transparencia, esquinas y sombra. |
| Elipse | Trazo y relleno independientes. |
| Paso | Símbolo, numeración, color y tamaño. |
| Texto | Varias líneas, marco, negrita, normal o cursiva. |
| Lápiz | Color, grosor, escala y giro del dibujo. |
| Cubrir | Rectángulo negro opaco. Comparte la exportación plana, el proyecto conserva el original. |
| Resaltar | Color, tamaño del área, giro y opacidad de capa. |
| Bocadillo | Ajuste del marco por las esquinas, texto multilínea, tamaño de letra independiente del borde, relleno y tres posiciones de cola incluida la opción sin cola. |
| Pixelar | Bloques de tamaño regulable y máscara rectangular o elíptica. |
| Desenfocar | Intensidad y máscara rectangular o elíptica. |
| Foco | Ventanas rectangulares o elípticas, combinables. |
| Lupa | Posición de origen y destino, tamaño y aumento de 2 a 5 veces. |

## Capturas en Linux

Ya no hace falta Spectacle. En X11 se captura directamente con Qt y XFixes. En Wayland, el modo automático utiliza la interfaz de KWin si está disponible y autorizada. En otros escritorios utiliza Screenshot del portal XDG. La petición estándar de escritorio puede incluir todos los monitores y solicitar permiso. Selecciona «Selector del sistema» para pedir el diálogo interactivo. En Plasma el modo de monitor específico evita sustituir un monitor por todo el escritorio si KWin rechaza la petición. El paquete DEB instala la entrada de escritorio que declara la interfaz de KWin. La AppImage puede depender del portal.

Con «Sesión rápida», al capturar por primera vez elige una fuente en el selector de pantalla del sistema. Se mantiene la transmisión mediante Qt Multimedia y PipeWire para las siguientes capturas. No se guarda vídeo. Usa «Detener sesión rápida» en el editor o en la bandeja. La sesión termina al cambiar de modo, cerrar la aplicación o pasar 15 minutos sin capturar. La fuente y el permiso no se guardan en la configuración de DOCapture. Los permisos, el cursor y las fuentes disponibles dependen del escritorio. Studio conserva su propia sesión.

En el selector de región, X alterna entre cruz, cuadrado y los dos juntos. M muestra u oculta la lupa. La última mira elegida se guarda al salir de la selección y se puede modificar en Preferencias.

## Editor 0.9

La interfaz utiliza la paleta azul Midnight de DOCA Voice. En Capas puedes renombrar, ocultar, bloquear y regular la opacidad. Las coberturas permanecen visibles y opacas. Los focos comparten la intensidad del fondo. Organizar (Ctrl + Mayús + G) permite alinear, igualar espacios o agrupar para mover. Desagrupa antes de alinear. Marco añade un margen degradado sin alterar la captura. Las flechas admiten curva y codo.

Los proyectos .docap v3 conservan las propiedades de las capas y el marco. Se pueden abrir los documentos v1 y v2. Conserva una copia al trabajar con versiones anteriores. El proyecto contiene la imagen original y las capas ocultas. Si necesitas ocultar información, utiliza Cubrir y comparte exclusivamente el PNG tras revisarlo.

## Herramientas de tutoriales

Activa **Anotar** antes de la vista previa para mantener el panel abierto. Selecciona una ventana o coloca Studio fuera de la captura. Mueve el ratón en la vista previa para el halo y la lupa. Activa Lápiz para dibujar. La pizarra cubre también la cámara y conserva sus propios trazos. Los rótulos se escriben en el campo de atajos y se muestran con Intro durante 2,5 s. Se graban en el vídeo. No se registra el teclado global. En Windows y X11, al capturar un monitor completo sin Anotar, el halo, la lupa y los pulsos de clic siguen al puntero del monitor. Los clics muy rápidos pueden no detectarse.

Los tres perfiles guardan ajustes de formato, volumen y efectos en studio.ini. Revisa las fuentes al cargar. La reducción de ruido atenúa el micrófono durante silencios. La atenuación del equipo al hablar reduce su nivel hasta el 25 %. Ambos ajustes afectan solo a la mezcla. Las pistas independientes sí reflejan los controles de volumen y silencio.

## Prueba rápida

Pulsa **Ctrl + Mayús + R** para abrir Studio. Elige una fuente y activa el micrófono, el sonido del equipo o ambos. Puedes integrar la cámara, guardar pistas WAV independientes o grabar solo audio. Comprueba la vista previa antes de grabar. Consulta las [instrucciones de Studio](docs/PRIMEROS-PASOS.md) para recortar una zona y guardar el vídeo.

Usa `DOCapture --ocr` para seleccionar una región y copiar el texto con Intro. En el visor PDF puedes seleccionar texto digital o exportar una copia buscable de las páginas escaneadas. La exportación aplica OCR a imágenes de las páginas y no conserva los elementos interactivos.

Abre un PDF con **Ctrl + Mayús + O**, arrastra sobre una ilustración y pulsa **Enviar al editor**. Añade flechas y pasos numerados. Guarda el proyecto en formato editable `.docap` o exporta la composición como PNG.

El visor y la extracción de texto digital funcionan con Qt PDF. El reconocimiento local necesita Tesseract y los idiomas que quieras usar. Para conservar las columnas o extraer las imágenes incrustadas instala Poppler. El documento original permanece intacto.

## Compilación local en Linux

Con un compilador C++20, CMake 3.21 o posterior, Ninja, Qt 6.8 o posterior y las dependencias de escritorio disponibles en Debian 13 puedes ejecutar lo siguiente.

```bash
sudo apt install build-essential cmake ninja-build qt6-base-dev qt6-multimedia-dev qt6-pdf-dev qt6-qpa-plugins qt6-image-formats-plugins libheif-dev libxfixes-dev libx11-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
./build/DOCapture
```

En Windows se distribuye únicamente el ZIP portable de GitHub Actions. El flujo de compilación incluye una prueba de arranque con las bibliotecas de la carpeta portable.

En Linux, instala `pulseaudio-utils` para capturar la salida de sonido. Están pendientes la edición multipista dentro de Studio y la versión de Android.
