# DOCapture · Plan de producto y desarrollo

**Escritorio 0.26.0 · 30 de diciembre de 2026.** La [guía](PRIMEROS-PASOS.md) recoge las funciones disponibles. Lens incorpora modelos bajo demanda. La captura vertical combina desplazamiento manual, unión automática y revisión. Tutorial y Trazos incorporan símbolos, teclas y marcas vectoriales. Lens añade lectura por columnas, corrección de inclinación y revisión de tablas. Preparar documento incorpora corrección de perspectiva, reducción de sombras y recorte opcional de márgenes en una sola imagen. El [intercambio de proyectos](DOCAP.md) condiciona todas las fases. Se conservan a continuación los objetivos iniciales de producto como referencia.

## Objetivo

Crear un tutorial en una sesión y poder aprovechar sus pasos para un vídeo, un manual ilustrado y una transcripción. La captura rápida debe seguir funcionando aunque el usuario nunca abra Studio ni instale modelos de reconocimiento.

## Recorrido de referencia

Un docente prepara una explicación de cuatro pasos sobre cómo exportar un documento a PDF.

1. Pulsa el atajo global, elige una ventana y comprueba la previsualización. El selector indica si se grabará el cursor.
2. Elige micrófono y sonido del equipo. Comprueba ambos medidores por separado y reproduce una prueba corta. Coloca la webcam circular arriba a la derecha.
3. Inicia la grabación. Marca cada paso con un atajo y añade una flecha en el segundo. Oculta la cámara para mostrar un menú.
4. Al revisar el resultado descubre que la webcam tapaba una opción en el tercer paso. En modo editable la desplaza solo durante ese intervalo.
5. Regraba una frase sobre la reproducción de la pantalla. Escucha ambas tomas, acepta una y conserva la otra como alternativa.
6. Revisa las capturas de los cuatro marcadores, censura datos privados y exporta un vídeo y un manual de cuatro pasos. Puede modificar el orden del manual sin alterar el vídeo.

## Hoja de ruta

| Hito | Alcance | Prueba de salida |
|---|---|---|
| 0.0 · Viabilidad | Contrastar captura, atajos, cursor y permisos en KDE Wayland y Windows. Probar pronto la mezcla audiovisual y la autorización en Android. | Registrar capacidades observadas, latencia y alternativas al denegar permisos. |
| 0.1 · Captura | Bandeja, instancia única, atajo global configurable, monitor, ventana y región. Congelar antes de seleccionar o actualizar en vivo. Retardo, última región, copiar y guardar. | Capturar un menú efímero y una región en dos pantallas con escalas distintas. Cancelar sin modificar el portapapeles. |
| 0.2 · Anotación | Capas, objetos vectoriales, formas, líneas, flechas, texto, resaltado, numeración vinculada, deshacer y rehacer. | Reabrir un proyecto, insertar el paso 2 y comprobar que las instrucciones se renumeran. |
| 0.3 · Composición | Lienzo libre, cuadrícula, unión de imágenes, recorte de franjas, lupa, foco, ajustes de color, efectos, plantillas y censura. | Exportar una composición plana sin recuperar contenido censurado a partir del archivo exportado. |
| 0.4 · Texto | OCR local en español e inglés, preprocesamiento, limpieza por reglas, original, diferencias y propuesta. | Aceptar cambios individuales conservando nombres, cifras y texto fuente. |
| 0.5 · Documentos | Extraer texto digital por regiones, aplicar OCR a escaneos y reconstruir párrafos y columnas. Exportar texto y PDF buscable. | Procesar un PDF mixto sin duplicar palabras y revisar el orden de lectura. La edición tipográfica del PDF original queda para investigación. |
| 0.6 · Grabación | Pantalla, micrófono, sonido del equipo, solo audio, mezcla, pausa, reanudación, marcadores y recuperación. | Validar sincronía y recuperación con el ensayo de Studio. |
| 0.7 · Cámara | Webcam circular y cuadrada, escenas, silencios independientes y anotaciones en directo. | Cambiar composición durante la grabación sin perder audio ni mostrar controles en la salida. |
| 0.8 · Montaje | Pistas editables, recortes, sustitución de voz, cambios de cámara por intervalo y exportación. | Completar el recorrido de referencia hasta la segunda toma. |
| 0.9 · Tutoriales | Transcripción opcional, SRT/VTT, pasos ilustrados, HTML, PDF y Markdown. Biblioteca local y perfiles. | Generar vídeo y manual desde los mismos marcadores. |
| 1.0 · Distribución | Accesibilidad, rendimiento, migración de proyectos, recuperación y pruebas en equipos limpios. | Publicar una matriz de compatibilidad real y reproducir los ensayos en las plataformas admitidas. |

## Decisiones de arquitectura

- Núcleo C++20 con datos de documento independientes de la interfaz. Qt 6 Widgets en escritorio. Evaluar Kotlin y Compose con enlace al núcleo mediante JNI en Android.
- Separar la adquisición de pantalla de la selección, el editor y la exportación. Cada proveedor declara las capacidades disponibles al abrir la sesión. Si el cursor viene incrustado, impedir promesas de edición independiente.
- Windows exclusivamente portable en ZIP x64. Configuración y recursos con rutas relativas. Si la carpeta es de solo lectura, preguntar por otra ubicación antes de guardar. Ninguna integración persistente por defecto.
- Linux con prioridad para KDE Plasma sobre Wayland. Portales y PipeWire, con proveedor X11 aparte. Alternativa de invocación por línea de comandos desde atajos del escritorio. Ejecutable ELF dinámico con Qt del sistema.
- Android por etapas. Primero recibir imágenes y PDF mediante Compartir. Después implementar MediaProjection, ajustes rápidos, captura autorizada y controles táctiles. Verificar micrófono, cámara frontal y reproducción interna por dispositivo. Respetar contenido protegido y revocación del permiso.
- Proyecto gráfico .docap con manifiesto versionado, recursos relativos, objetos, estilos y pasos. Mantener el vídeo editable en una carpeta de sesión para evitar reescribir archivos grandes al cambiar una flecha.
- Studio, OCR y modelos locales cargados bajo demanda. Sin telemetría ni envío automático de capturas. Historial e indexación opcionales. Los originales pueden contener datos sensibles aunque se haya exportado una copia censurada.

## Automatización y entrega

Preparar GitHub Actions por etapas. Primero probar el núcleo y compilar en Windows y Linux. Incorporar Android cuando exista el módulo. Admitir ejecución manual por plataforma. Verificar los paquetes en equipos limpios sin SDK instalado y descargar artefactos de prueba sin publicación automática. Separar las claves de firma del código y de los registros.

Las pruebas automatizadas usarán pantallas y sonidos sintéticos. Los permisos, los atajos globales, la webcam, el audio real y el escalado entre monitores requieren ensayos adicionales en dispositivos físicos.

## Ampliaciones priorizadas tras validar el núcleo

Captura periódica y por cambios, desplazamiento asistido, imágenes fijadas, comparación, biblioteca con búsqueda OCR, perfiles encadenados y búfer retrospectivo voluntario. En Studio se estudiarán teleprónter, zoom suave, reducción de ruido, fondo de webcam y edición mediante transcripción. Evaluar cada función por su utilidad para completar el recorrido de referencia.
