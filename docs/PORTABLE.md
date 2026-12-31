# DOCapture 0.33.0 · Una carpeta para dos sistemas

1. Extrae el ZIP conjunto en una carpeta de confianza con permiso de escritura. Si ya tenías la carpeta de Windows, conserva config, projects y captures. Cierra DOCapture desde la bandeja antes de actualizar.
2. En Windows abre DOCapture.exe. En Linux concede permiso de ejecución al binario DOCapture-0.33.0-linux-x86_64 y ábrelo. Necesitas las bibliotecas Qt 6 y los motores Linux correspondientes. El disco debe permitir ejecutar programas.
3. En el primer inicio se importan los ajustes de Windows que ya haya en config. Si hay un perfil personal de Linux, se pregunta antes de copiarlo. Se añaden valores ausentes y perfiles de Studio completos sin sustituir el destino. Windows tiene prioridad inicial cuando ambos aportan la misma clave. Después se usa el último valor guardado desde cualquiera de los sistemas.
4. Guarda los proyectos en projects y exporta las imágenes a captures. Archivo → Recientes de la carpeta portable muestra hasta ocho archivos internos por ruta relativa. Permite borrar la lista. Si cambias la letra o el punto de montaje siguen disponibles.
5. Sal desde la bandeja antes de desmontar o cambiar de equipo. Utiliza una sola sesión por carpeta. La sincronización simultánea entre equipos no está soportada.

## Cómo se activa

Basta un archivo normal llamado portable.ini, incluso vacío, junto a ambos ejecutables. En las descargas individuales puedes crearlo manualmente. El paquete conjunto ya lo incluye. Sin él se conserva el comportamiento anterior de cada sistema. Para volver al perfil anterior cierra la aplicación y renombra el marcador. Los cambios nuevos quedan en config/shared. Los perfiles originales se conservan.

## Qué viaja

- config/shared/capture.ini contiene tema, herramientas, estilos, preferencias de OCR, perfiles y recientes. studio.ini conserva los perfiles de Studio sin dispositivos.
- config/shared/linux.ini y windows.ini separan atajos globales, acción de captura, opciones de Wayland y rutas de motores. Las fuentes y los monitores se eligen en cada equipo.
- config/shared/ocr contiene los modelos adicionales del gestor. La migración verifica los archivos del catálogo y puede necesitar espacio adicional. La carpeta tessdata del paquete sirve como base común si no se elige una ruta explícita. Los ejecutables de Windows no sustituyen a los motores Linux.
- Windows conserva config/recovery y Linux usa config/recovery/linux. Las recuperaciones personales de Linux siguen en el perfil original. Si la importación falla, corrige el archivo o los permisos y vuelve a abrir. Los datos ya copiados se conservan.
- El archivo config/shared/migration.ini registra las decisiones. Para repetir la pregunta de Linux con la aplicación cerrada elimina únicamente la entrada linux de ese archivo.
- Los originales de un proyecto .docap se pueden recuperar bajo las coberturas. Antes de compartir una captura anonimizada, exporta y revisa una imagen plana. No compartas la carpeta completa si contiene documentos, recuperaciones o rutas personales.
