#!/bin/sh
set -eu
dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
meta=${TMPDIR:-/tmp}/tlc-dwmblocks-fast
rm -rf "$meta"
mkdir -p "$meta/scheduler" "$meta/status" "$meta/status-bigger"
tlc -workers 1 -metadir "$meta/scheduler" -config "$dir/Scheduler.cfg" "$dir/Scheduler.tla"
tlc -workers 1 -metadir "$meta/status" -config "$dir/StatusFastPath.cfg" "$dir/StatusFastPath.tla"
tlc -workers 1 -metadir "$meta/status-bigger" -config "$dir/StatusFastPath-bigger.cfg" "$dir/StatusFastPath.tla"
