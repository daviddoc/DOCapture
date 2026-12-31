# DOCapture 0.32.0 · Primeros pasos


[Usar la misma carpeta en Windows y Linux](PORTABLE.md)
## Preparar una fotografía de un documento

1. Abre o pega la imagen y elige **Imagen → Preparar documento…**. También puedes buscar la herramienta con Ctrl + K.
2. En la izquierda se proponen cuatro esquinas. Comprueba que coinciden con la hoja. Arrastra los puntos o enfoca la vista con Tab y usa las teclas 1 a 4 y las flechas. Mayús acelera el movimiento. **Imagen completa** restablece los límites y **Detectar hoja** recupera la propuesta automática.
3. Compara el resultado de la derecha. **Solo perspectiva** conserva los tonos si dejas brillo y contraste a cero. **Documento** aclara el papel conservando el color. **Grises** elimina el color. **Blanco y negro** aplica un umbral local y puede perder trazos finos. **Pizarra blanca** refuerza el contraste.
4. Ajusta la reducción de sombras, el brillo y el contraste. Activa **Recortar márgenes** si quieres quitar espacio claro alrededor del contenido. Comprueba que permanecen las notas tenues, los números de página y las firmas.
5. Con **Exportar copia…** puedes guardar la imagen en PNG, JPEG, WebP o PDF. Pulsa Cancelar para volver al proyecto sin modificarlo. **Aplicar** sustituye el contenido del lienzo por una imagen. Si hay anotaciones o marco se pide confirmación. Solo se incluyen las capas visibles. Guarda antes el proyecto .docap si deseas conservar las capas más allá de la sesión.
6. Tras aplicar, abre **Lens** con Ctrl + Mayús + T para reconocer el texto. Ctrl + Z recupera el estado previo del lienzo mientras esté disponible en el historial.

La detección funciona mejor con una hoja clara sobre una superficie más oscura y sus cuatro esquinas visibles. Un fondo del mismo color, pliegues, reflejos o sombras muy oscuras pueden requerir ajuste manual. La perspectiva se corrige para superficies planas. La vista previa se reduce a un máximo de 1100 píxeles por lado y el resultado se calcula desde el original. Se admiten resultados de hasta 64 megapíxeles y 30 000 píxeles por lado. Las zonas transparentes se componen sobre blanco.


## Lens avanzado

1. Abre una imagen y entra en **Texto y OCR → Lens**. Elige el idioma del documento. Para una captura de tabla, prueba **Bloque uniforme**. Para etiquetas separadas, prueba **Texto disperso**.
2. En un escaneo ligeramente inclinado, marca **Enderezar texto**. Si se detecta un ángulo fiable en el intervalo de ±8°, la vista previa muestra la corrección. La imagen del editor no cambia. Para páginas de lado, usa primero el giro de 90°.
3. Pulsa **Reconocer**. En **Rectángulo**, elige Palabra, Línea, Párrafo, Bloque o Columna y haz clic en una palabra. Arrastrar siempre delimita una zona. Mantén Ctrl para añadir otras zonas en el orden que prefieras.
4. Usa **Todo** con **Por columnas** para leer cada columna de arriba abajo, de izquierda a derecha. **Por filas** recorre la página horizontalmente y **Orden del OCR** conserva la secuencia del motor. El modo **Texto** permite arrastrar entre palabras como en las versiones anteriores.
5. Para una tabla, delimita solo las filas de datos y su cabecera. Pulsa **Tabla…**. Si no hay selección se usa la imagen completa. Una separación estrecha detecta huecos pequeños. Una más amplia evita dividir una frase. Cambiarla vuelve a detectar la tabla y solicita confirmación si se editaron celdas. Al cerrar con correcciones pendientes, pulsa Cancelar para volver a la tabla y guardarla. Copiar al portapapeles no equivale a guardar.
6. Revisa las filas, los acentos y las cifras. Corrige con doble clic o vacía celdas con Supr. **Copiar para Excel** copia la cuadrícula completa con tabuladores para pegar en Excel o Calc. **Guardar…** ofrece CSV UTF-8 con comas y Markdown con cabecera opcional. En CSV y portapapeles se antepone un apóstrofo a posibles fórmulas, salvo números con signo. Las correcciones de la cuadrícula se aplican a estas salidas y no se guardan en el proyecto.

