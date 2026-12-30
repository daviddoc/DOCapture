# Intercambio de proyectos DOCapture

## Compatibilidad actual

Escritorio 0.24.0 lee versiones internas 1–7. Escribe 5 o 6 para las herramientas anteriores. Si hay anotaciones de Tutorial o Trazos, escribe 7. El identificador de imagen en disco sigue siendo 15. Tutorial usa 16 y Trazos usa 17. El campo de variante de línea codifica estilo + 16 × inicio + 80 × final. Android 0.12.0 lee un subconjunto de 4–6 y sus propias variantes 104 y 105. Android escribe 4 para anotaciones básicas. Las capas de imagen, símbolos y trazos con presión pueden requerir 105. La extensión no identifica la variante.

Conserva el original y guarda una copia con otro nombre al pasar de plataforma. Si solo necesitas mostrar el resultado, exporta y revisa un PNG. El proyecto editable conserva la imagen original bajo las zonas cubiertas.

## Criterios para un formato común futuro

- El lector debe identificar versión, funciones obligatorias y opcionales antes de sustituir el documento. Una función desconocida que afecte al dibujo requiere vista previa de solo lectura o rechazo explícito.
- Separar recursos, capas y texto OCR opcional. Referenciar una sola vez cada imagen compartida. Mantener el orden, la geometría, los grupos y las propiedades de los objetos.
- Limitar dimensiones, número de objetos, datos descomprimidos y memoria total. Validar identificadores, referencias y rutas de recursos antes de usarlos.
- Verificar ida y vuelta con documentos de prueba de ambas plataformas. Incluir capas duplicadas, texto enriquecido, una cobertura opaca, símbolos y presión. Al fallar la lectura o escritura, preservar el trabajo anterior.
- El intercambio no debe descargar modelos, ejecutar contenido, iniciar Studio ni añadir consumo permanente a la bandeja.

Estos criterios son una propuesta de diseño. Esta versión no migra archivos ni cambia el formato en disco.
