# Changelog

## Unreleased

### Added

- Debian package (`debian/`): installs the binary, Folio plugin, launcher
  entry and icon from `dpkg-buildpackage -us -uc -b`, with qpdf, Ghostscript
  and img2pdf recommended as optional runtime programs.
- Debian 13 job in CI that builds the package, runs the test suites,
  validates it with `lintian` and checks its contents with
  `tests/debian_package.sh`.

## 0.1.0 — 2026-12-14

First release.

### Added

- **Window** (Qt Quick, compiled into one binary) with the five tools, the
  Omarchy theme, Spanish and English, and a dependency panel that names any
  missing program and the command that installs it.
- **Merge PDFs**, **Split PDF** (per page or by ranges), **Compress PDF**
  (Light / Recommended / Maximum, with final size and reduction), **Extract
  Pages** (in the order you write them, with page previews you can click) and
  **Images to PDF** (A4, Letter, Oficio or original size; orientation,
  margins, kept proportions or stretch; thumbnails).
- **Folio plugin**: a **PDF Toolkit** submenu in the right-click menu
  (Herramientas PDF) listing the five tools; the selected files open already
  loaded in the tool. No sidebar section.
- One window at a time: a second launch hands its tool and files to the open
  window and raises it.
- Damaged PDFs and documents locked only with an owner password are rewritten
  into a clean temporary copy by Ghostscript before qpdf reads them; the
  original is never modified. Documents that need a password to open are
  refused with a message.
- Progress parsed from qpdf and Ghostscript, cancellation, private temporary
  folder next to the destination, results validated with `qpdf --check` and
  their page count, and no overwriting (an existing name gets ` (2)`).
- Built-in picture writer when `img2pdf` is not installed (labelled, because
  it encodes JPEGs again).
- Install for one user with `scripts/install.sh` (one folder in Folio's
  plugins, no root) and system-wide installation through CMake.
- Arch packaging (`packaging/arch/PKGBUILD`), desktop entry and icon.
- Tests: catalogs and interface, plugin contract against Folio's documented
  interface, the user installer (files, permissions, poll, uninstall), and 21
  processing tests that generate their own PDFs and pictures, including one
  run driven through the real window.
- GitHub Actions workflow building and testing in an Arch container.

### Known limitations

- Reordering is available by dragging files, with the ↑ and ↓ buttons as a
  keyboard-friendly alternative.
- Only English and Spanish.
- Encrypted documents that need a user password can only be refused, not
  unlocked.
- Rotate, delete, reorder pages, PDF to images, watermarks and metadata are
  planned for later.
