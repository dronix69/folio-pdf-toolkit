# Folio's plugin interface, as verified

Everything here was checked against `dronix69/folio` (interface version 1,
`docs/plugins.md` and `src/plugins.cpp`) and against the installed Folio 0.8.7
on this machine. Where a detail is not documented, it is marked as such.

## What a plugin is

A folder with a `manifest.json` and some commands. **Folio never loads a
plugin's code**: it runs the commands and reads the JSON they print, the way it
runs thumbnailers. The folder's name is the plugin's id
(`^[a-z0-9][a-z0-9-]*$`, so `pdf-toolkit` is fine).

| Where | For |
| --- | --- |
| `/usr/share/folio/plugins/<id>/` | packaged plugins |
| `~/.local/share/folio/plugins/<id>/` | the user's; replaces the packaged one entirely |
| `FOLIO_PLUGINS_PATH` | a folder of plugins instead of the packaged one, for development |

Folio requires the folder, `manifest.json` and the plugin's own executables to
be owned by you (or root) and **not writable by group or others**, or it skips
the plugin silently. Plugins are read at start and again on **F5**.

## How commands run

- A command is an array: program, then arguments. A program containing `/`
  is inside the plugin's folder (`./items`), a bare name is looked up on
  `PATH`. There is **no shell**, so `"$@"` arrives with spaces and quotes
  intact.
- Working directory: the plugin's folder. Standard input: nothing.
- Environment: `FOLIO_PLUGIN_DIR`, `FOLIO_LANGUAGE` (`es`, `es-MX`, `pt-BR`),
  and for submenus `FOLIO_TARGET` and `FOLIO_TARGET_NAME`.
- Output: one JSON object (an array for a details command), at most 1 MB.
  Standard error goes to the journal, tagged with the plugin's id.
- Time: a poll has 10 s, a details command 2 s, an action no limit. Each
  command runs in its own process group, and Folio kills the group when the
  command ends.
- `"detach": true` on an action starts it with `startDetached()` — documented
  as "for programs that open a window of their own".

## Extension points

| Key | What it gives |
| --- | --- |
| `section` | rows in the sidebar, from the poll's `items` |
| `view` | the items in the main pane at `plugin:<id>` |
| `actions` | entries in the right-click menu (main menu or Share) |
| `details` | rows in the details column |
| `poll` | items, marks on existing rows, available actions |

There is **no** "plugins menu" and no way to draw inside Folio's window.

## The manifest, and how this plugin uses it

```json
{
  "folio": 1,
  "poll": { "command": ["./items"], "every": 120 },
  "actions": [
    { "id": "toolkit", "label": "PDF Toolkit", "to": "items", "detach": true,
      "types": ["application/pdf", "image/*"], "files": true,
      "command": ["./launch"] }
  ]
}
```

- `types` takes MIME types; `image/*` covers JPEG and PNG. Folio decides the
  type **by file name**, which is why the program validates content itself.
- `single` hides the entry when more than one file is selected; merge omits it
  on purpose, since it takes any number.
- `files` hides it for folders.
- Without `requires`, nothing about this plugin disappears when one program is
  missing; the poll's `actions` list is what gates the menu entries (`[]`
  offers none, leaving it out offers all).
- An action runs with the selected paths appended. With `"to": "items"` the
  action is a submenu: its label titles it, its entries are the poll's items,
  and the chosen item's id arrives in `FOLIO_TARGET` — so this plugin's
  `./launch` receives the tool in `FOLIO_TARGET` and the files as arguments,
  and the window opens with them already in it.
- The submenu is in the main right-click menu (no `menu` key), and the plugin
  adds no sidebar section.

## Answers

A poll prints:

```json
{
  "items": [
    { "id": "merge", "name": "Unir PDF", "icon": "merge.svg",
      "subtitle": "Une varios documentos en uno…",
      "open": { "run": ["./launch", "merge"] } }
  ],
  "actions": ["merge", "compress", "extract"]
}
```

An action may print `notice`, `copy`, `path` or `error`. This plugin's
`launch` prints `{"error": "…"}` when the program is not installed; when it is,
it starts the window and prints nothing.

Text a person reads may be a string or `[template, value…]`;
**an item's `name` is never translated by Folio**, so `--items` translates it
itself using `FOLIO_LANGUAGE` and the same catalogs.

## Translations

`i18n/<code>.json`, an object from the English text to its translation, using
Omarchy's codes. Lookup falls back `pt-BR` → `pt` → `en`; Folio's
`Translator::catalog` also puts `en` first, so a missing key is English rather
than empty. This plugin ships `en.json` and `es.json`; `es` covers `es-MX`.

## Worth knowing before copying other plugins

- The installed Folio 0.8.7 ships a `transcode` plugin whose actions carry a
  `"targets"` array. That key is **not** in the interface documentation and is
  not parsed by `src/plugins.cpp` on `main`, so this plugin does not use it.
  Only documented version-1 keys are used here.
- A sidebar row's `open.run` is not detached (`Plugins::run` passes
  `detach = false`), which is why `launch` starts the window in its own session
  with `setsid` and exits.
- `available()` in `Plugins` returns no actions at all while a plugin's poll is
  failing, so `items` must always print valid JSON — including when the program
  is not installed (`{"items": []}`).

## Checking it yourself

```sh
cd plugin
FOLIO_PLUGIN_DIR=$PWD FOLIO_LANGUAGE=es-MX ./items | jq .
FOLIO_PLUGIN_DIR=$PWD ./launch merge            # prints an error if not installed
bin/test                                        # includes the contract test
```