La detección usa las posiciones de las palabras y los espacios entre ellas. Puede necesitar ajustes con columnas muy juntas, encabezados que cruzan varias columnas, celdas combinadas, filas con varias líneas o fondos gráficos. No puede recuperar una columna entera sin texto reconocido.


## Anotaciones para tutoriales

Abre una captura en el editor. En el menú desplegable **Tutoriales** de la barra izquierda elige **Tutorial** (J) o **Trazos** (U). También puedes buscarlos con Ctrl + K. Si has desactivado la agrupación, aparecen por separado.

- **Tutorial**. Elige el símbolo en Propiedades. Haz clic para usar su tamaño inicial o arrastra para indicar el área. Puedes mostrar clic izquierdo, derecho, doble clic, arrastre, rueda, pulsación mantenida, toque, deslizamiento o pellizco.
- **Teclas**. Elige esta variante en Tutorial y pulsa **Editar teclas**. Escribe una combinación de hasta 64 caracteres. Se representa como una etiqueta. La aplicación no registra pulsaciones globales para crearla.
- **Trazos**. Arrastra entre los dos extremos. Para las líneas continuas, discontinuas o de puntos, elige por separado Inicio y Final. Para marcar texto, dibuja un rectángulo imaginario alrededor del fragmento. El subrayado sigue el borde inferior y el tachado pasa por el centro. Las llaves y los corchetes se adaptan al área dibujada.

Usa **Mover** para seleccionar de nuevo un objeto. En Propiedades puedes cambiar su variante, color, giro o sombra. Guarda en .docap para conservar las capas. Para compartir estas anotaciones con Android o con versiones anteriores, exporta la imagen en PNG.

## Captura con desplazamiento

1. Abre una página larga y coloca el documento al principio. En el editor, abre la flecha de **Capturar → Con desplazamiento…**.
2. Pulsa **Seleccionar región**. Encuadra el contenido, evitando barras de desplazamiento, anuncios animados y paneles laterales. Elige **Iniciar desplazamiento** o pulsa Intro.
3. Desplázate hacia abajo con la rueda. Avanza aproximadamente un tercio de pantalla cada dos segundos. Mantén el zoom y la ventana en la misma posición. DOCapture toma una muestra cada 1,6 segundos, sin solicitar el cursor.
4. Detente unos cinco segundos. Tres muestras idénticas abren la vista previa. Si tienes registrado el atajo global de DOCapture, también puedes usarlo para detener la serie.
5. Revisa las uniones al **100 %**. **Continuar** reanuda la captura, **Editar** abre la imagen unida y **Cancelar** conserva el documento anterior. Si falta un tramo, vuelve al final de la última captura válida y avanza menos. Si cancelas el guardado del proyecto anterior, volverás a la vista previa con la captura intacta.

En KDE Wayland prueba el motor de KWin. En otros escritorios con permisos repetidos, selecciona **Sesión rápida** en Opciones de captura y comparte la fuente. Con el modo Selector del sistema se usa el portal de escritorio para mantener las coordenadas de la región. El sistema puede controlar la visibilidad del cursor.

La unión es vertical y en píxeles originales. Conserva la cabecera inicial y el último pie si encuentra una zona común fiable. Las páginas con patrones idénticos, animaciones, grandes huecos o texto que cambia de posición pueden interrumpir la serie. Revisa la imagen antes de compartirla. Cada serie admite hasta 40 tomas aceptadas, 80 muestras en total, 32 megapíxeles y 30 000 píxeles por lado. La región mínima mide 80 × 96 píxeles.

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

