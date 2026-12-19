# Folio PDF Toolkit

**Language:** [English](README.md) | [Español](README.es.md)

Advanced PDF tools for [Folio](https://github.com/dronix69/folio), Omarchy's file
manager: merge, split, compress, extract pages and turn pictures into a PDF,
from the right-click menu or from a window of its own.

Everything happens on this machine. Documents are never uploaded, nothing is
collected, and the original files are never modified or replaced.

![The toolkit's window](docs/home.png)

## The five tools

| Tool | What it does |
| --- | --- |
| **Merge** | Joins any number of PDFs in the order you set, checks every document first, and refuses protected or damaged files. |
| **Split** | One file per page, or one file per range (`1-5, 8-12`), named from the document's name. |
| **Compress** | Ghostscript in safe mode with *Light*, *Recommended* or *Maximum*, showing the final size and how much was saved; it says so when the result isn't smaller. |
| **Extract pages** | Keeps the pages you list, in the order you list them (`3, 1-2`), as a new document, with page previews you can click. |
| **Images to PDF** | Puts JPG, JPEG and PNG pictures on A4, Letter, Oficio or their own size, with orientation, margins and either kept proportions or filling the page. |

All five: real progress (not a spinner pretending), cancellation, no
overwriting — an existing name gets ` (2)` — and the result is validated with
`qpdf --check` and its page count before it is offered.

Documents that are damaged, or protected only by an owner password (bank
statements and invoices often are), are first rewritten into a clean
temporary copy by Ghostscript, because qpdf refuses to read them; the
original is never touched. A document that needs a password to *open* is
refused with a message saying so.

| Merge | Images to PDF |
| --- | --- |
| ![Merging two documents](docs/merge.png) | ![Pictures with thumbnails](docs/images.png) |

![Compressing a document](docs/compress.png)

## Status

Stages 1 to 5 of the plan in [docs/architecture.md](docs/architecture.md) are
done: the interface, the plugin, the five operations, page previews, the
installed run in Folio, the Arch and Debian packages, the launcher entry and
CI.

The next tools are listed in [docs/architecture.md](docs/architecture.md).

![Extracting pages, with previews](docs/extract.png)

## Requirements

- Linux with Qt 6.5 or newer (Qt Quick, Qt SVG), CMake 3.21+ and a C++17 compiler.
- One program per operation, all optional: the toolkit starts without them and
  shows the command that installs each one here.

| Program | Used by | Arch | Debian/Ubuntu |
| --- | --- | --- | --- |
| `qpdf` | merge, split, extract, checking results | `sudo pacman -S qpdf` | `sudo apt install qpdf` |
| `gs` (Ghostscript) | compress, repair damaged documents | `sudo pacman -S ghostscript` | `sudo apt install ghostscript` |
| `img2pdf` | images to PDF, lossless | `sudo pacman -S img2pdf` | `sudo apt install img2pdf` |

Without `img2pdf`, Images to PDF still works through a built-in writer, which
draws each page and therefore encodes JPEGs again. The window says so before
you start; install `img2pdf` to keep the pictures exactly as they are.

## Build and test

```sh
bin/build     # cmake + make into build/
bin/test      # the four suites: interface, plugin contract, installer, operations
```

The installer test runs `scripts/install.sh` into a throwaway folder and
checks the files, the permissions Folio demands, the poll and uninstall. The
operation tests generate their own PDFs and pictures, and cover merging,
splitting, extracting in a chosen order, compressing, pictures (including A4
orientation), protected and damaged files, names that already exist, originals
left untouched, temporary folders left behind, cancellation, page previews,
and one run driven through the real window: QML → controller → qpdf → saved
file.

## Install

### Arch Linux

```sh
cd packaging/arch
makepkg -si
```

This installs the program in `/usr/bin`, the plugin in
`/usr/share/folio/plugins/pdf-toolkit`, and the **Folio PDF Toolkit** entry
with its icon in your application launcher. qpdf, Ghostscript and img2pdf
stay optional (`optdepends`): install the ones you need.

### Debian / Ubuntu (Qt 6.5 or newer, e.g. Debian 13 or Ubuntu 24.10+)

The `.deb` is attached to the latest [release](https://github.com/dronix69/folio-pdf-toolkit/releases), or it can be built from the source checkout:

```sh
sudo apt install build-essential debhelper cmake \
  qt6-base-dev qt6-declarative-dev libqt6svg6-dev qt6-pdf-dev \
  qpdf ghostscript img2pdf jq desktop-file-utils
dpkg-buildpackage -us -uc -b
sudo apt install ../folio-pdf-toolkit_0.2.0-1_amd64.deb
```

This installs the program in `/usr/bin`, the plugin in
`/usr/share/folio/plugins/pdf-toolkit` and the **pdf-toolkit** entry with its
icon in your application launcher. qpdf, Ghostscript and img2pdf are
recommended optional dependencies; the remaining tools work without them.

### Any distribution, for one user

With no root and no package:

```sh
scripts/install.sh
```

Then press **F5** in Folio. It installs one folder, `pdf-toolkit`, among your
plugins (`~/.local/share/folio/plugins/`), with the program inside it, plus
the **pdf-toolkit** entry in your application launcher (under P, or search
"pdf") and its icon. `scripts/uninstall.sh` removes all of it, and
nothing else.

## Using it without Folio

```sh
./build/folio-pdf-toolkit                      # the window
./build/folio-pdf-toolkit --tool merge a.pdf b.pdf
./build/folio-pdf-toolkit --deps               # what is installed, as JSON
./build/folio-pdf-toolkit --items              # the plugin's rows, as JSON
```

Files passed with `--tool` arrive already chosen in the window; the destination
folder and name are suggested from the first file. Only one window is open at
a time: a second launch hands its tool and files to the window already there
and raises it, so the files can't land in a window you aren't looking at.

## How it plugs into Folio

Folio never loads a plugin's code: it runs commands and reads the JSON they
print. This plugin uses that interface as documented, with nothing invented:

- one **PDF Toolkit** entry in the right-click menu (Herramientas PDF), a
  submenu with the five tools, translated into the language Folio is showing,
  with the selected files already loaded when a tool opens;
- nothing in the sidebar: the tools are reached from the files themselves;
- no `requires`, so a missing `img2pdf` hides one tool's entry instead of the
  whole plugin, and the window explains how to install it.

Details and the evidence are in [docs/plugin-api.md](docs/plugin-api.md).

## Documentation

- [docs/architecture.md](docs/architecture.md) — layers, decisions, security.
- [docs/plugin-api.md](docs/plugin-api.md) — what Folio's plugin interface
  offers, verified against its source, and how this plugin uses it.
- [docs/installation.md](docs/installation.md) — dependencies, install,
  uninstall, troubleshooting.
- [docs/development.md](docs/development.md) — the code, the tests, and how to
  add a tool.

## License

MIT, for this program. It runs qpdf, Ghostscript and img2pdf as separate
programs; their own licences stay theirs.
