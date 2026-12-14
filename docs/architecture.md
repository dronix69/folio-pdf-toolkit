# Architecture

## Shape

One program and one plugin:

```
Folio ── action (detach) ──► launch ──► folio-pdf-toolkit --tool merge a.pdf b.pdf
   ▲                                            │
   │                                            ├── QML window (Qt Quick)
   └──── poll: ./items ──► folio-pdf-toolkit --items (JSON rows, actions)
                                                │
                                                └── qpdf / Ghostscript / img2pdf
```

Folio is not modified, extended or patched. The plugin is a folder of commands
that Folio runs, exactly like the ones Folio ships (Dropbox, LocalSend,
Tailscale).

## Layers

| Layer | Files | Responsibility |
| --- | --- | --- |
| Interface | `ui/` | cards, file lists, options, progress, results. No command building. |
| Folio integration | `plugin/` | `manifest.json`, the two shims, the translated rows, icons and catalogs. |
| Application | `src/main.cpp`, `src/tools.*`, `src/items.*`, `src/toolcontroller.*` | command line, what each tool is, validation of a request, running a plan. |
| Processing | `src/processing/` | page parsing, command building, qpdf/Ghostscript/img2pdf, progress, cancellation, the built-in picture writer. |
| Validation | `src/processing/inspect.*`, `src/toolcontroller.cpp` | real file type, encryption, page count, destination, names. |
| Utilities | `src/catalog.*`, `src/theme.*`, `src/dependencies.*` | translations, colours, programs on this machine. |

## How a run works

1. The window builds a request — tool, files, folder, name, and that tool's
   options — and calls `ToolController::start`.
2. The controller validates everything itself: the folder is writable, each
   PDF is a PDF by content, no document is encrypted, pages are inside the
   document, option values are the ones offered.
3. A private temporary folder is made **inside the destination**
   (`.pdf-toolkit-XXXXXX`, mode 0700), so the finished files can be renamed
   into place without crossing a filesystem.
4. `Runner` executes the plan's steps one after another. A step is a program
   (`qpdf`, `gs`, `img2pdf`) or a function on a worker thread (the built-in
   picture writer). Progress comes from what the programs print — qpdf's
   `write progress: N%`, Ghostscript's `Page N` — and never from a timer.
5. Every result is checked (`qpdf --check` and the expected page count), then
   renamed to a name that does not exist yet.
6. Any failure, cancellation or exception removes the temporary folder and
   leaves nothing half-written in the destination.

## Decisions

1. **One binary.** The QML, icons and catalogs are compiled into it, so a user
   install is one folder with one executable; the packaged install puts the
   same binary in `/usr/bin`.
2. **The plugin never carries the logic.** `items` and `launch` only find the
   binary — inside the plugin folder first, on `PATH` second — and hand over.
   There is one implementation of every answer.
3. **No `requires` in the manifest.** Folio turns a whole plugin off when one
   program is missing, which would take merge away because `img2pdf` is
   absent. Each tool is gated on its own program: the poll's `actions` leaves
   out only what cannot work, the window says *Needs img2pdf*, and shows the
   install command.
4. **Detached where a window exists.** A context-menu action uses
   `"detach": true`, the interface's own way to start a program with a window.
   `launch` also starts it in a new session (and exits) so the same command
   works from a plugin row if one is ever added: Folio waits for a row's
   `open.run` and kills its process group when it finishes. Without `setsid`
   it falls back to running in the foreground.
5. **Translations are Folio's.** `i18n/en.json` and `i18n/es.json` are read both
   by Folio and by the window, falling back `es-MX` → `es` → `en`. A test fails
   if the two files ever disagree.
6. **The theme is Omarchy's.** Colors come from
   `~/.local/state/omarchy/current/theme/colors.toml`, with a neutral dark
   palette when Omarchy is absent. Icons are drawn in the theme's foreground
   by using each SVG as a mask; the text on the accent is black or white by
   the accent's luminance, as Folio does.
7. **Lossless when it can be.** Images to PDF uses `img2pdf`, one call per
   picture (so *Automatic* orientation and *Original size* work per page) and
   qpdf to join the parts. Without `img2pdf` it falls back to Qt's PDF writer,
   which is labelled in the window because JPEG data is encoded again.
8. **Damaged and owner-locked documents.** Bank statements are often
   encrypted with an empty user password and a malformed pages tree: qpdf
   answers the page count but aborts when asked to merge them. Ghostscript
   reads both kinds, so the controller first writes a clean temporary copy
   with `pdfwrite` and gives that to qpdf. The original is only read. A
   password that has to be typed still stops the operation.
9. **One window.** A launch with a tool or files first tries a local socket
   (`folio-pdf-toolkit-<uid>`); the window already open raises itself and
   opens the tool with those files. Without this, two windows could exist and
   a click could leave the files in the one behind.
10. **Nothing pretends.** A missing program, an unreadable picture, a range
   outside the document or a failed check is a sentence naming the file and
   the reason. No progress is invented and no result is offered unverified.

## Limits, on purpose

- Splitting one page per file stops at 500 files, with a message suggesting
  ranges, so a 900-page scan cannot start 900 processes by accident.
- Picture margins are 0–50 mm, and only apply to fixed page sizes; with the
  picture's own size the page *is* the picture.
- Encrypted documents are refused rather than guessed at: unlocking belongs
  to a later group of tools, with the password asked for properly.
- The built-in picture writer embeds the picture's pixels; it does not
  downscale, so the PDF is sized by the pictures, not by the page.
- Page previews are drawn by Qt PDF at twice the asked size, put on white
  paper (Qt leaves the background transparent), and the first 60 pages only,
  so a 900-page scan cannot fill memory with thumbnails.

## Security

- No shell: `QProcess` with a separate argument per value, never a command
  string.
- Originals are opened read-only and never replaced; an existing destination
  is never overwritten.
- Ghostscript runs with `-dSAFER`, `-dBATCH`, `-dNOPAUSE` and no
  `%pipe%`-style devices; results are validated with `qpdf --check` (warnings
  are accepted, errors are not).
- Files are validated by content (`%PDF-`, encryption, page count), not only
  by extension, because Folio decides an action's availability by name alone.
- Temporary files live in a private folder next to the destination and are
  removed on success, failure and cancellation.
- The plugin's files are not writable by group or others, which is what Folio
  requires before it runs anything.

## Roadmap

| Stage | Content |
| --- | --- |
| 1 | Research of Folio's plugin interface (in `docs/plugin-api.md`). |
| 2 | Project, manifest, shims, window, translations, dependency check, theme. |
| 3 | The five operations with progress, cancellation, validation and tests — **done**. |
| 4 | Page previews and the installed run in Folio — **done**. |
| 5 | Arch package, launcher entry, CI, refreshed screenshots and changelog — **done**; a Debian package is still to come. |
| Next | Drag to reorder in the file lists; Debian package. |
| Later | Rotate, delete, reorder pages, PDF → images, watermarks, passwords, metadata. |
