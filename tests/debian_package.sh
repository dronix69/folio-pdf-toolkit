#!/bin/sh
# Checks a built Debian package without installing it: the payload Folio
# needs, its permissions, the launcher entry, the binary and the runtime
# dependencies that the QML window needs.
set -eu

deb=${1:?the .deb path}
fail() {
  printf 'FAIL: %s\n' "$1" >&2
  exit 1
}

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
root="$tmp/root"
dpkg-deb -x "$deb" "$root"

[ "$(dpkg-deb -f "$deb" Package)" = folio-pdf-toolkit ] || fail "wrong package name"
[ "$(dpkg-deb -f "$deb" Version)" = 0.1.0-1 ] || fail "wrong version"

depends=$(dpkg-deb -f "$deb" Depends)
for dep in libqt6core6 libqt6pdf6 libqt6svg6 \
           qml6-module-qtquick qml6-module-qtquick-dialogs qml6-module-qtquick-layouts; do
  printf '%s' "$depends" | grep -q "$dep" || fail "missing runtime dependency $dep"
done

binary="$root/usr/bin/folio-pdf-toolkit"
plugin="$root/usr/share/folio/plugins/pdf-toolkit"
entry="$root/usr/share/applications/folio-pdf-toolkit.desktop"
icon="$root/usr/share/icons/hicolor/scalable/apps/folio-pdf-toolkit.svg"

[ -x "$binary" ] || fail "the program is not installed"
for file in manifest.json items launch icons/pdf-toolkit.svg i18n/en.json i18n/es.json; do
  [ -e "$plugin/$file" ] || fail "the plugin is missing $file"
done
[ -x "$plugin/items" ] || fail "items is not executable"
[ -x "$plugin/launch" ] || fail "launch is not executable"
[ -f "$entry" ] || fail "the launcher entry is missing"
[ -f "$icon" ] || fail "the launcher icon is missing"
grep -qx 'Name=pdf-toolkit' "$entry" || fail "the launcher entry has another name"
grep -qx 'Exec=folio-pdf-toolkit' "$entry" || fail "the launcher entry does not name the program"

if find "$plugin" -perm /022 -print -quit | grep -q .; then
  fail "the plugin is writable by group or others"
fi

[ "$("$binary" --version)" = "folio-pdf-toolkit 0.1.0" ] || fail "the program does not run"
answer=$(FOLIO_PLUGIN_DIR="$plugin" FOLIO_LANGUAGE=es-MX \
         PATH="$root/usr/bin:$PATH" "$plugin/items")
printf '%s' "$answer" | jq -e '.items | length == 5' >/dev/null || fail "the plugin poll fails"
printf '%s' "$answer" | jq -e '.items[0].name == "Unir PDF"' >/dev/null ||
  fail "the plugin poll ignores the language"

echo "debian package contract: ok"
