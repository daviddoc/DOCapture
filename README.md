# DOCapture

**Compartir capturas**. Usa Cubrir y revisa el resultado. Archivo → Guardar copia aplanada genera un .docap nuevo con los píxeles visibles, sin capas anteriores. No sustituye el guardado del proyecto editable ni elimina capturas PNG o revisiones locales. El desenfoque y el mosaico no garantizan la ocultación de datos.

Captura y anotación de pantalla para Windows portable y Linux con Qt 6. La versión 0.33.2 permite seleccionar texto sobre una imagen con DOCapture Lens mediante **Ctrl + Mayús + T**. Guarda proyectos en `.docap` y abre también archivos anteriores `.docacap`.

- [Modo portable compartido para Linux y Windows](docs/PORTABLE.md)
- [Estado técnico, verificaciones y siguiente versión](ESTADO_PROYECTO.md)
- [Primeros pasos, atajos y configuración de OCR](docs/PRIMEROS-PASOS.md)
- [Plan de desarrollo](docs/PLAN.md)
- [Diseño de DOCapture Studio](docs/STUDIO.md)

## Consolidación 0.33.2

La recuperación automática puede utilizar otra copia si un lector impide actualizar la más antigua. Se comprueban los guardados interrumpidos y la reapertura del documento. Consulta el [procedimiento de distribución](docs/ARQUITECTURA.md) para generar el ZIP conjunto sin incluir preferencias personales.

- [Compilaciones de escritorio](../../actions/workflows/desktop.yml)

## Preparar documento 0.26.0

Abre **Imagen → Preparar documento…** para ajustar los cuatro bordes de una hoja, corregir la perspectiva y compensar sombras antes de enviar el resultado a Lens. Puedes comparar el resultado con la foto, exportar una copia o aplicar el cambio y deshacerlo. Consulta [Primeros pasos](docs/PRIMEROS-PASOS.md) para conservar las capas de una captura anotada.

## Lens avanzado 0.25.0

Selecciona palabras, líneas, párrafos, bloques o columnas con un clic. Elige el orden de lectura, revisa las celdas de una tabla y copia para Excel o exporta a CSV o Markdown. Activa **Enderezar texto** en la preparación del OCR para corregir pequeñas inclinaciones. Consulta [Primeros pasos](docs/PRIMEROS-PASOS.md) para probarlo.

## Tutoriales 0.24.0

Usa **J** para colocar símbolos de interacción o combinaciones de teclas y **U** para dibujar líneas, subrayados, tachados, llaves y corchetes. El inspector muestra las opciones de la variante seleccionada. Los archivos con estas anotaciones requieren DOCapture de escritorio 0.24.0 o posterior.

## Captura con desplazamiento 0.23.0

En la flecha de **Capturar**, elige **Con desplazamiento…**. Selecciona una región y desplázate hacia abajo mientras DOCapture une automáticamente las tomas. Al detenerte podrás revisar, continuar o enviar la imagen al editor. Consulta [Primeros pasos](docs/PRIMEROS-PASOS.md) para configurar Wayland y revisar los límites.

## Modelos de Lens 0.22.0

Abre **Texto y OCR → Modelos e idiomas** o entra en **Lens → Modelos e idiomas**. El gestor consulta Tesseract y el catálogo integrado, sin descargar nada al arrancar. En Linux necesitas el ejecutable de Tesseract. El ZIP portable local de Windows incluye el motor y los idiomas español e inglés.

1. Busca por nombre o código, por ejemplo español, spa o fra. Una fila Local corresponde al motor configurado, al sistema o al paquete portable. La variante Rápido se ofrece para español e inglés. Best incluye 123 idiomas y variantes. Best puede tardar más y su precisión depende del original.
2. Selecciona la fila y pulsa Descargar. Se comprueban tamaño y SHA-256 antes de instalar y activar el archivo. El modelo anterior permanece si se cancela la transferencia o falla la validación. Para volver a un modelo instalado, selecciona su fila y pulsa Usar idioma.
3. Si la red falla, abre Web oficial desde la misma fila. Guarda el archivo .traineddata y utiliza Importar. El nombre por sí solo no basta. La variante y la versión deben coincidir con la huella del catálogo. No es necesario un ZIP.
4. En Lens elige un idioma o pulsa Combinar para seleccionar entre dos y cuatro. Elige antes el principal. Reconocer recuerda la selección para las lecturas siguientes. En Copiar texto se utiliza la última selección disponible.
5. Solo instalados permite repasar las variantes disponibles. Activo identifica la variante preferida de cada idioma. Eliminar solo afecta a archivos gestionados por DOCapture. Si utilizabas una combinación, revísala tras eliminar un modelo.