Los proyectos avanzados de Android (104 y 105) todavía requieren Android. Consulta [el alcance del intercambio](DOCAP.md) antes de compartir un archivo editable.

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
chmod +x DOCapture-0.32.0-linux-x86_64
./DOCapture-0.32.0-linux-x86_64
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


Versión experimental con Qt 6. El [plan](PLAN.md) y el [diseño de Studio](STUDIO.md) describen también funciones futuras. Studio incorpora un mezclador de dos fuentes.

## Studio 0.7 · Grabar un tutorial

Pulsa **Studio** en la barra inferior o **Ctrl + Mayús + R** dentro del editor. La cámara y el audio empiezan desactivados cada vez que abres Studio.

1. Elige un monitor o una ventana disponible. En Wayland usa el selector del sistema cuando aparezca y concede acceso solo a lo que quieras mostrar. Las opciones dependen del portal y de PipeWire.
2. En **Voz** elige un micrófono. Activa **Sonido del equipo** para incluir la salida predeterminada. Puedes elegir ambas fuentes o grabar sin audio.
3. Si quieres aparecer en el vídeo, elige la webcam, el formato, la esquina y el tamaño. El espejo afecta tanto a la vista previa como al vídeo. La cámara queda integrada en la imagen final.
4. Selecciona MP4 o WebM, la frecuencia objetivo, el límite del lado mayor y el tiempo de preparación. Prueba primero 1280 píxeles y 24 FPS. La resolución se adapta a la fuente sin estirar la imagen.
5. Pulsa **Vista previa**. Se activa la captura y, si la elegiste, la cámara. No se guarda vídeo hasta pulsar **Grabar** y terminar la cuenta atrás. Para cambiar de dispositivo pulsa **Detener** y vuelve a configurar la sesión.
6. Para grabar solo una zona activa **Recortar** y arrastra el rectángulo sobre la vista previa. En este modo verás el origen completo. La cámara se añade a la esquina del recorte final.
7. Pulsa **Grabar** y elige un archivo nuevo. Mueve los controles a otra pantalla o minimízalos durante la cuenta atrás. Si los dejas dentro del área capturada, podrían verse en la grabación. Evita mostrar notificaciones o información del alumnado.
8. Puedes pausar y reanudar, silenciar el audio y detener la grabación. Durante la pausa los dispositivos permanecen conectados. **Detener** finaliza el archivo y libera las fuentes. Espera al mensaje de guardado y pulsa **Abrir archivo** para comprobarlo.

El vídeo es independiente del proyecto de imagen `.docap`. La disponibilidad de códecs, la captura del puntero, la selección de ventanas y el rendimiento dependen del sistema. Comprueba imagen, sonido y sincronía con una toma breve antes de grabar una clase. Usa la última grabación finalizada como referencia. Si interrumpes la aplicación durante la grabación, el archivo puede quedar incompleto.


## Audio y mezcla en Studio 0.7

En **Studio** elige la entrada de **Voz** y activa **Sonido del equipo** si también quieres grabar lo que se reproduce por la salida predeterminada. Se puede usar una fuente o las dos. Si quieres grabar una explicación sin compartir la pantalla, activa **Solo audio · WAV** antes de pulsar **Vista previa**. Este modo deja la pantalla y la cámara inactivas.

En **Vista previa** se abren las fuentes elegidas. Comprueba que cada medidor reacciona al sonido correcto. Una forma sencilla de probarlo es hablar primero y reproducir un vídeo después. Usa auriculares para evitar que el micrófono recoja los altavoces. Desactiva las notificaciones para evitar que se graben.

