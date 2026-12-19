# DOCapture Studio · Especificación de grabación y ensayo

[Plan general](PLAN.md) · La versión 0.7 incluye vídeo compuesto, mezcla de voz y equipo, medidores de pico, modo solo audio y pistas WAV opcionales. Consulta la [guía de uso](PRIMEROS-PASOS.md). El resto de este documento describe objetivos de diseño y ensayos pendientes.

## Dos formas de trabajar

**Rápida.** Componer pantalla, cámara, anotaciones y audio durante la sesión. Al detener, finalizar el archivo y ofrecer reproducir, guardar o descartar. Advertir antes de grabar que la posición de la cámara quedará integrada en la imagen.

**Editable.** Guardar pantalla limpia, cámara, micrófono y sonido interno por separado con sus tiempos de inicio y fin. Mantener el montaje en un manifiesto. Permitir reabrir el proyecto sin disponer de los dispositivos originales. Exportar una mezcla reproducible en un reproductor convencional.

## Preparación

1. Elegir pantalla, ventana, región, cámara o solo audio. Mostrar el nombre real de la fuente y el encuadre final.
2. Elegir sin audio, voz, equipo o ambas fuentes. Mostrar dos medidores antes de mezclar. Si una fuente no está disponible, identificarla y dejar elegir otra. No cambiar de micrófono automáticamente.
3. Activar cámara de forma explícita. Elegir círculo, cuadrado, rectángulo o esquinas redondeadas. Recortar sin deformar. Guardar centro y tamaño relativos al lienzo, borde, espejo, sombra y margen. Separar el espejo de la vista previa del aplicado a la salida.
4. Ofrecer diez segundos de prueba con reproducción y borrado. Advertir si una pista seleccionada permanece muda o satura.
5. Mostrar cuenta atrás opcional y estado de grabación visible. Usar otro monitor o la bandeja si el sistema no permite excluir la barra flotante. En ese caso mostrarlo en la prueba.

## Durante la sesión

| Acción | Resultado esperado |
|---|---|
| Pausar y reanudar | Detener la incorporación de muestras de todas las fuentes y descontar la pausa una sola vez. |
| Silenciar una fuente | Dejar de guardar su contenido mientras esté silenciada, incluso en los originales editables. Mantener la referencia temporal. |
| Apagar la webcam | Detener la adquisición y registrar un intervalo vacío. Distinguir esta acción de ocultar una capa durante el montaje. |
| Marcar paso | Asociar tiempo, fotograma, título y descripción al mismo identificador estable. Numerar según orden de presentación. |
| Marcar error | Señalar un instante para revisión y conservar el material. |
| Cambiar escena | Grabar el cambio de composición con su instante. Conservar las pistas activas autorizadas. |
| Revocar captura | Detener adquisición, cerrar pistas y ofrecer recuperar el material válido. |
| Perder dispositivo | Avisar, anotar la incidencia y permitir continuar con las demás fuentes o detener. |

Escenas iniciales propuestas para presentación, pantalla con cámara, pantalla sola y demostración con locutor al lado. Aplazar el cambio automático de esquina hasta comprobar que ayuda a seguir el contenido.

## Motor audiovisual

- Probar Windows Graphics Capture y WASAPI de retorno en Windows. En Linux probar el portal ScreenCast, PipeWire y monitor de salida. En Android verificar MediaProjection y AudioPlaybackCapture con contenido permitido. Usar FFmpeg como candidato para codificar y multiplexar tras revisar la distribución de códecs.
- Tomar un reloj monotónico como referencia común. Conservar las marcas de tiempo originales y normalizar al inicio de sesión. Registrar tiempos del proyecto en microsegundos enteros. Ajustar la deriva de audio gradualmente mediante remuestreo y medir los fotogramas perdidos.
- Separar captura, mezcla, previsualización, codificación y escritura con colas acotadas. Bajo carga reducir primero la previsualización. Avisar de pérdida de muestras o cuadros y registrar el motivo.
- Ensayar audio interno y de micrófono a 48 kHz, con ganancias independientes, protección de picos y reducción opcional del fondo al hablar. Usar auriculares para evitar que el micrófono vuelva a recoger la salida durante las pruebas.
- Escribir segmentos recuperables con fotograma clave al inicio. Actualizar el manifiesto mediante sustitución atómica al cerrar cada segmento. Vigilar el espacio libre. Conservar los segmentos hasta verificar la exportación.
- Carpeta de sesión propuesta con manifest.json, media/, markers/, edits/ y previews/. Guardar identificadores, rutas relativas, tiempos, interrupciones y versiones de esquema. No incluir medios privados en los registros de diagnóstico.

## Narración posterior y montaje

Seleccionar un intervalo, escuchar tres segundos de contexto, silenciar la voz de referencia durante la nueva toma y mantener el sonido del equipo a volumen ajustable. Ofrecer escucha A/B, repetir, aceptar o cancelar. Si la voz excede el intervalo, permitir ampliar el intervalo o repetir. Evitar recortes de palabras sin revisión.

Los cortes se aplican a todas las pistas vinculadas. Recalcular marcadores y subtítulos sobre el montaje. Si un corte elimina un marcador, identificarlo para revisión. Permitir sustituir la imagen de un paso sin modificar el vídeo.

Antes de exportar, revisar imágenes de los pasos, audio, texto reconocido y subtítulos. Aplicar censura final también a miniaturas y texto derivado. Separar claramente la entrega pública del proyecto editable.

## Ensayo de aceptación

Objetivos iniciales para escritorio. Se registrará el resultado real por equipo.

| Prueba | Procedimiento | Criterio propuesto |
|---|---|---|
| Sincronía | Grabar 30 min a 1080p30 con cámara 720p. Usar destello y pulso sonoro simultáneos al inicio y cada cinco minutos. | Desfase absoluto de pantalla y audio interno ≤ 80 ms en cada punto. Comparar por separado palmada visible y micrófono. |
| Pausas | Hacer tres pausas de 10 s y una de 60 s. | Duración final dentro de 250 ms del tiempo activo. Sin muestras de las pausas. |
| Mezcla | Alternar solo voz, solo equipo, ambos y silencio. Inspeccionar originales y mezcla. | Cada pista contiene únicamente las fuentes autorizadas en cada intervalo. |
| Cámara | Mover el círculo, cambiar a cuadrado y ocultarlo en el montaje. | Sin deformación. Pantalla original completa, sin cámara incrustada en modo editable. |
| Fallo | Interrumpir el proceso en una sesión de prueba y volver a abrir. | Recuperación de todos los segmentos cerrados. Informar del intervalo perdido. |
| Regrabación | Sustituir una frase de cinco segundos, comparar y deshacer. | El resto de pistas conserva duración y sincronía. |
| Reposo | Cerrar Studio y realizar una captura rápida. | Cámara y micrófono liberados. Sin codificador activo. |

Recoger versión del sistema, backend, resolución, frecuencia, CPU, GPU, memoria máxima, espacio por minuto, pérdidas, desfase y resultado. Registrar como pendiente cualquier capacidad que no se haya probado en hardware real.
