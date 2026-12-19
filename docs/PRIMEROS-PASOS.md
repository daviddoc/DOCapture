# DOCapture 0.7.0 · Prueba de escritorio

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
- Windows utiliza WASAPI en la salida de reproducción predeterminada. En Linux se necesitan `pactl` y `parec` del paquete `pulseaudio-utils` y un servidor PulseAudio o PipeWire con compatibilidad PulseAudio. Esto se aplica también a la AppImage. Si cambias de salida, detén la toma y vuelve a iniciar la vista previa.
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
- Para un atajo global en Plasma, asigna la orden `DOCapture --ocr` a una combinación libre. Si usas AppImage sustituye DOCapture por la ruta del ejecutable. En Windows puedes crear un acceso directo al EXE con el argumento `--ocr`. Selecciona la región y pulsa **Intro** para copiar. Usa **Esc** para cancelar.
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

Linux intenta recuperar las preferencias anteriores cuando aún no hay configuración de DOCapture. El paquete DEB sustituye al anterior y mantiene la orden `DOCA-Capture` como alias. Si usas AppImage, actualiza la ruta del atajo en KDE. En Windows copia las carpetas `config` y `tools` a la nueva carpeta portable si ya las utilizabas. Abre proyectos anteriores con extensión `.docacap` desde el botón **Abrir**.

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

- **Kubuntu**. Para la AppImage x86-64, habilita la ejecución en las propiedades del archivo de Dolphin. Si falta FUSE, ejecuta el archivo con la opción `--appimage-extract-and-run`. La AppImage de prueba se preparó con Qt 6.8.2 sobre Debian 13. El paquete DEB usa las bibliotecas Qt del sistema. Elige un formato.
- **Windows x64**. Descomprime todo el ZIP portable en una carpeta con permiso de escritura. Mantén juntos el ejecutable, las DLL y los subdirectorios. Las preferencias se guardan en `config/capture.ini`. No se requiere instalador de DOCapture.
- **GitHub Actions**. La compilación de Linux genera DEB y TAR.GZ con dependencias de sistema. En Windows descarga el artefacto y extrae también el ZIP interior. La AppImage de prueba se distribuye aparte.

## Capturar desde otra aplicación

En Windows y X11, deja DOCapture abierto o pulsa **A bandeja**. El atajo global de prueba es **Ctrl + Mayús + 7**. Si está ocupado, la casilla se desactiva y aparece un aviso. Cerrar la ventana termina la aplicación.

En KDE Wayland abre las preferencias de atajos de Plasma, añade una orden y asigna la combinación que prefieras. Con el DEB instalado usa `DOCapture --region`. Con AppImage utiliza la ruta absoluta del archivo seguida de `--region`. Si vas a usar Impr Pant, revisa antes su asignación en Spectacle. El portal puede solicitar interacción y decide qué opciones ofrece para el puntero.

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