- Ajusta los dos volúmenes entre 0 y 150 %. El 100 % conserva aproximadamente el nivel de entrada. Si ambos canales suenan a la vez, empieza con la voz al 80 % y el equipo al 30 %. Deja margen para que la suma no sature. Los medidores muestran picos por fuente, no el volumen integrado de la mezcla.
- **Silenciar voz** y **Silenciar equipo** actúan de forma independiente. **Silenciar** desactiva ambos canales y respeta los silencios individuales al reactivar. El silencio afecta también a los WAV individuales. No desconecta físicamente los dispositivos.
- **Guardar pistas WAV separadas** crea junto al archivo principal un WAV por fuente activa con los sufijos `-voz.wav` y `-equipo.wav`. Cada pista incorpora su ajuste de volumen y sus silencios. Importa las dos desde el mismo instante en Audacity para ajustar la mezcla. El vídeo conserva una única pista de audio mezclada.
- Los WAV son PCM estéreo de 16 bits a 48 kHz. Ocupan unos 11,5 MB por minuto y archivo. El tamaño máximo por archivo es de 4 GiB, unas seis horas. Para sesiones largas divide la grabación. Usa un nombre nuevo si ya hay pistas anteriores.
- Windows utiliza WASAPI en la salida de reproducción predeterminada. En Linux se necesitan `pactl` y `parec` del paquete `pulseaudio-utils` y un servidor PulseAudio o PipeWire con compatibilidad PulseAudio. Si cambias de salida, detén la toma y vuelve a iniciar la vista previa.
- Si no ves actividad o se interrumpe una fuente, comprueba los permisos, la salida predeterminada y el dispositivo elegido. Haz una toma corta y escúchala antes de iniciar una sesión larga. No se ha certificado la sincronización en grabaciones prolongadas.

## Proyectos y DOCapture Lens

**Ctrl + S** guarda el proyecto editable en formato `.docap`. Los proyectos `.docacap` siguen siendo compatibles. Para convertirlos basta con abrirlos y guardar una copia. Para compartir una imagen plana usa **Ctrl + Mayús + S** y revisa el resultado.

1. Abre o pega una imagen y pulsa **Ctrl + Mayús + T** dentro del editor. Al capturar una región también puedes pulsar **L** en el selector. Si partes del portapapeles o de una zona de un PDF, activa **Lens** en el diálogo de OCR.
2. Elige idioma, distribución y giro manual. Para texto pequeño prueba la ampliación. Pulsa **Reconocer**. Tesseract procesa la imagen en el equipo.
3. Pulsa una palabra o arrastra desde la primera hasta la última. El doble clic selecciona la línea. Los botones **Línea** y **Párrafo** amplían la selección. **Ctrl + A** selecciona todo.
4. Comprueba el texto del panel inferior. **Ctrl + C** copia la selección. **Revisar texto** abre el editor de correcciones y exportación TXT o Markdown.

El subrayado naranja indica una confianza de Tesseract inferior a 65 sobre 100. Comprueba especialmente los nombres y cifras. Si el motor mezcla columnas, captura una cada vez. En Lens el giro es manual para mantener la correspondencia entre palabras e imagen.

## OCR directo al portapapeles

- Pulsa **T** en el selector de región, o **Ctrl + Mayús + Y** en el editor para reconocer toda la composición.
- Para un atajo global en Plasma, asigna la orden `DOCapture --ocr` a una combinación libre. Si hace falta, sustituye DOCapture por la ruta del ejecutable. En Windows puedes crear un acceso directo al EXE con el argumento `--ocr`. Selecciona la región y pulsa **Intro** para copiar. Usa **Esc** para cancelar.
- Se reutilizan el idioma, filtro, ampliación y distribución del último OCR. Si el idioma no está disponible se preguntará cuál usar. El OCR rápido no aplica giro. Si falla o no detecta texto se conserva el portapapeles. Ten en cuenta que el historial de tu gestor del portapapeles puede conservar lo copiado.

## Seleccionar texto de un PDF

Activa **Seleccionar texto digital** y arrastra desde el primer carácter hasta el último. Pulsa **Ctrl + C** para copiar o **Revisar selección** para corregir y exportar. No requiere Tesseract. Si la página solo contiene una imagen, desactiva esta opción y utiliza el OCR.

## Crear un PDF buscable

