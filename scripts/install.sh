#!/bin/bash
# Installs the toolkit for the current user: one folder among Folio's own,
# with the built binary inside, so no root, no package and no PATH change
# are needed. Folio reads it after F5.
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
destination="${XDG_DATA_HOME:-$HOME/.local/share}/folio/plugins/pdf-toolkit"
binary="$root/build/folio-pdf-toolkit"

[ -x "$binary" ] || {
  printf 'Build first: %s/bin/build\n' "$root" >&2
  exit 1
}

mkdir -p "$destination"
cp "$root/plugin/manifest.json" "$destination/"
cp "$root/plugin/items" "$root/plugin/launch" "$destination/"
cp -r "$root/plugin/icons" "$root/plugin/i18n" "$destination/"
cp "$binary" "$destination/toolkit.new"

# Folio refuses a plugin whose files others can write, and so should we.
find "$destination" -type d -exec chmod 755 {} +
find "$destination" -type f -exec chmod 644 {} +
chmod 755 "$destination/items" "$destination/launch" "$destination/toolkit.new"
mv -f "$destination/toolkit.new" "$destination/toolkit"

printf 'Installed in %s\nPress F5 in Folio to load it.\n' "$destination"
