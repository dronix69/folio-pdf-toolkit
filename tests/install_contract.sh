#!/bin/sh
# Runs the user installer into a throwaway data folder and checks what Folio
# will find: the files, the permissions Folio demands, a working poll, and an
# uninstall that leaves nothing behind.
set -eu

root=${1:?the project folder}
fail() {
  printf 'FAIL: %s\n' "$1" >&2
  exit 1
}

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

XDG_DATA_HOME="$tmp" "$root/scripts/install.sh" >/dev/null || fail "install.sh failed"
plugin="$tmp/folio/plugins/pdf-toolkit"

[ -x "$plugin/toolkit" ] || fail "the program is not installed"
[ -x "$plugin/items" ] || fail "items is not executable"
[ -x "$plugin/launch" ] || fail "launch is not executable"
[ -f "$plugin/manifest.json" ] || fail "manifest.json is missing"
[ -f "$plugin/i18n/es.json" ] || fail "the Spanish catalog is missing"

# Folio skips a plugin whose folder or files are writable by group or others.
if find "$plugin" -perm /022 -print -quit | grep -q .; then
  fail "the installed plugin is writable by group or others"
fi

answer=$(FOLIO_PLUGIN_DIR="$plugin" FOLIO_LANGUAGE=es-MX "$plugin/items")
printf '%s' "$answer" | jq -e '.items | length == 5' >/dev/null || fail "the installed poll fails"
printf '%s' "$answer" | jq -e '.items[0].name == "Unir PDF"' >/dev/null ||
  fail "the installed poll ignores the language"

# The program the installer dropped really runs from where it was dropped.
FOLIO_PLUGIN_DIR="$plugin" "$plugin/toolkit" --deps | jq -e '.dependencies | length == 3' \
  >/dev/null || fail "the installed program does not answer"

# The launcher entry points at the installed copy and carries its icon.
entry="$tmp/applications/folio-pdf-toolkit.desktop"
icon="$tmp/icons/hicolor/scalable/apps/folio-pdf-toolkit.svg"
[ -f "$entry" ] || fail "the launcher entry is missing"
[ -f "$icon" ] || fail "the launcher icon is missing"
grep -qx 'Name=pdf-toolkit' "$entry" || fail "the launcher entry has another name"
grep -qF "Exec=\"$plugin/toolkit\"" "$entry" || fail "the launcher entry does not name the installed program"
if find "$entry" "$icon" -perm /022 -print -quit | grep -q .; then
  fail "the launcher files are writable by group or others"
fi

XDG_DATA_HOME="$tmp" "$root/scripts/uninstall.sh" >/dev/null || fail "uninstall.sh failed"
[ ! -e "$plugin" ] || fail "uninstall left the plugin behind"
[ ! -e "$entry" ] || fail "uninstall left the launcher entry behind"
[ ! -e "$icon" ] || fail "uninstall left the launcher icon behind"

echo "install contract: ok"
