# Development

## Where things are

```
src/
  main.cpp          command line, window, headless answers
  catalog.*         translations (Folio's i18n format)
  theme.*           Omarchy's colors.toml, accent text colour
  dependencies.*    qpdf, Ghostscript, img2pdf on this machine
  tools.*           the five tools: id, icon, texts, programs they need
  items.*           what the plugin's poll prints
  iconimage.*       SVGs drawn in a theme colour
  pdfpages.*        page previews drawn by Qt PDF, cached
  toolcontroller.*  validation of a request, the plan, the result
  processing/
    pages.*         "1-5, 8" in either direction
    commands.*      argument lists, names, page sizes
    inspect.*       is it really a PDF or a picture, how many pages, whether
                      it needs a password or is damaged
    runner.*        steps, progress, cancellation, one at a time
    pictures.*      the built-in picture writer (img2pdf's fallback)
ui/
  Main.qml          the five cards, picking a tool
  views/            one file per tool: files, options, run panel
  components/       cards, lists, fields, choices, progress, output
  format.js         sizes, file names, file URLs
plugin/             exactly what Folio installs
tests/              three suites, no network, no screen
docs/               architecture, interface notes, installation, this file
```

## Build and test

```sh
bin/build
bin/test
```

Four suites:

1. **`toolkit_tests`** (Qt Test, headless) — the catalogs have the same keys,
   `es-MX` falls back to `es`, dependencies are reported honestly, the plugin's
   rows are stable and offer only what works, the theme parser reads and falls
   back.
2. **`plugin_contract.sh`** — the manifest is interface 1, the permissions are
   ones Folio accepts, `items` and `launch` are executable, the payload answers
   valid JSON within 1 MB with and without the program, `FOLIO_LANGUAGE`
   changes the rows' names, and no action names Split.
3. **`install_contract.sh`** — runs `scripts/install.sh` into a temporary
   `XDG_DATA_HOME`, checks that Folio would accept the installed folder's
   permissions, that the installed poll answers in the Folio language, that
   the installed program runs, and that `uninstall.sh` removes it all.
4. **`processing_tests`** (Qt Test, offscreen) — page and range parsing,
   argument lists (including paths with spaces and the Ghostscript safety
   flags), real PDFs and pictures, every operation end to end, protected and
   damaged documents, an existing name, originals untouched, no temporary
   folder left behind, cancellation, A4 orientation, page previews, and one
   run through the real window: QML → `ToolController` → qpdf → saved file.

Test documents and pictures are generated in a temporary folder; nothing
touches your files.

## The window without a screen

Useful in a build machine, and for the documentation's screenshots:

```sh
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software \
PDF_TOOLKIT_SCREENSHOT=$PWD/docs/home.png \
FOLIO_LANGUAGE=es-MX ./build/folio-pdf-toolkit

# A tool, with files, waiting longer for thumbnails:
PDF_TOOLKIT_SCREENSHOT_DELAY=2000 PDF_TOOLKIT_SCREENSHOT=$PWD/docs/images.png \
./build/folio-pdf-toolkit --tool images a.jpg b.png

# A narrow window, like a tiled one, to check that nothing overflows:
PDF_TOOLKIT_WINDOW=729x814 PDF_TOOLKIT_SCREENSHOT=$PWD/docs/narrow.png \
./build/folio-pdf-toolkit --tool compress a.pdf
```

`bin/test` is what CI runs on Arch (`.github/workflows/build.yml`):
build, the four suites, `desktop-file-validate` and a syntax check of the
shell scripts. A second job builds the Debian package in a Debian 13
container, runs `lintian` with errors fatal and checks the `.deb` contract
with `tests/debian_package.sh`. On a published release,
`.github/workflows/release-deb.yml` builds the `.deb` for the tag and attaches
it (with `.buildinfo` and `.changes`) to that release; it can also be run by
hand with a tag.

## Adding a tool

1. **Say what it is** — one entry in `toolSpecs()` (`src/tools.h`): stable id,
   icon file, English name, one-line description, and the programs it needs.
2. **Translate it** — add those English texts to `plugin/i18n/en.json` and
   `plugin/i18n/es.json`. `toolkit_tests` fails if one file has a key the
   other lacks; the two files are generated from one list to keep them equal.
3. **Draw it** — an SVG on Folio's 24-unit grid, stroke about 1.6 wide, in
   `plugin/icons/`. Add it to `plugin_assets` in `CMakeLists.txt`.
4. **Offer it where it belongs** — the tool is a poll item, so the context
   menu's submenu lists it as soon as its spec exists; mark it ready or not in
   `src/items.cpp` so the row says what it needs. There is no sidebar section:
   the tools are reached from the files themselves.
5. **Process it** — put the argument builder in `processing/commands.*` (pure,
   testable, one value per argument, no shell) and the steps in
   `ToolController::start`, into the temporary folder the controller already
   makes. Validate inputs there; never trust a name.
6. **Draw it** — a view in `ui/views/` using `FileList`, `ChoiceRow`,
   `TextEntry` and `OutputPanel`, plus one line in `Main.qml`'s `viewFor`.
7. **Test it** — a unit test for the builder, an integration test with
   generated documents, and a run of `bin/test`.

## Conventions

- Text a person reads is never written inside the processing code; it is a key
  in the catalogs, reported as `(key, arguments)`.
- JSON answers are built with `QJsonObject`/`QJsonArray`, never by printing
  quoted strings by hand.
- A destination is never overwritten: the free name is found when the result
  is ready.
- A result is only offered once it has been checked; a cancelled or failed run
  leaves no file behind.
- Progress is parsed from the program; if it says nothing, the bar moves per
  finished step, never on a timer.
- Everything stays on this machine: no network code, no telemetry.
