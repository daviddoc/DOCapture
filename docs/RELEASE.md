DOCapture 0.37.0 · Rendimiento al volver a la bandeja

- Al cerrar el editor se esperan 120 ms antes de comprimir las imágenes. Si vuelves enseguida, se cancela el trabajo pendiente.
- Las capturas con muchas filas idénticas se compactan antes de comprimir. En imágenes difíciles de comprimir se prueban ocho muestras para evitar trabajo inútil.
- Se conservan los píxeles, las capas y el historial de deshacer y rehacer. El formato .docap no cambia.
- En una carpeta portable compartida, actualiza cada sistema por separado.
