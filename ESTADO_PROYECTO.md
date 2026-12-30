# DOCapture · Estado del proyecto

**30 de diciembre de 2026 · Escritorio 0.26.1 · Android 0.12.0 en pausa**

Actualizar este archivo en cada versión junto con CMakeLists.txt y la guía de uso. Al retomar, contrastar las ramas, los cambios y las pruebas con este documento. La referencia de desarrollo es desktop/0.26.1. Parte de desktop/0.26.0, commit 3030ec615ba9fcaa0f686af6eaf5bc735acec924, PR #6. Al iniciar esta entrega main seguía en 0.19.1 con seis borradores encadenados.

## Alcance

C++20 y Qt 6.8 o posterior. Binario Linux dinámico x86-64 sin AppImage y Windows x64 portable. Inicio en bandeja, carga diferida y procesamiento local. Entorno prioritario Kubuntu, Plasma y Wayland. Mantener congeladas las funciones nuevas mientras se estabiliza la distribución. Android Java se mantiene separado. Consultar [primeros pasos](docs/PRIMEROS-PASOS.md) y [formato editable](docs/DOCAP.md).

## Correcciones de 0.26.1

- src/main.cpp conserva la serie de desplazamiento hasta confirmar el cambio. Cancelar o fallar el guardado vuelve a la revisión. Cancelar la propia vista previa descarta la serie.
- src/recovery.h guarda la última revisión solicitada durante una escritura, con una sola página en espera. El hilo termina las escrituras sin depender de eventos pendientes de la interfaz. Limpiar invalida la generación completa. Sigue existiendo un intervalo entre la edición y la solicitud de copia.
- src/lenstable.h protege el cierre por botón, Escape y aspa. Cancelar permite volver a editar o exportar. Guardar correctamente en CSV o Markdown desactiva el aviso hasta la siguiente edición.
- El formato .docap y sus copias de recuperación conservan la imagen original. Para difundir material con datos personales, cubrir con relleno opaco, exportar un PNG aplanado y verificarlo antes de compartir. No distribuir el editable.

## Verificación

Compilación incremental local con GCC y MinGW UCRT64, reutilizando objetos sin cambios de 0.26.0. Linux con Qt offscreen, 18 ejecuciones correctas. El editor superó 64 casos y los dos de pantallas se ejecutaron aparte con sus configuraciones virtuales. Se probó Tesseract en español. La nueva prueba verificaciones/audit_probe.cpp se registra como audit-regressions en CTest. Incluye cancelación y reintento de captura, escrituras seguidas al salir, limpieza y cierre de tablas. El fallo físico de escritura no se simuló.

RSS de una ejecución en MiB, en orden de inicio, editor vacío, imagen 4K, vuelta a bandeja y diez ciclos.

| Versión | Inicio | Editor | 4K | Retorno | 10 ciclos |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0.26.0 | 20,9 | 38,3 | 69,8 | 35,6 | 35,9 |
| 0.26.1 | 21,0 | 38,3 | 69,8 | 35,5 | 35,9 |

Windows portable incluye OCR español e inglés. Verificados 146 archivos PE x64 y 21 396 referencias internas, sin símbolos ausentes entre módulos incluidos. Falta ejecutar en Windows real y probar en Plasma Wayland con varias escalas, permisos de captura y bandeja reales.

## Próxima fase 0.27.0

Revisar la cadena de PR antes de integrar. La ejecución 52772374209 falló en ambos trabajos y no se ha determinado la causa. Revisar Actions, conseguir compilaciones limpias y equiparar el OCR del paquete automático de Windows al local. Verificar licencias y versiones de bibliotecas antes de publicar. Después revisar interfaz, accesibilidad, estabilidad y memoria antes de plantear 1.0.
