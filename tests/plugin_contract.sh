#!/bin/sh
# Checks the plugin payload against the interface Folio documents: a valid
# manifest, permissions Folio accepts, and commands that answer JSON within
# the limits and in the language Folio is showing.
set -eu

binary=${1:?the built binary}
plugin=${2:?the plugin folder}

fail() {
  printf 'FAIL: %s\n' "$1" >&2
  exit 1
}

[ -f "$plugin/manifest.json" ] || fail "manifest.json is missing"
jq -e . "$plugin/manifest.json" >/dev/null || fail "manifest.json is not JSON"
jq -e '.folio == 1' "$plugin/manifest.json" >/dev/null || fail "the manifest is not for interface 1"

# Folio skips a plugin whose files are writable by group or others. Git does
# not carry those bits (a checkout's umask decides them), so that rule is
# checked on what the installer lays down; see tests/install_contract.sh.

# Action ids are unique, and each action says what Folio needs to run it.
plain=$(jq '[.actions[].id] | length' "$plugin/manifest.json")
unique=$(jq '[.actions[].id] | unique | length' "$plugin/manifest.json")
[ "$plain" = "$unique" ] || fail "two actions share an id"
jq -e 'all(.actions[]; ((.id | type) == "string") and ((.label | type) == "string")
       and ((.command | type) == "array"))' "$plugin/manifest.json" >/dev/null \
  || fail "an action is missing its id, label or command"
# The tools are one submenu of the context menu; nothing is added to the
# sidebar, and there is no plain entry in the menu itself.
jq -e 'has("section") | not' "$plugin/manifest.json" >/dev/null \
  || fail "the plugin should not add a sidebar section"
jq -e '(.actions | length) == 1' "$plugin/manifest.json" >/dev/null \
  || fail "expected a single submenu action"
jq -e '.actions[0] | .id == "toolkit" and .to == "items" and .detach == true
       and (.types | index("application/pdf")) and (.types | index("image/*"))' \
  "$plugin/manifest.json" >/dev/null || fail "the submenu action is not what it should be"

[ -x "$plugin/items" ] || fail "items is not executable"
[ -x "$plugin/launch" ] || fail "launch is not executable"

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

# A PATH that has a shell but not the toolkit, so the payload's own answers
# can be checked without whatever this machine has installed in /usr/bin.
mkdir "$tmp/bin"
for tool in sh dirname setsid; do
  if path=$(command -v "$tool"); then
    ln -s "$path" "$tmp/bin/$tool"
  fi
done

empty=$(env -i PATH="$tmp/bin" FOLIO_PLUGIN_DIR="$tmp" "$plugin/items")
printf '%s' "$empty" | jq -e '.items | length == 0' >/dev/null \
  || fail "items without the app should answer with no rows"

if env -i PATH="$tmp/bin" FOLIO_PLUGIN_DIR="$tmp" "$plugin/launch" merge >"$tmp/said" 2>/dev/null; then
  fail "launch succeeded without the app"
fi
jq -e '.error | length > 0' "$tmp/said" >/dev/null || fail "launch printed no error"

# The real binary, dropped where a user install keeps it.
cp "$binary" "$tmp/toolkit"
chmod 755 "$tmp/toolkit"

answer=$(FOLIO_PLUGIN_DIR="$tmp" FOLIO_LANGUAGE=es-MX timeout 10 "$tmp/toolkit" --items)
printf '%s' "$answer" | jq -e '.items | length == 5' >/dev/null || fail "expected five tools"
[ "$(printf '%s' "$answer" | wc -c)" -lt 1000000 ] || fail "the answer is over Folio's limit"
printf '%s' "$answer" | jq -e '[.items[].id] == ["merge", "split", "compress", "extract", "images"]' \
  >/dev/null || fail "the tool ids or their order changed"
printf '%s' "$answer" | jq -e 'all(.items[]; has("open") | not)' >/dev/null \
  || fail "a row is not a submenu target"
printf '%s' "$answer" | jq -e '.items[0].name == "Unir PDF"' >/dev/null \
  || fail "FOLIO_LANGUAGE is not used for the rows"

# Folio's language wins over the desktop's while the window follows Omarchy's.
english=$(FOLIO_PLUGIN_DIR="$tmp" FOLIO_LANGUAGE=en "$tmp/toolkit" --items | jq -r '.items[0].name')
[ "$english" = "Merge PDFs" ] || fail "FOLIO_LANGUAGE does not win over the desktop locale"

printf '%s' "$answer" | jq -e '.actions == ["toolkit"]' >/dev/null \
  || fail "the submenu action is not offered"

echo "plugin contract: ok"
