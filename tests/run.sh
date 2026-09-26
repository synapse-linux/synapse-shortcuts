#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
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

[[ $($binary --version) == 'synapse-shortcuts 0.2.0-alpha.4' ]]
[[ $($binary -V) == 'synapse-shortcuts 0.2.0-alpha.4' ]]
"$binary" --help | grep -Fq 'synapse-shortcuts invoke ACTION_ID'
expect_exit 2 "$binary"
expect_exit 2 "$binary" unknown
expect_exit 2 env "${common[@]}" "$binary" list --format yaml
expect_exit 2 env "${common[@]}" "$binary" list --locale it-IT
expect_exit 2 env "${common[@]}" "$binary" audit --query x
expect_exit 2 env "${common[@]}" "$binary" invoke

json=$(env "${common[@]}" "$binary" list --format json)
printf '%s' "$json" | python3 -c '
import json,sys
j=json.load(sys.stdin)
assert j["schema"]=="synapse.shortcuts/v2"
assert j["source"]=="synapse-defaults/v2"
assert j["count"]==69 and len(j["items"])==69
assert j["items"][0]=={
 "id":"shortcut-guide","category":"navigation","chord":"Super + K",
 "labelKey":"shortcut.guide","defaultLabel":"Keybindings","compatibility":"same",
 "actionId":"guide.open","available":True,"executable":True}
by_id={x["id"]:x for x in j["items"]}
assert by_id["dedicated-fullscreen"]["compatibility"]=="synapse-semantic"
assert by_id["workspace-parent"]["compatibility"]=="synapse-extension"
assert by_id["window-context-menu"]=={
 "id":"window-context-menu","category":"window","chord":"Super",
 "labelKey":"shortcut.window-context-menu","defaultLabel":"Active window context menu",
 "compatibility":"synapse-extension","actionId":"window.context-menu",
 "available":True,"executable":True}
assert by_id["window-context-menu-right"]["compatibility"]=="alternative"
assert by_id["window-context-menu-right"]["chord"]=="Super"
assert by_id["move-window-drag"]["actionId"]=="window.drag-move"
assert by_id["pseudo-window"]["actionId"]=="window.pseudo"
assert by_id["scratchpad-toggle-alt"]["compatibility"]=="alternative"
assert by_id["resize-down-300"]["chord"]=="Super + Ctrl + Shift + ="
assert by_id["microphone-mute"]["actionId"]=="microphone.mute"
assert by_id["media-play"]["actionId"]=="media.play-pause"
assert j["semantics"]=={
 "liveOverridesIncluded":False,"selectionExecutable":True,
 "dispatchBoundary":"opaque-action-id","maxItems":128}
'

json_it=$(env "${common[@]}" LANG=it_IT.UTF-8 LC_ALL=it_IT.UTF-8 \
    "$binary" list --format json)
[[ $json == "$json_it" ]] || {
    echo 'JSON output changed with locale' >&2
    exit 1
}

filtered=$(env "${common[@]}" "$binary" list --format json --query scratchpad)
printf '%s' "$filtered" | python3 -c '
import json,sys
j=json.load(sys.stdin);assert j["query"]=="scratchpad" and j["count"]==4
assert {x["actionId"] for x in j["items"]}=={
 "workspace.scratchpad-toggle","window.scratchpad-move"}
'

text=$(env "${common[@]}" LANG=it_IT.UTF-8 LC_ALL=it_IT.UTF-8 "$binary" list)
printf '%s' "$text" | grep -Fq 'KEYBINDINGS'
printf '%s' "$text" | grep -Fq 'Super + K'
printf '%s\n' "$text" | grep -Eq '^Super[[:space:]]+-> Active window context menu$'
if printf '%s' "$text" | grep -Fq 'Alt + Space'; then
    echo 'retired Alt+Space binding remains' >&2
    exit 1
fi
printf '%s' "$text" | grep -Fq 'Super + Ctrl + Shift + ='
printf '%s' "$text" | grep -Fq 'trusted action'
if printf '%s' "$text" | grep -q $'\033'; then
    echo 'text output contains ANSI' >&2
    exit 1
fi

set +e
audit=$(env "${common[@]}" "$binary" audit --format json)
audit_rc=$?
set -e
[[ $audit_rc -eq 0 ]]
printf '%s' "$audit" | python3 -c '
import json,sys
j=json.load(sys.stdin)
assert j=={"schema":"synapse.shortcuts.audit/v2","itemCount":69,
 "conflictCount":0,"declaredDifferenceCount":4,"trustedActionCount":63,
 "conflicts":[],"approved":True}
'
env "${common[@]}" "$binary" audit | grep -Fq 'audit=PASS'

set +e
duplicate=$(SYNAPSE_SHORTCUTS_ALLOW_TEST_DATA=1 \
    SYNAPSE_SHORTCUTS_DATA="$repo/tests/fixtures/duplicate.tsv" \
    "$binary" audit --format json)
duplicate_rc=$?
set -e
[[ $duplicate_rc -eq 4 ]]
printf '%s' "$duplicate" | python3 -c '
import json,sys
j=json.load(sys.stdin);assert j["conflictCount"]==1 and not j["approved"]
c=j["conflicts"][0];assert c["firstId"]=="first" and c["secondId"]=="second"
'
expect_exit 1 env SYNAPSE_SHORTCUTS_ALLOW_TEST_DATA=1 \
    SYNAPSE_SHORTCUTS_DATA="$repo/tests/fixtures/duplicate.tsv" "$binary" list --format json
expect_exit 1 env SYNAPSE_SHORTCUTS_ALLOW_TEST_DATA=1 \
    SYNAPSE_SHORTCUTS_DATA="$repo/tests/fixtures/malformed.tsv" "$binary" list

