# DOCapture 0.33.2 · Una carpeta para dos sistemas

1. Extrae el ZIP conjunto en una carpeta de confianza con permiso de escritura. Si ya tenías la carpeta de Windows, conserva config, projects y captures. Cierra DOCapture desde la bandeja antes de actualizar.
2. En Windows abre DOCapture.exe. En Linux concede permiso de ejecución al binario DOCapture-0.33.2-linux-x86_64 y ábrelo. Necesitas las bibliotecas Qt 6 y los motores Linux correspondientes. El disco debe permitir ejecutar programas.
3. En el primer inicio se importan los ajustes de Windows que ya haya en config. Si hay un perfil personal de Linux, se pregunta antes de copiarlo. Se añaden valores ausentes y perfiles de Studio completos sin sustituir el destino. Windows tiene prioridad inicial cuando ambos aportan la misma clave. Después se usa el último valor guardado desde cualquiera de los sistemas.
4. Guarda los proyectos en projects y exporta las imágenes a captures. Archivo → Recientes de la carpeta portable muestra hasta ocho archivos internos por ruta relativa. Permite borrar la lista. Si cambias la letra o el punto de montaje siguen disponibles.
5. Sal desde la bandeja antes de desmontar o cambiar de equipo. Utiliza una sola sesión por carpeta. La sincronización simultánea entre equipos no está soportada.

## Cómo se activa

El modo portable se activa automáticamente al ejecutar DOCapture en una carpeta con permiso de escritura. Windows conserva siempre la carpeta del lanzador. Ya no necesitas portable.ini: puedes dejar el marcador anterior o quitarlo con la aplicación cerrada. Los nuevos paquetes no lo incluyen. Los cambios quedan en config/shared. Si instalas el binario Linux en una ubicación del sistema sin permiso de escritura y no hay un perfil portable anterior, se utiliza la configuración personal. Para usar deliberadamente el perfil personal de Linux, inicia el binario con --system-profile (usa ese argumento también en los atajos). Los perfiles existentes y las recuperaciones originales se conservan.

## Qué viaja

- config/shared/capture.ini contiene tema, herramientas, estilos, preferencias de OCR, perfiles y recientes. studio.ini conserva los perfiles de Studio sin dispositivos.
- config/shared/linux.ini y windows.ini separan atajos globales, acción de captura, opciones de Wayland y rutas de motores. Las fuentes y los monitores se eligen en cada equipo.
- config/shared/ocr contiene los modelos adicionales del gestor. La migración verifica los archivos del catálogo y puede necesitar espacio adicional. La carpeta runtime/tessdata del paquete sirve como base común si no se elige una ruta explícita. Los ejecutables de Windows no sustituyen a los motores Linux.
- Windows conserva config/recovery y Linux usa config/recovery/linux. Las recuperaciones personales de Linux siguen en el perfil original. Si la importación falla, corrige el archivo o los permisos y vuelve a abrir. Los datos ya copiados se conservan.
- El archivo config/shared/migration.ini registra las decisiones. Para repetir la pregunta de Linux con la aplicación cerrada elimina únicamente la entrada linux de ese archivo.
- Los originales de un proyecto .docap se pueden recuperar bajo las coberturas. Antes de compartir una captura anonimizada, exporta y revisa una imagen plana. No compartas la carpeta completa si contiene documentos, recuperaciones o rutas personales.

## Distribución organizada

En Windows abre DOCapture.exe de la raíz. Es un lanzador nativo que ejecuta runtime/DOCapture-core.exe y termina. Las DLL, herramientas OCR, complementos, licencias y documentación están en runtime. En Linux abre el binario de la raíz. No necesita ejecutar los binarios Windows. Para actualizar desde una versión anterior, extrae primero el nuevo paquete en una carpeta limpia y copia config, captures, projects y cualquier documento que quieras mantener. Conserva los originales de la carpeta antigua. Si configuraste rutas de motores manualmente, revisa Texto y OCR → Motores.

En Opciones de captura puedes desactivar «Guardar capturas confirmadas en captures». Está activa por defecto en el modo portable. Guarda el PNG original tras aceptar una captura (edición, copia, fijado, Lens/OCR y desplazamiento terminado). La acción Guardar sigue abriendo el diálogo de exportación, sin duplicar automáticamente. Las cancelaciones, los fotogramas intermedios y los archivos abiertos no se archivan. Archivo → Abrir carpeta de capturas permite encontrarlos. Desactiva el guardado automático antes de capturar información sensible: los PNG conservan la imagen previa a la edición o anonimización posterior.