1. Desde el editor pulsa **PDF buscable**. En el visor elige un intervalo y pulsa **Guardar PDF buscable**.
2. Elige el idioma de Tesseract y un archivo de destino diferente del original. Se necesita el archivo `pdf.ttf` en la carpeta de idiomas del motor.
3. Abre el resultado y comprueba la selección y la búsqueda en tu lector de PDF. Revisa nombres y cifras. Si no se detecta texto en ninguna página no se guarda el archivo.

La copia contiene imágenes con una capa de texto OCR. Desde el visor se rasteriza cada página elegida a 3000 píxeles en el lado largo. Se genera un nuevo PDF a 250 ppp. Puede cambiar el tamaño de impresión. Se pierden enlaces, gráficos vectoriales, formularios y firmas. Las correcciones del editor de texto no se incorporan a esta capa. El proceso utiliza espacio temporal en disco y admite cancelación. Para documentos grandes conviene trabajar por intervalos.

## Visor PDF

Abre **PDF** con **Ctrl + Mayús + O** o selecciona un documento desde **Abrir**. Cambia de página con las miniaturas, las flechas o el campo numérico. Si cambias el tamaño de la ventana pulsa **Ajustar**.

- Arrastra para delimitar una región. Puedes copiarla como imagen, llevarla al editor o reconocerla con OCR. **Quitar selección** recupera toda la página. Cambiar de página borra el recorte.
- Las operaciones de **Páginas completas** ignoran el recorte. Usa **Solo página actual** o escribe un intervalo como `3, 1-2, 5`. El orden se conserva y cada página se procesa una sola vez.
- **Automático** extrae el texto digital y aplica OCR a las páginas sin texto. Si una página contiene una imagen escaneada y solo el número de página en texto digital, usa **OCR de todas las páginas** para esa página o reconoce una zona.
- **Texto digital** no necesita Tesseract. **Conservar columnas** utiliza pdftotext de Poppler. Revisa la propuesta de espacios antes de aceptarla si necesitas mantener la alineación.
- **Exportar páginas PNG** genera una imagen por página con 3000 píxeles en el lado largo. **Extraer imágenes internas** usa pdfimages de Poppler y puede devolver cero archivos para una ilustración vectorial. Cada exportación crea una carpeta nueva. Si cancelas, los archivos terminados se conservan.

El original no se modifica. La revisión se exporta como TXT o Markdown. Los archivos protegidos que requieren contraseña deben abrirse previamente en otra herramienta.

### Actualizar desde DOCA-Capture

Linux intenta recuperar las preferencias anteriores cuando aún no hay configuración de DOCapture. Si cambias el ejecutable, actualiza la ruta del atajo en KDE. En Windows copia las carpetas `config` y `tools` a la nueva carpeta portable si ya las utilizabas. Abre proyectos anteriores con extensión `.docacap` desde el botón **Abrir**.

## Texto y OCR en 0.7.0

El panel **Texto** permite obtener y revisar contenido sin sustituir el proyecto gráfico. El procesamiento es local. Los motores externos y los modelos de idioma se instalan por separado.

| Entrada | Cómo se usa |
|---|---|
| Portapapeles · Ctrl + Mayús + V | El texto pasa directamente a revisión. Una imagen abre el OCR. Si hay ambas cosas se puede elegir. |
| OCR | Procesa la imagen del editor a resolución original, con sus anotaciones. Para reconocer una región durante una captura, pulsa O en el selector. |
| Texto PDF | Extrae el texto digital del documento completo o reconoce una página por su número. |
| Motores | Configura las rutas de Tesseract, pdftotext, pdftoppm, pdfimages y la carpeta de idiomas. |

### Configuración local

En Kubuntu puedes instalar los complementos con esta orden.

```bash
sudo apt install tesseract-ocr tesseract-ocr-spa tesseract-ocr-eng tesseract-ocr-osd poppler-utils
```

