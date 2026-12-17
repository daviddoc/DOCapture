# DOCA Capture 0.3.0 · Prueba de escritorio

Versión experimental con Qt 6. El [plan](PLAN.md) y el [diseño de Studio](STUDIO.md) describen también funciones futuras. La aplicación de escritorio incluye captura fija y edición. Todavía no graba pantalla, micrófono ni cámara.

## Novedades de 0.3.0

**Compatibilidad.** Esta versión lee los proyectos de 0.1 y 0.2. Al guardar escribe la versión 2 del formato .docacap. Si necesitas seguir abriendo un documento en una versión anterior, guarda la nueva edición con otro nombre.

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
| L | Mostrar u ocultar la lupa |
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
- **Windows x64**. Descomprime todo el ZIP portable en una carpeta con permiso de escritura. Mantén juntos el ejecutable, las DLL y los subdirectorios. Las preferencias se guardan en `config/capture.ini`. No se requiere instalador de DOCA.
- **GitHub Actions**. La compilación de Linux genera DEB y TAR.GZ con dependencias de sistema. En Windows descarga el artefacto y extrae también el ZIP interior. La AppImage de prueba se distribuye aparte.

## Capturar desde otra aplicación

En Windows y X11, deja DOCA abierto o pulsa **A bandeja**. El atajo global de prueba es **Ctrl + Mayús + 7**. Si está ocupado, la casilla se desactiva y aparece un aviso. Cerrar la ventana termina la aplicación.

En KDE Wayland abre las preferencias de atajos de Plasma, añade una orden y asigna la combinación que prefieras. Con el DEB instalado usa `DOCA-Capture --region`. Con AppImage utiliza la ruta absoluta del archivo seguida de `--region`. Si vas a usar Impr Pant, revisa antes su asignación en Spectacle. El portal puede solicitar interacción y decide qué opciones ofrece para el puntero.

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

**Privacidad.** El proyecto .docacap conserva el fondo y los objetos editables. La herramienta Cubrir dibuja un rectángulo negro. Comprueba el PNG final, incluidas las anotaciones superpuestas, antes de compartir. No entregues un proyecto editable para ocultar datos. Esta versión no certifica el borrado de información sensible.

## Texto

OCR procesa la imagen visible a resolución original, con las anotaciones, mediante Tesseract. Elige un idioma instalado. Texto PDF extrae texto digital mediante pdftotext. Un PDF escaneado requiere abrir una imagen de la página y ejecutar OCR. La propuesta modifica guiones y saltos de línea, por lo que conviene compararla con el original antes de copiar.

En Kubuntu los componentes opcionales son `tesseract-ocr`, `tesseract-ocr-spa`, `tesseract-ocr-eng` y `poppler-utils`. En Windows se buscan los ejecutables y sus dependencias en la carpeta tools junto a DOCA o en PATH. Los motores externos son opcionales y se ejecutan localmente.

## Compilación y pruebas

Con CMake 3.21 o posterior, C++20 y Qt 6.4 o posterior con Widgets, Network y Test. Linux requiere también Qt DBus, X11 y Xfixes. Las órdenes completas por plataforma se encuentran en [desktop.yml](../.github/workflows/desktop.yml).

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

Antes de considerar estable la versión, probar el portal real de Plasma, cancelación, dos monitores con escalas distintas, el atajo en conflicto, cursor por monitor y el ZIP en un Windows sin Qt ni Visual Studio. Validar también los dos motores de texto con documentos en castellano.
