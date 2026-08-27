#!/usr/bin/env bash
set -euo pipefail

binary=${1:?synapse-shortcuts path required}
repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
common=(
    SYNAPSE_SHORTCUTS_ALLOW_TEST_DATA=1
    SYNAPSE_SHORTCUTS_DATA="$repo/data/defaults.tsv"
    LC_ALL=C.UTF-8
    LANG=C.UTF-8
)

expect_exit() {
    local expected=$1
    shift
    set +e
    "$@" >"$tmp/stdout" 2>"$tmp/stderr"
    local actual=$?
    set -e
    [[ $actual -eq $expected ]] || {
        echo "expected exit $expected, got $actual: $*" >&2
        cat "$tmp/stderr" >&2
        exit 1
    }
}

[[ $("$binary" --version) == 'synapse-shortcuts 0.1.0-alpha.2' ]]
[[ $("$binary" -V) == 'synapse-shortcuts 0.1.0-alpha.2' ]]
"$binary" --help | grep -Fq 'synapse-shortcuts audit'
expect_exit 2 "$binary"
expect_exit 2 "$binary" unknown
expect_exit 2 env "${common[@]}" "$binary" list --format yaml
expect_exit 2 env "${common[@]}" "$binary" list --locale fr-FR
expect_exit 2 env "${common[@]}" "$binary" audit --query x

json=$(env "${common[@]}" "$binary" list --format json --locale it-IT)
printf '%s' "$json" | python -c '
import json,sys
j=json.load(sys.stdin)
assert j["schema"]=="synapse.shortcuts/v1"
assert j["locale"]=="it-IT" and j["source"]=="synapse-defaults/v1"
assert j["count"]==38 and len(j["items"])==38
assert j["items"][0]=={
 "id":"shortcut-guide","category":"navigation","categoryLabel":"Navigazione",
 "chord":"Super + K","label":"Guida scorciatoie","compatibility":"same","available":True}
by_id={x["id"]:x for x in j["items"]}
assert by_id["dedicated-fullscreen"]["compatibility"]=="synapse-semantic"
assert by_id["workspace-parent"]["compatibility"]=="synapse-extension"
assert by_id["window-context-menu"]=={
 "id":"window-context-menu","category":"window","categoryLabel":"Finestre",
 "chord":"Alt + Space","label":"Menu contestuale finestra",
 "compatibility":"synapse-extension","available":True}
assert by_id["move-window-drag"]["chord"]=="Super + Mouse 1 drag"
assert by_id["resize-window-drag"]["chord"]=="Super + Mouse 2 drag"
assert j["semantics"]=={
 "viewOnly":True,"liveOverridesIncluded":False,"selectionExecutable":False}
'

json_en=$(env "${common[@]}" "$binary" list --format json --locale en-US)
printf '%s' "$json_en" | python -c '
import json,sys
j=json.load(sys.stdin); assert j["items"][0]["label"]=="Shortcut guide"
assert j["items"][0]["categoryLabel"]=="Navigation"
'

filtered=$(env "${common[@]}" "$binary" list --format json --locale en-US --query Bluetooth)
printf '%s' "$filtered" | python -c '
import json,sys
j=json.load(sys.stdin);assert j["query"]=="Bluetooth" and j["count"]==1
assert j["items"][0]["id"]=="bluetooth-panel"
'

text=$(env "${common[@]}" "$binary" list --locale it-IT)
printf '%s' "$text" | grep -Fq 'SCORCIATOIE SYNAPSE'
printf '%s' "$text" | grep -Fq 'Super + K'
printf '%s' "$text" | grep -Fq 'Alt + Space'
printf '%s' "$text" | grep -Fq 'Super + Mouse 1 drag'
printf '%s' "$text" | grep -Fq 'Guida di sola lettura'
if printf '%s' "$text" | grep -q $'\033'; then
    echo 'text output contains ANSI' >&2
    exit 1
fi