En Windows puedes mantener los ejecutables y sus dependencias en la carpeta tools junto a DOCapture. También se busca en PATH. Si eliges rutas explícitas en Motores se guardan en la configuración local. Si mueves esa carpeta a otra unidad, revisa las rutas absolutas. Para volver a la detección automática, vacía los campos. Selecciona únicamente herramientas de confianza.

Tesseract lee los idiomas disponibles de su instalación o de la carpeta tessdata que selecciones. Si aparecen spa y eng, se ofrece spa+eng. Los archivos .traineddata se gestionan fuera de DOCapture. Para revisar texto copiado directamente no necesitas instalar ningún componente adicional.

### Reconocimiento

- Elige el idioma y la distribución de texto de la imagen. Se ofrecen detección automática de bloques, bloque uniforme, una línea y texto disperso.
- Comprueba la vista previa. Prueba grises para fondos de color, inversión para texto claro sobre fondo oscuro y binarización de Otsu para documentos de contraste suficiente.
- Elige giro manual o detección de orientación mediante OSD. La detección requiere el modelo osd y suficiente texto. El giro automático se realiza durante el OCR.
- La ampliación 2× está disponible para originales de hasta ocho megapíxeles. La preparación se aplica a una copia. La vista previa se calcula a menor resolución.
- Las llamadas a motores se pueden cancelar y tienen un límite de tres minutos por proceso.

### Revisión del texto

El original está a la izquierda. En el centro se ven los cambios sugeridos por reglas. A la derecha puedes editar y copiar la propuesta.

Las casillas turquesa aplican un cambio. Desmarca una para conservar el original. Al seleccionar una fila se sitúa el texto en el punto correspondiente. Usa el filtro para actuar sobre una sola categoría. Restaurar original afecta a todas las categorías. Si has editado a mano, la aplicación pide confirmación antes de recalcular. Guarda o copia el texto antes de cerrar.

La detección de cabeceras y pies compara la primera y última línea de páginas con al menos tres líneas útiles. Busca repeticiones en al menos dos páginas y en dos tercios de las páginas con contenido. La propuesta inicial conserva esas líneas. Revisa expresiones con guion, listas, citas, nombres y columnas. El reconocimiento de tablas o de la estructura exacta de un artículo queda pendiente.

TXT y Markdown usan UTF-8. La exportación Markdown convierte viñetas sencillas y separa las páginas originales cuando todavía se conservan los saltos de página del PDF. Después de editar a mano se exportan los saltos visibles del editor. No se modifica el PDF.

### Ejercicio de prueba

Abre DOCapture-lectura.pdf y selecciona las páginas 1-2 en modo Texto digital. Después prueba las tres páginas en Automático para incluir el experimento escaneado. Filtra por cabeceras y pies. Activa los cambios visibles y revisa cómo desaparecen las líneas repetidas. Vuelve a abrir el documento con OCR de página, elige la página 1 e idioma spa. Compara el tratamiento de la palabra «lectora», dividida entre dos renglones. El resultado depende del motor y de la versión de sus datos de idioma.

## Edición de imágenes

**Compatibilidad.** DOCapture 0.19.0 lee las versiones internas 1 a 6. Escribe .docap v5 o v6 si hay imágenes compartidas. Las versiones anteriores a 0.18.1 no leen v6. Si necesitas seguir abriendo un documento en una versión anterior, guarda la nueva edición con otro nombre.

### Preparar una explicación ilustrada

1. Abre una imagen, una captura o el proyecto de ejemplo de Gredos.
2. Pulsa **Lupa**. Arrastra desde el detalle que quieras ampliar hasta la posición de la ampliación. En el panel derecho elige 2×, 3×, 4× o 5×. El grosor cambia el diámetro. Con **Mover** selecciona la lupa y arrastra uno de sus dos puntos para cambiar el origen o el destino.
3. Pulsa **Paso** y elige círculo, cuadrado o rombo. La opción **Numeración** cambia la secuencia completa a números o letras y permite elegir desde dónde empezar. La posición 27 corresponde a AA.
4. Usa **Bocadillo** y pulsa sobre la imagen para escribir. Selecciona **Mover** y haz doble clic en el texto para corregirlo. **Resaltar** traza un rectángulo translúcido.
5. Con **Foco** crea una o más ventanas rectangulares de atención. El resto del fondo se oscurece. Con **Mover** ajusta sus esquinas.
6. Selecciona una flecha para elegir punta simple, doble, línea discontinua o línea sin punta. El selector de estilo también sirve para establecer el diseño de las siguientes anotaciones de ese tipo.
7. Pulsa **Duplicar** o Ctrl+D para crear una copia desplazada del objeto seleccionado. **Subir** y **Bajar** cambian el orden relativo entre objetos. Al intercambiar dos pasos se vuelve a calcular su numeración.