La carpeta ocr está junto a capture.ini, en config para Windows portable. Al actualizar, conserva la carpeta config entera. El tamaño indicado suma los modelos descargados de DOCapture. La lista Local se obtiene al ejecutar Tesseract con --list-langs. En una instalación personalizada apunta la carpeta de idiomas a tessdata en Texto y OCR → Motores si el motor no indica su ubicación.

La descarga contacta con raw.githubusercontent.com solo al solicitar un archivo. La opción Web oficial abre ese archivo en el navegador. El texto y las imágenes se procesan en el equipo. Los modelos proceden de [tessdata_best](https://github.com/tesseract-ocr/tessdata_best/tree/e12c65a915945e4c28e237a9b52bc4a8f39a0cec) y [tessdata_fast](https://github.com/tesseract-ocr/tessdata_fast/tree/4.1.0), bajo Apache 2.0.

## Escritorio 0.21.1

Esta revisión consolida la interfaz de 0.21.0, el arranque en bandeja y las pruebas de escritorio. CMake genera la versión de la ventana y de los paquetes. Linux entrega un ejecutable dinámico x86-64 y Windows un ZIP portable x64. Los archivos SHA256SUMS permiten comprobar cada descarga.

Los proyectos avanzados de Android (104 y 105) todavía requieren Android. Consulta [el alcance del intercambio](docs/DOCAP.md) antes de compartir un archivo editable.

## Interfaz de la versión 0.21.1

Al abrir el editor, elige **Región**, **Ventana** o **Escritorio**. También puedes arrastrar una imagen, un PDF o un proyecto local sobre la ventana. Si ya hay un documento con cambios, se ofrece guardarlo antes de reemplazarlo.

El botón de tres líneas de la izquierda o **F10** abre el menú principal. Las rutas de esta guía parten de ese menú. **Ctrl + K** abre el buscador de comandos. La flecha junto a **Capturar** muestra los modos y las opciones de captura. **Studio** permanece a la derecha y abre la ventana de grabación maximizada. **Ctrl + Mayús + R** tiene el mismo efecto.

Al cargar un documento se muestran las herramientas, las propiedades, las capas y los controles de zoom. En ventanas estrechas, los botones secundarios muestran solo el icono. Coloca el puntero encima para ver su nombre y su atajo. Arrastra los tiradores sobre los paneles para moverlos o haz doble clic para separarlos. **Ctrl + W** vuelve al inicio.

## Cerrar una imagen y elegir una acción de captura

**Archivo → Cerrar imagen** o **Ctrl + W** deja el editor vacío. Si hay cambios pendientes, puedes guardar el proyecto editable, descartarlos o cancelar. Al cerrar se libera el historial de ese documento. La X de la ventana conserva el documento en la bandeja. **Ctrl + Q** sale del programa.

La barra de selección muestra iconos, nombres y pistas con atajos. **Intro** edita la región o copia el texto si entraste mediante `--ocr`. **Ctrl + C** copia la imagen, **Ctrl + S** la guarda, **F** la fija, **O** abre OCR, **L** abre Lens, **T** copia el texto y **Esc** cancela.

## Inicio ligero en Linux y Windows

Al ejecutar DOCapture por primera vez se muestra únicamente el icono en la bandeja del sistema. Para abrir el editor, pulsa el icono, elige **Mostrar editor** o vuelve a ejecutar el programa. Si tienes asignado un atajo de captura, puedes usarlo desde la bandeja.

- `--editor` abre el editor directamente.
- `--tray` inicia en la bandeja y evita abrir el editor si ya hay una instancia. Es útil para el inicio de sesión.
- `--region`, `--studio` y los demás modos explícitos siguen funcionando.

Si no hay bandeja después de cinco segundos, el editor se minimiza para que puedas acceder desde la barra de tareas. Si otra aplicación ocupa el atajo, el icono sigue disponible. El programa no cambia la configuración de inicio de sesión del sistema.

Al pulsar la X, se descarga la interfaz. Las imágenes de 32 bits compatibles del lienzo, las capas y el historial de entre 512 KiB y 128 MiB se comprimen en memoria si se ahorra al menos un 25 %. Los duplicados que comparten los mismos datos se procesan una sola vez. La compresión no altera los píxeles. La sesión rápida mantiene sus recursos hasta detenerla. Usa **Salir** para terminar.

### Linux x86-64

Binario ELF dinámico compilado en Debian 13 con Qt 6.8.2. Requiere bibliotecas compatibles del sistema. En Kubuntu reciente instala los componentes que te falten. Para OCR, PDF, WebP y audio se incluyen las dependencias opcionales en la siguiente orden.

```bash
sudo apt install libqt6pdf6 libqt6multimedia6 qt6-qpa-plugins qt6-wayland qt6-image-formats-plugins libheif1 tesseract-ocr tesseract-ocr-spa tesseract-ocr-eng poppler-utils pulseaudio-utils
chmod +x DOCapture-0.33.2-linux-x86_64
./DOCapture-0.33.2-linux-x86_64
```

Para registrar opcionalmente el lanzador en Plasma, sitúa primero el ejecutable en su ubicación definitiva y ejecútalo con `--install-desktop`. Escribe o reemplaza la entrada `applications/docapture.desktop` y el icono `icons/hicolor/scalable/apps/docapture.svg` en la carpeta de datos del usuario, normalmente `~/.local/share`. Repite la orden si cambias la ruta. El lanzador declara la interfaz de captura de KWin. La autorización depende del escritorio.

### Windows x64

Extrae todo el ZIP a una carpeta con permisos de escritura. Abre `DOCapture.exe` para iniciar en la bandeja. Si prefieres ver el editor al iniciar, añade ` --editor` al destino del acceso directo, fuera de las comillas. Al actualizar, cierra la copia anterior desde **Salir** y conserva la carpeta `config`.

## Idiomas de Lens y acceso a Studio en 0.20.2

El botón **Studio** está en la esquina superior derecha del editor. En Studio, pulsa **Volver al editor** en el extremo derecho de la fila superior.

En Linux instala Tesseract y los modelos de español e inglés. Elige **Español**, **Inglés** o **Español + inglés** en Lens. Se recuerda la última selección al reconocer texto.

Si solo ves inglés, pulsa **Modelos e idiomas…**, busca Español y pulsa **Descargar**. Para utilizar una carpeta externa, entra en **Motores…**. Deja vacía la carpeta de idiomas para usar la configuración predeterminada de Tesseract, o elige una que contenga spa.traineddata y eng.traineddata. Pulsa **Guardar** para actualizar la lista. Si has definido la variable TESSDATA_PREFIX fuera de DOCapture, comprueba también esa ruta.

## Ventanas y bandeja del sistema en 0.20.1

**Capturar** toma una imagen con la configuración actual. Su flecha abre los modos de captura y las opciones. El mismo menú está en **Archivo → Modos de captura**. Para grabar, pulsa **Studio**. En Studio, **Volver al editor** recupera tu proyecto.

La X del editor deja DOCapture en la bandeja del sistema con el proyecto abierto. Puedes recuperarlo pulsando el icono blanco o eligiendo **Mostrar editor** en su menú. Si el entorno no tiene bandeja, la ventana se minimiza. La sesión rápida, si está activa, se puede detener desde la bandeja.

En Studio, la X cuando está inactivo envía el programa a la bandeja. Si estás grabando, primero finaliza la grabación. Para cerrar por completo, usa **Archivo → Salir**, **Ctrl + Q** desde el editor o **Salir** en la bandeja. Si hay cambios pendientes, puedes guardarlos, descartarlos o cancelar la salida.

## Captura avanzada en 0.20.0

Abre **Archivo → Modos de captura** o pulsa la flecha junto a **Capturar**. El botón principal conserva el comportamiento habitual. También puedes buscar las acciones mediante Ctrl + K.

- **Repetir última región** toma una imagen nueva y la abre en el editor. Primero selecciona una región y confirma con Editar, Copiar u otra acción. Pulsa **Ctrl + Mayús + E** con el editor activo. El recuerdo de la región dura hasta que cierres la aplicación o se invalide la selección. Los orígenes interactivos sin identidad estable quedan excluidos.
- **Ventana activa** captura la que tenga el foco después de ocultarse DOCapture y cumplirse el retardo. **Elegir ventana** usa el selector de KWin en KDE Wayland. En otros escritorios Wayland se ofrece el selector del sistema, con las opciones que permita el portal. En Windows y X11 la elección usa una vista previa de Qt Multimedia. El resultado depende del motor disponible. En estas dos plataformas la captura activa puede incluir ventanas superpuestas y el cursor no se controla en modo ventana.
- **Menú emergente** espera como mínimo tres segundos. Abre el menú en ese intervalo y recorta la imagen congelada. Puedes aumentar el retardo en Opciones de captura. Si el portal pide autorización, podría cerrar el menú antes de la captura.
- **Elemento de interfaz** busca bordes rectangulares contrastados. Mueve el puntero sobre un botón, gira la rueda para recorrer los rectángulos disponibles y haz clic para fijar uno. Ajusta los bordes antes de confirmar. Si no se distingue el elemento, arrastra para dibujar el recorte manualmente. El análisis se hace localmente sobre los píxeles.

### Atajos globales

En KDE, crea un atajo de comando en Preferencias del sistema → Teclado → Atajos y escribe `DOCapture --repeat` para repetir sin traer el editor al frente. Mantén DOCapture abierto o en la bandeja. Si el binario no está en el PATH, sustituye DOCapture por la ruta completa del ejecutable. En Windows y X11, elige la acción del atajo global en Opciones de captura.

En Wayland abre Opciones de captura y elige una acción en Atajos del escritorio. Copia el comando y asígnalo en los ajustes del sistema. En Plasma puedes registrar el lanzador opcionalmente desde allí. El modo portable por sí solo no instala nada. El argumento `--scroll` abre las instrucciones de captura con desplazamiento.

También puedes asignar `DOCapture --window`, `DOCapture --active-window`, `DOCapture --menu` o `DOCapture --element`. En Wayland sin integración de KWin las órdenes de ventana abren el selector del sistema. Para usar la integración de KWin en Kubuntu, usa `--install-desktop`.

## Paneles, temas y recuperación en 0.19.1

- En **Ver → Tema** elige Oscuro, Claro o Automático. Oscuro sigue siendo el predeterminado. Automático utiliza el esquema que comunica Qt y mantiene el oscuro si el sistema no indica su preferencia.
- Usa **Ver → Separar herramientas** o **Separar inspector** para colocar los paneles en otra pantalla. Puedes volver a acoplarlos a cualquiera de los lados. **Ver → Restablecer paneles** devuelve la disposición inicial. La posición se guarda al cerrar normalmente.
- En **Ver → Barra superior** y **Barra de herramientas** puedes ocultar botones individualmente. Capturar, sus opciones y Mover permanecen accesibles. Los comandos ocultos mantienen sus atajos y se pueden localizar con **Ctrl + K**.
- **F6** muestra u oculta los paneles. **F7** devuelve el foco al lienzo. **F8** abre las propiedades.
- En el inicio puedes elegir qué capturar, abrir con Ctrl+O o pegar una imagen con Ctrl+V. Si no hay imagen en el portapapeles, verás una indicación bajo las tarjetas.
- Para retomar la edición usa **Ctrl+S**. Para compartir una imagen o un PDF usa **Ctrl+Mayús+S**. Al estrechar el editor, la barra prioriza las etiquetas de exportar y copiar.
- Termina el arrastre o pulsa Esc antes de copiar, fijar la imagen o reconocer texto. Así evitas compartir una cobertura desplazada a medio editar. El portapapeles conserva su contenido anterior si la copia se bloquea.
- En tablas con un título ancho, Lens puede recuperar columnas si dos filas completas permiten inferirlas. Revisa las celdas antes de exportar. Para conservar saltos de línea y tabulaciones internos usa CSV. La copia para hojas de cálculo los sustituye por espacios.
- En Lens puedes resaltar parte del texto reconocido en la vista previa y pulsar **Copiar fragmento**. Si quitas el resaltado, **Copiar texto** copia la selección completa de la imagen.
- En Studio, pulsa **Vista previa**, comprueba el encuadre y los niveles y pulsa **Grabar** para elegir el archivo.
- En ventanas estrechas el inspector se pliega para dejar espacio al lienzo. Al ampliar la ventana vuelve a aparecer. Pulsa **Inspector** para fijar su visibilidad durante la sesión. Para recuperar el ajuste automático, activa **Ver → Ajustar inspector al espacio disponible**.
- Para ocultar información usa **Cubrir** y revisa el PNG exportado antes de compartirlo. El proyecto editable `.docap` conserva la imagen original. Si usaste pixelado o desenfoque sobre imágenes insertadas con coberturas en versiones anteriores, vuelve a exportar y revisa el resultado.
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

Abre Studio desde el extremo derecho de la barra de menús o pulsa Ctrl + Mayús + R. El editor conserva el proyecto abierto. El cambio cierra la sesión rápida de capturas. También puedes abrir Studio desde la bandeja, el lanzador de Linux o con `--studio`. «Iniciar grabación» y `--record` solicitan la vista previa y el destino antes de iniciar la cuenta atrás. El micrófono, la cámara y el audio del equipo están desactivados al abrir Studio.

1. Elige Pantalla, Cámara y Audio antes de iniciar la vista previa. En Wayland, el sistema muestra las fuentes disponibles. Para cambiar el dispositivo, cierra la vista previa.
2. En Pantalla puedes recortar y aplicar el encuadre. En Cámara, arrastra la imagen del locutor o cambia el tamaño con el tirador inferior derecho. La posición libre se guarda en el perfil.
3. En Salida elige formato, tamaño máximo, FPS y cuenta atrás. Durante la grabación puedes pausar, detener, silenciar la voz, silenciar toda la mezcla y apagar la cámara si estaba seleccionada.
4. Si no activaste Anotar, al iniciar la cuenta atrás Studio se reduce a una barra que puedes minimizar. El escritorio decide si permanece encima. Ampliar recupera el panel. Anotar abre la previsualización con el lápiz activo. Los trazos se hacen en la vista previa. Coloca la barra y el panel fuera del área capturada para evitar incluirlos en el vídeo.
5. Cuando termine la grabación, abre el archivo o pulsa Volver al editor. Los dispositivos deben elegirse al entrar de nuevo.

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

Ya no hace falta Spectacle. En X11 se captura directamente con Qt y XFixes. En Wayland, el modo automático utiliza la interfaz de KWin si está disponible y autorizada. En otros escritorios utiliza Screenshot del portal XDG. La petición estándar de escritorio puede incluir todos los monitores y solicitar permiso. Selecciona «Selector del sistema» para pedir el diálogo interactivo. En Plasma el modo de monitor específico evita sustituir un monitor por todo el escritorio si KWin rechaza la petición. Registra la entrada de escritorio con `--install-desktop` para declarar la interfaz de KWin.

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

En Windows el empaquetador común de [distribución portable](packaging/windows/portable.py) utiliza MinGW UCRT64, Python 3.11 o posterior y objdump. Incluye Tesseract, español, inglés, orientación, la fuente PDF y las utilidades de Poppler. El ZIP se extrae completo. El archivo runtime/SHA256SUMS.txt permite verificar los archivos originales antes del primer arranque.

Para reproducir el paquete, consulta el trabajo windows de [.github/workflows/desktop.yml](.github/workflows/desktop.yml).


En Linux, instala `pulseaudio-utils` para capturar la salida de sonido. La edición multipista dentro de Studio queda pendiente. Android se mantiene como proyecto independiente.

## Actualizaciones de escritorio

Pulsa la versión en la esquina inferior derecha de Inicio o abre **Acerca de y actualizaciones** desde Archivo o desde la bandeja. La consulta opcional contacta con GitHub al cabo de 12 segundos y cada seis horas. Si la versión ya estaba al día, se respeta el intervalo entre reinicios por plataforma. Puedes desactivarla. La instalación requiere confirmación, sin proyectos modificados, sesiones rápidas ni Studio abiertos. El paquete se verifica mediante la URL de publicación, tamaño y SHA-256 suministrados por GitHub. No hay firma independiente. Si falta el digest no se instala.

Cada sistema actualiza su parte en la carpeta portable. Linux mantiene el nombre del archivo para conservar los lanzadores existentes. Windows sustituye el lanzador y runtime, que debe reservarse para los componentes distribuidos. Las carpetas config, projects y captures se conservan. Tras actualizar, revisa la versión en la aplicación. La carpeta .docapture-update-* contiene el resultado y la copia previous. Conserva la copia hasta comprobar el funcionamiento. No extraigas la unidad durante la actualización. Si la sustitución se interrumpe, cierra la aplicación antes de recuperar manualmente los componentes de previous. El perfil del sistema requiere actualización manual.

Para publicar, revisa docs/RELEASE.md, integra en main y ejecuta DOCapture Desktop mediante workflow_dispatch con publish activado. Se crea una release numerada solo cuando se han validado los tres paquetes. Las compilaciones rutinarias no publican.