python3 - "$tmp" <<'PY'
import pathlib,sys
root=pathlib.Path(sys.argv[1])
header='# id\tcategory\tchord\tbinding\tlabel_key\tlabel_en\tcompatibility\taction_id\n'
(root/'too-many.tsv').write_text(header+''.join(
 f'id-{i}\tnavigation\tF{i}\tF{i}\tshortcut.id-{i}\tAction {i}\tsame\tmenu.open\n'
 for i in range(1,130)))
(root/'oversized.tsv').write_bytes(b'#'+b'x'*(129*1024))
(root/'nul.tsv').write_bytes(header.encode()+b'good\tnavigation\tF1\tF1\tshortcut.good\tBad\x00Name\tsame\tmenu.open\n')
(root/'control.tsv').write_bytes(header.encode()+b'bad\tnavigation\tF1\tF1\tshortcut.bad\tBad\x1bName\tsame\tmenu.open\n')
(root/'invalid-utf8.tsv').write_bytes(header.encode()+b'bad\tnavigation\tF1\tF1\tshortcut.bad\tBad\xc0\xaf\tsame\tmenu.open\n')
(root/'truncated-utf8.tsv').write_bytes(header.encode()+b'bad\tnavigation\tF1\tF1\tshortcut.bad\tBad\xe2\tsame\tmenu.open\n')
(root/'unknown-action.tsv').write_text(header+'bad\tnavigation\tF1\tF1\tshortcut.bad\tBad\tsame\tunknown.action\n')
PY
for bad in too-many.tsv oversized.tsv nul.tsv control.tsv invalid-utf8.tsv truncated-utf8.tsv unknown-action.tsv; do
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

# Exercise fixed direct argv through a root-scoped test fixture. The production
# registry remains compile-time and never reads commands from catalogue data.
test_root="$tmp/action-root"
log="$tmp/action.log"
install -d "$test_root/usr/bin"
for name in hyprctl qs synapse-workspaces wpctl brightnessctl playerctl; do
    cat >"$test_root/usr/bin/$name" <<'SH'
#!/bin/sh
printf '%s\t%s\n' "${0##*/}" "$*" >>"$SYNAPSE_SHORTCUTS_TEST_LOG"
SH
    chmod +x "$test_root/usr/bin/$name"
done
action_env=(
    "${common[@]}"
    SYNAPSE_SHORTCUTS_ALLOW_TEST_ACTIONS=1
    SYNAPSE_SHORTCUTS_TEST_ROOT="$test_root"
    SYNAPSE_SHORTCUTS_TEST_LOG="$log"
    SYNAPSE_SHORTCUTS_TEST_QS_PID=4242
)

result=$(env "${action_env[@]}" "$binary" invoke window.close --format json)
printf '%s' "$result" | python3 -c '
import json,sys
j=json.load(sys.stdin);assert j=={
 "schema":"synapse.shortcuts.invoke/v1","actionId":"window.close","dispatched":True}
'
env "${action_env[@]}" "$binary" invoke window.cycle-next --format json >/dev/null
env "${action_env[@]}" "$binary" invoke window.swap-left --format json >/dev/null
env "${action_env[@]}" "$binary" invoke window.swap-right --format json >/dev/null
env "${action_env[@]}" "$binary" invoke window.swap-up --format json >/dev/null
env "${action_env[@]}" "$binary" invoke window.swap-down --format json >/dev/null
env "${action_env[@]}" "$binary" invoke menu.open --format json >/dev/null
env "${action_env[@]}" "$binary" invoke workspace.base-3 --format json >/dev/null
env "${action_env[@]}" "$binary" invoke volume.mute --format json >/dev/null
grep -Fqx $'hyprctl\tdispatch hl.dsp.window.close()' "$log"
grep -Fqx $'hyprctl\tdispatch hl.dsp.window.cycle_next()' "$log"
grep -Fqx $'hyprctl\tdispatch hl.dsp.window.bring_to_top()' "$log"
grep -Fqx $'hyprctl\tdispatch hl.dsp.window.swap({ direction = "left" })' "$log"
grep -Fqx $'hyprctl\tdispatch hl.dsp.window.swap({ direction = "right" })' "$log"
grep -Fqx $'hyprctl\tdispatch hl.dsp.window.swap({ direction = "up" })' "$log"
grep -Fqx $'hyprctl\tdispatch hl.dsp.window.swap({ direction = "down" })' "$log"
grep -Fqx $'qs\tipc --pid 4242 call synapse menu' "$log"
grep -Fqx $'synapse-workspaces\tactivate base:3 --format json' "$log"
grep -Fqx $'wpctl\tset-mute @DEFAULT_AUDIO_SINK@ toggle' "$log"
expect_exit 3 env "${action_env[@]}" "$binary" invoke unknown.action --format json
expect_exit 2 env "${common[@]}" SYNAPSE_SHORTCUTS_TEST_ROOT="$test_root" \
    "$binary" invoke window.close --format json
expect_exit 1 env "${common[@]}" SYNAPSE_SHORTCUTS_ALLOW_TEST_ACTIONS=1 \
    SYNAPSE_SHORTCUTS_TEST_ROOT="$test_root" SYNAPSE_SHORTCUTS_TEST_LOG="$log" \
    SYNAPSE_SHORTCUTS_TEST_QS_PID=invalid "$binary" invoke menu.open --format json

if grep -R -E 'system\(|popen\(|execl\(|/bin/(sh|bash)' "$repo/src"; then
    echo 'shortcut core contains a shell execution primitive' >&2
    exit 1
fi
if grep -R -E 'getenv\("(PATH|SHELL)"\)|posix_spawnp' "$repo/src"; then
    echo 'shortcut core selects an executable from the environment' >&2
    exit 1
fi

echo 'synapse-shortcuts tests: PASS'