### Componer y corregir imágenes

**+ Imágenes** o Ctrl+I permite seleccionar varios archivos en una operación. Puedes añadirlos debajo, a la derecha o superponerlos. Con el lienzo vacío el primer archivo actúa como fondo. Cada imagen posterior conserva su contenido y sus controles de posición y tamaño. El espacio entre imágenes se configura en Preferencias. El lienzo ampliado admite hasta 32 megapíxeles. Al borrar un elemento, usa Recortar para eliminar el espacio sobrante.

**Color del fondo** previsualiza brillo, contraste y saturación de la imagen base. La opción Restablecer devuelve los tres ajustes a cero. Las imágenes insertadas y las anotaciones conservan sus propios colores. Los cambios se pueden deshacer.

**Sombras y esquinas** se aplican a rectángulos e imágenes insertadas. Selecciona el objeto y usa la lista de estilos del panel derecho. En Preferencias puedes ajustar el tamaño de iconos, ocultar los nombres de herramientas y elegir el grosor que se cargará al abrir la aplicación.

### Orden de los efectos y privacidad

Las imágenes insertadas, Pixelar y Desenfocar se procesan sobre el fondo en el orden de composición. El grosor controla el tamaño del mosaico o la intensidad del desenfoque. Los focos se aplican al conjunto. La lupa toma la muestra de esta composición, sin incluir las anotaciones vectoriales, que se dibujan encima. Las zonas de Cubrir se tapan antes de muestrear y al final de la exportación.

Para datos sensibles usa **Cubrir** y revisa el PNG exportado, incluidas las ampliaciones. El pixelado y el desenfoque pueden dejar información legible. El proyecto editable conserva los originales, incluso las imágenes insertadas y las partes que queden fuera del encuadre.

## Selector de captura

Activa **Seleccionar región** y pulsa Capturar. El selector muestra la imagen congelada a pantalla completa, adaptada al monitor. La lupa de 5 aumentos enseña la coordenada y el color del píxel original. Los controles del selector quedan fuera de la imagen final.

| Control | Efecto |
|---|---|
| Arrastrar desde el exterior | Crear una selección nueva |
| Arrastrar desde dentro | Mover el rectángulo |
| Arrastrar un borde o una esquina | Ajustar el tamaño |
| Flechas | Mover un píxel de la imagen original |
| Ctrl + flechas | Ajustar el borde derecho o inferior |
| Mayús | Multiplicar el paso por diez |
| M | Mostrar u ocultar la lupa |
| L | Abrir Lens |
| T | Reconocer y copiar texto |
| R | Recuperar la última región de la sesión si coincide la resolución |
| Ctrl + A | Seleccionar todo |
| Intro | Abrir en el editor |
| Ctrl + C / Ctrl + S | Copiar o guardar PNG |
| F / O | Fijar en pantalla o extraer texto con Tesseract |
| Esc o clic derecho | Cancelar |

Copiar, guardar, fijar y extraer texto conservan el proyecto abierto. Solo la acción de editar puede sustituirlo, previo aviso si hay cambios. En Windows y X11, **Recapturar al confirmar** toma una segunda imagen 250 ms después de ocultar el selector. El contenido puede cambiar durante ese intervalo. La previsualización se mantiene congelada. En Wayland se utiliza exclusivamente la instantánea del portal.

