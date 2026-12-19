# Installation

## Dependencies

The toolkit is one binary plus the programs it runs. Install what you need;
missing ones only disable their tool.

**Arch Linux**

```sh
sudo pacman -S --needed qpdf ghostscript img2pdf
sudo pacman -S --needed qt6-base qt6-declarative qt6-svg cmake gcc
```

**Debian / Ubuntu (Qt 6.5 or newer, e.g. Debian 13 or Ubuntu 24.10+)**

The `.deb` is attached to every GitHub Release, or it can be built from
the source root:

```sh
sudo apt install build-essential debhelper cmake \
  qt6-base-dev qt6-declarative-dev libqt6svg6-dev qt6-pdf-dev \
  qpdf ghostscript img2pdf jq desktop-file-utils
dpkg-buildpackage -us -uc -b
sudo apt install ../folio-pdf-toolkit_0.2.0-1_amd64.deb
```

`dpkg-buildpackage -b` runs the four test suites during the build, and the
package installs the same files as the Arch and CMake installs. qpdf,
Ghostscript and img2pdf are in `Recommends`; install them with
`apt install folio-pdf-toolkit` or skip them with `--no-install-recommends`.

Check what this machine has:

```sh
./build/folio-pdf-toolkit --deps | jq
```

The window shows the same answer, with the install command for this
distribution when something is missing.

`img2pdf` is optional: without it, Images to PDF uses the built-in writer,
which draws the pages and encodes JPEGs again. The window says so before the
operation starts.

## Build

```sh
bin/build
bin/test
```

## Install for one user (no root)

```sh
scripts/install.sh
```

This writes one folder:

```
~/.local/share/folio/plugins/pdf-toolkit/
├── manifest.json
├── items            the poll: which tools can run here
├── launch           starts the window for an action or a row
├── toolkit          the program
├── icons/
└── i18n/
```

It also writes `~/.local/share/applications/folio-pdf-toolkit.desktop` (its
`Exec` names the copy inside the plugin's folder) and the icon in
`~/.local/share/icons/hicolor/scalable/apps/`, so **pdf-toolkit** shows up in
the application menu. Every file is owned by you and writable by no one
else, which Folio checks before it runs anything. Press **F5** in Folio
afterwards. The script replaces
a running binary by renaming a copy over it, so a window that is already open
doesn't block the update; it keeps running the old one until you close it.

If your Folio keeps plugins somewhere else (a package install, a checkout),
point Folio at this folder while developing:

```sh
FOLIO_PLUGINS_PATH=$HOME/.local/share/folio/plugins folio
```

## Install as a package (system wide)

**Arch Linux**

```sh
cd packaging/arch
makepkg -si
```

`checkdepends` are only needed to build; at run time qpdf, Ghostscript and
img2pdf are `optdepends`.

**Any distribution, with CMake**

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
sudo cmake --install build
```

`cmake --install` puts everything where a package would:

| File | Destination |
| --- | --- |
| `folio-pdf-toolkit` | `/usr/bin/` |
| `folio-pdf-toolkit.desktop` | `/usr/share/applications/` |
| `folio-pdf-toolkit.svg` | `/usr/share/icons/hicolor/scalable/apps/` |
| `manifest.json`, `items`, `launch`, `icons/`, `i18n/` | `/usr/share/folio/plugins/pdf-toolkit/` |

Everything belongs to `root` and is writable by nobody else. The Debian
package uses this same layout.

## Uninstall

```sh
scripts/uninstall.sh                    # the user install, launcher entry included
sudo rm -rf /usr/share/folio/plugins/pdf-toolkit   # a package's plugin folder
```

Documents are never touched by either.

## Troubleshooting

**The PDF Toolkit submenu doesn't appear.**
Select a PDF or pictures first: the submenu only shows for the kinds of file
it can work on, and it withdraws if no tool can run at all. Then run `folio` from a terminal and read what it says; it
writes plugin problems to standard error (the journal). The usual causes: the
folder or a file is writable by group or others (`chmod -R go-w`),
`manifest.json` is not valid JSON, or `items` is not executable.

**A tool says "Needs …".**
That program is not on `PATH`. Install it and press F5, or restart the
window; the command to use is shown in the tool's panel.

**A document Folio shows is called damaged.**
Some PDFs (bank statements, invoices) are malformed or carry only an owner
password, and qpdf can't read them. The toolkit then makes a clean temporary
copy with Ghostscript; install `ghostscript` if it is missing. The original
is never modified.

**A short record of launches.**
`~/.local/state/folio-pdf-toolkit/launch.log` keeps the last 200 launches as
one line each: the time, the tool and how many files Folio passed — never
their names. It is only for support and can be deleted at any time.

**"PDF Toolkit isn't installed."**
The plugin's `toolkit` file is missing and `folio-pdf-toolkit` is not on
`PATH`. Re-run `scripts/install.sh`.

**The window shows an old version.**
The installed copy of the binary is a copy, not a link: build, then run
`scripts/install.sh` again.

**Wrong language.**
The toolkit follows Folio's language (`FOLIO_LANGUAGE`), then Omarchy's
(`~/.config/omarchy/language`), then the desktop's locale. Restart the window
after changing it; Folio's own texts follow the desktop at once.
