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
printf 'Removed %s\nPress F5 in Folio.\n' "$destination"