En Windows y X11 puedes elegir entre cinco atajos globales. Si la combinación está ocupada se desmarca la casilla. Selecciona otra y vuelve a activarla. En Wayland asigna la orden desde el escritorio.

En el editor, selecciona **Mover**, pulsa el objeto y arrastra los puntos turquesa para ajustar los extremos de una flecha, el tamaño de un rectángulo, una elipse o un área cubierta. Ctrl + Mayús + F fija la composición completa como ventana auxiliar. Usa la rueda para ajustar el tamaño y el menú contextual para copiar, cambiar la opacidad o cerrar. El compositor puede limitar la posición y la superposición.

## Primer inicio

- **Kubuntu**. Usa el binario x86-64 con permiso de ejecución y Qt del sistema.
- **Windows x64**. Descomprime todo el ZIP portable en una carpeta con permiso de escritura. Mantén juntos el ejecutable, las DLL y los subdirectorios. Las preferencias se guardan en `config/capture.ini`. No se requiere instalador de DOCapture.
- **GitHub Actions**. Linux genera un ejecutable ELF y Windows un ZIP portable.

## Capturar desde otra aplicación

En Windows y X11, deja DOCapture abierto o pulsa **Ver → Ocultar en la bandeja**. El atajo global de prueba es **Ctrl + Mayús + 7**. Si está ocupado, la casilla se desactiva y aparece un aviso.

En KDE Wayland abre las preferencias de atajos de Plasma, añade una orden y asigna la combinación que prefieras. Utiliza la ruta absoluta del archivo seguida de `--region`. Si vas a usar Impr Pant, revisa antes su asignación en Spectacle. El portal puede solicitar interacción y decide qué opciones ofrece para el puntero.

- `--region` solicita la captura y abre el selector de región. Esc vuelve al editor sin sustituir el proyecto.
- `--capture` solicita la imagen completa que entregue el motor.
- Sin opciones se abre el editor o se muestra la instancia existente.

Para capturar un menú, indica un retardo de cinco segundos, pulsa **Capturar** y abre el menú. Si hay cambios pendientes, resuelve primero el diálogo de guardado. En Wayland el selector del sistema puede cerrar el menú.

## Primer tutorial

1. Abre una imagen, pégala con Ctrl + V o toma una captura.
2. Usa **Paso** para colocar los números. Cada clic añade el siguiente. Al borrar un número se actualizan los demás.
3. Dibuja una flecha arrastrando de la cola a la punta. Con **Mover** arrastra los objetos. Usa la lista derecha para seleccionar elementos superpuestos.
4. Cambia color y grosor. Para confirmar un grosor escrito pulsa Intro. Con Mover, haz doble clic en una anotación de texto para editarla.
5. Usa Ctrl + Z y Ctrl + Mayús + Z para deshacer y rehacer. **Ajustar** devuelve el encuadre completo.
6. Guarda con Ctrl + S para seguir editando o exporta con Ctrl + Mayús + S para compartir la imagen PNG. Ctrl + C copia una imagen plana al portapapeles.

**Privacidad.** El proyecto .docap conserva el fondo y los objetos editables. La herramienta Cubrir dibuja un rectángulo negro. Comprueba el PNG final, incluidas las anotaciones superpuestas, antes de compartir. No entregues un proyecto editable para ocultar datos. Esta versión no certifica el borrado de información sensible.

## Compilación y pruebas

Con CMake 3.21 o posterior, C++20 y Qt 6.4 o posterior con Widgets, Network y Test. Linux requiere también Qt DBus, X11 y Xfixes. Las órdenes completas por plataforma se encuentran en [desktop.yml](../.github/workflows/desktop.yml).

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

Antes de considerar estable la versión, probar el portal real de Plasma, cancelación, dos monitores con escalas distintas, el atajo en conflicto, cursor por monitor y el ZIP en un Windows sin Qt ni Visual Studio. Validar también los dos motores de texto con documentos en castellano.
