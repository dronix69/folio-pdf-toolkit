#!/bin/bash
# Removes the user install, and nothing else: documents and Folio itself are
# left untouched.
set -euo pipefail

destination="${XDG_DATA_HOME:-$HOME/.local/share}/folio/plugins/pdf-toolkit"

if [ ! -d "$destination" ]; then
  printf 'Nothing to remove: %s does not exist.\n' "$destination" >&2
  exit 1
fi

rm -rf -- "$destination"
data="${XDG_DATA_HOME:-$HOME/.local/share}"
rm -f -- "$data/applications/folio-pdf-toolkit.desktop" \
         "$data/icons/hicolor/scalable/apps/folio-pdf-toolkit.svg"

printf 'Removed %s\nPress F5 in Folio.\n' "$destination"
