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

# The launcher entry and its icon, for this user. The packaged install puts
# the same entry in /usr/share with the program on PATH; here the entry names
# the copy inside the plugin's folder.
data="${XDG_DATA_HOME:-$HOME/.local/share}"
apps="$data/applications"
icons="$data/icons/hicolor/scalable/apps"
mkdir -p "$apps" "$icons"
sed "s|^Exec=folio-pdf-toolkit\$|Exec=\"$destination/toolkit\"|" \
  "$root/packaging/folio-pdf-toolkit.desktop" > "$apps/folio-pdf-toolkit.desktop"
cp "$root/packaging/folio-pdf-toolkit.svg" "$icons/folio-pdf-toolkit.svg"
chmod 644 "$apps/folio-pdf-toolkit.desktop" "$icons/folio-pdf-toolkit.svg"

printf 'Installed in %s\nPress F5 in Folio to load it; the launcher entry is under Folio PDF Toolkit.\n' "$destination"
