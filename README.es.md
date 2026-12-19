# Folio PDF Toolkit

Herramientas PDF avanzadas para [Folio](https://github.com/dronix69/folio),
el administrador de archivos de Omarchy: unir, dividir, comprimir, extraer
páginas y convertir imágenes a PDF desde el menú contextual o desde su propia
ventana.

Todo se ejecuta localmente. Los documentos nunca se suben, no se recopila
información y los archivos originales nunca se modifican ni reemplazan.

**Idioma:** [English](README.md) | **Español**

![Ventana principal](docs/home.png)

## Herramientas

| Herramienta | Función |
| --- | --- |
| **Unir PDF** | Combina varios PDF en el orden elegido y valida cada documento. |
| **Dividir PDF** | Crea un archivo por página o divide por rangos (`1-5, 8-12`). |
| **Comprimir PDF** | Usa Ghostscript con perfiles Ligero, Recomendado y Máximo. |
| **Extraer páginas** | Conserva las páginas indicadas, en el orden elegido, con vista previa. |
| **Imágenes a PDF** | Convierte JPG, JPEG y PNG a PDF con tamaño, orientación, márgenes y ajuste configurables. |

Todas las herramientas ofrecen progreso real, cancelación, validación de
resultados y prevención de sobrescritura. Si el nombre ya existe, se crea una
variante como `archivo (2).pdf`.

Los PDF dañados o protegidos únicamente con contraseña de propietario se
reparan en una copia temporal mediante Ghostscript. El original nunca se
modifica. Los documentos que requieren contraseña para abrirse se rechazan
con un mensaje.

| Unir PDF | Imágenes a PDF |
| --- | --- |
| ![Unir documentos](docs/merge.png) | ![Imágenes con miniaturas](docs/images.png) |

![Comprimir un documento](docs/compress.png)

## Estado

La versión 0.2.0 incluye la interfaz, el plugin de Folio, las cinco
operaciones, las vistas previas, la integración con Folio, la reordenación
arrastrando archivos, los paquetes para Arch y Debian, la entrada del
lanzador y CI.

Las siguientes herramientas están planificadas en
[docs/architecture.md](docs/architecture.md).

![Extraer páginas](docs/extract.png)

## Requisitos

- Linux con Qt 6.5 o superior, Qt Quick, Qt SVG, CMake 3.21+ y compilador C++17.
- Las dependencias de procesamiento son opcionales:

| Programa | Uso | Arch | Debian/Ubuntu |
| --- | --- | --- | --- |
| `qpdf` | unir, dividir, extraer y validar | `sudo pacman -S qpdf` | `sudo apt install qpdf` |
| `gs` (Ghostscript) | comprimir y reparar PDF dañados | `sudo pacman -S ghostscript` | `sudo apt install ghostscript` |
| `img2pdf` | convertir imágenes sin recomprimir | `sudo pacman -S img2pdf` | `sudo apt install img2pdf` |

Sin `img2pdf`, la herramienta Imágenes a PDF usa un escritor integrado. Este
vuelve a codificar los JPEG y lo informa en la interfaz.

## Compilar y probar

```sh
bin/build
bin/test
```

Las cuatro suites comprueban la interfaz, el contrato del plugin de Folio, el
instalador y las operaciones PDF. Las pruebas generan sus propios documentos
e imágenes e incluyen archivos protegidos, dañados, cancelación, nombres
existentes, vistas previas y una ejecución completa desde QML hasta qpdf.

## Instalación

### Arch Linux

```sh
cd packaging/arch
makepkg -si
```

Instala el programa en `/usr/bin`, el plugin en
`/usr/share/folio/plugins/pdf-toolkit` y la entrada **pdf-toolkit** con su
icono en el menú de aplicaciones. qpdf, Ghostscript e img2pdf son
dependencias opcionales.

### Debian / Ubuntu (Qt 6.5 o superior, p. ej. Debian 13 o Ubuntu 24.10+)

El `.deb` se adjunta en cada [release](https://github.com/dronix69/folio-pdf-toolkit/releases), o puede compilarse desde el checkout del proyecto:

```sh
sudo apt install build-essential debhelper cmake \
  qt6-base-dev qt6-declarative-dev libqt6svg6-dev qt6-pdf-dev \
  qpdf ghostscript img2pdf jq desktop-file-utils
dpkg-buildpackage -us -uc -b
sudo apt install ../folio-pdf-toolkit_0.2.0-1_amd64.deb
```

Instala el programa en `/usr/bin`, el plugin en
`/usr/share/folio/plugins/pdf-toolkit` y la entrada **pdf-toolkit** con su
icono. `qpdf`, Ghostscript e `img2pdf` se recomiendan como dependencias
opcionales; el resto de herramientas funciona aunque falten.

### Instalación para un usuario

Sin root ni paquete del sistema:

```sh
scripts/install.sh
```

Después pulsa **F5** en Folio. Se instala el plugin en
`~/.local/share/folio/plugins/` y la entrada **pdf-toolkit** en el menú de
aplicaciones. Para eliminarlo:

```sh
scripts/uninstall.sh
```

### CMake

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
sudo cmake --install build
```

## Usar sin Folio

```sh
./build/folio-pdf-toolkit
./build/folio-pdf-toolkit --tool merge a.pdf b.pdf
./build/folio-pdf-toolkit --deps
./build/folio-pdf-toolkit --items
```

Los archivos enviados con `--tool` aparecen cargados en la ventana. La carpeta
y el nombre de salida se sugieren a partir del primer archivo. Solo se
mantiene una ventana abierta: una segunda ejecución entrega la herramienta y
los archivos a la ventana existente.

## Integración con Folio

Folio no carga código del plugin. Ejecuta sus comandos y procesa el JSON que
imprimen. Este plugin añade:

- una entrada **PDF Toolkit** o **Herramientas PDF** en el clic derecho;
- un submenú con las cinco herramientas;
- los archivos seleccionados ya cargados al abrir una herramienta;
- ninguna sección adicional en la barra lateral.

Si falta `img2pdf`, solo se oculta esa herramienta; el resto continúa
disponible.

## Documentación

- [Arquitectura](docs/architecture.md)
- [API de plugins de Folio](docs/plugin-api.md)
- [Instalación](docs/installation.md)
- [Desarrollo](docs/development.md)
- [Changelog](CHANGELOG.md)

## Licencia

MIT. qpdf, Ghostscript e img2pdf se ejecutan como programas independientes y
conservan sus propias licencias.
