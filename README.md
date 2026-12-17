# DOCapture

Captura y anotación de pantalla para Windows portable y Linux con Qt 6. La versión 0.7.0 permite seleccionar texto sobre una imagen con DOCapture Lens mediante **Ctrl + Mayús + T**. Guarda proyectos en `.docap` y abre también archivos anteriores `.docacap`.

- [Primeros pasos, atajos y configuración de OCR](docs/PRIMEROS-PASOS.md)
- [Plan de desarrollo](docs/PLAN.md)
- [Diseño de DOCapture Studio](docs/STUDIO.md)
- [Compilaciones de escritorio](../../actions/workflows/desktop.yml)

## Prueba rápida

Pulsa **Ctrl + Mayús + R** para abrir Studio. Elige una fuente y activa el micrófono, el sonido del equipo o ambos. Puedes integrar la cámara, guardar pistas WAV independientes o grabar solo audio. Comprueba la vista previa antes de grabar. Consulta las [instrucciones de Studio](docs/PRIMEROS-PASOS.md) para recortar una zona y guardar el vídeo.

Usa `DOCapture --ocr` para seleccionar una región y copiar el texto con Intro. En el visor PDF puedes seleccionar texto digital o exportar una copia buscable de las páginas escaneadas. La exportación aplica OCR a imágenes de las páginas y no conserva los elementos interactivos.

Abre un PDF con **Ctrl + Mayús + O**, arrastra sobre una ilustración y pulsa **Enviar al editor**. Añade flechas y pasos numerados. Guarda el proyecto en formato editable `.docap` o exporta la composición como PNG.

El visor y la extracción de texto digital funcionan con Qt PDF. El reconocimiento local necesita Tesseract y los idiomas que quieras usar. Para conservar las columnas o extraer las imágenes incrustadas instala Poppler. El documento original permanece intacto.

## Compilación local en Linux

Con un compilador C++20, CMake 3.21 o posterior, Ninja, Qt 6.8 o posterior y las dependencias de escritorio disponibles en Debian 13 puedes ejecutar lo siguiente.

```bash
sudo apt install build-essential cmake ninja-build qt6-base-dev qt6-multimedia-dev qt6-pdf-dev qt6-qpa-plugins libxfixes-dev libx11-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
./build/DOCapture
```

En Windows se distribuye únicamente el ZIP portable de GitHub Actions. El flujo de compilación incluye una prueba de arranque con las bibliotecas de la carpeta portable.

En Linux, instala `pulseaudio-utils` para capturar la salida de sonido. Están pendientes la edición multipista dentro de Studio y la versión de Android.