audit=$(env "${common[@]}" "$binary" audit --format json)
printf '%s' "$audit" | python -c '
import json,sys
j=json.load(sys.stdin)
assert j=={"schema":"synapse.shortcuts.audit/v1","itemCount":38,
 "conflictCount":0,"declaredDifferenceCount":4,"conflicts":[],"approved":True}
'
env "${common[@]}" "$binary" audit --locale it-IT | grep -Fq 'audit=PASS'

set +e
duplicate=$(SYNAPSE_SHORTCUTS_ALLOW_TEST_DATA=1 \
    SYNAPSE_SHORTCUTS_DATA="$repo/tests/fixtures/duplicate.tsv" \
    "$binary" audit --format json)
duplicate_rc=$?
set -e
[[ $duplicate_rc -eq 4 ]]
printf '%s' "$duplicate" | python -c '
import json,sys
j=json.load(sys.stdin);assert j["conflictCount"]==1 and not j["approved"]
c=j["conflicts"][0];assert c["firstId"]=="first" and c["secondId"]=="second"
'
expect_exit 1 env SYNAPSE_SHORTCUTS_ALLOW_TEST_DATA=1 \
    SYNAPSE_SHORTCUTS_DATA="$repo/tests/fixtures/duplicate.tsv" "$binary" list --format json
expect_exit 1 env SYNAPSE_SHORTCUTS_ALLOW_TEST_DATA=1 \
    SYNAPSE_SHORTCUTS_DATA="$repo/tests/fixtures/malformed.tsv" "$binary" list

python - "$tmp" <<'PY'
import pathlib,sys
root=pathlib.Path(sys.argv[1])
header='# id\tcategory\tchord\tbinding\tlabel_it\tlabel_en\tcompatibility\n'
(root/'too-many.tsv').write_text(header+''.join(
 f'id-{i}\tnavigation\tF{i}\tF{i}\tAzione {i}\tAction {i}\tsame\n' for i in range(1,66)))
(root/'oversized.tsv').write_bytes(b'#'+b'x'*(65*1024))
(root/'nul.tsv').write_bytes(header.encode()+b'good\tnavigation\tF1\tF1\tBuona\x00Cattiva\tGood\tsame\n')
(root/'control.tsv').write_bytes(header.encode()+b'bad\tnavigation\tF1\tF1\tBad\x1bName\tBad\tsame\n')
(root/'invalid-utf8.tsv').write_bytes(header.encode()+b'bad\tnavigation\tF1\tF1\tBad\xc0\xaf\tBad\tsame\n')
(root/'truncated-utf8.tsv').write_bytes(header.encode()+b'bad\tnavigation\tF1\tF1\tBad\xe2\tBad\tsame\n')
PY
for bad in too-many.tsv oversized.tsv nul.tsv control.tsv invalid-utf8.tsv truncated-utf8.tsv; do
    expect_exit 1 env SYNAPSE_SHORTCUTS_ALLOW_TEST_DATA=1 \
        SYNAPSE_SHORTCUTS_DATA="$tmp/$bad" "$binary" list --format json
done
expect_exit 1 env SYNAPSE_SHORTCUTS_ALLOW_TEST_DATA=1 \
    SYNAPSE_SHORTCUTS_DATA="$tmp/missing.tsv" "$binary" list
expect_exit 1 env SYNAPSE_SHORTCUTS_ALLOW_TEST_DATA=1 \
    SYNAPSE_SHORTCUTS_DATA=relative.tsv "$binary" list
expect_exit 1 env SYNAPSE_SHORTCUTS_DATA="$repo/data/defaults.tsv" "$binary" list
long_query=$(printf 'x%.0s' {1..65})
expect_exit 2 env "${common[@]}" "$binary" list --query "$long_query"

if grep -R -E 'system\(|popen\(|execl\(|/bin/(sh|bash)' "$repo/src"; then
    echo 'shortcut core contains a command execution primitive' >&2
    exit 1
fi

echo 'synapse-shortcuts tests: PASS'
