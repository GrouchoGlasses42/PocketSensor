#!/usr/bin/env bash
# Simulate edgba_bridge against a model of the cartridge, and mbc7_tilt against
# real arithmetic. Needs Docker.
set -euo pipefail
DIR="$(cd "$(dirname "$0")/.." && pwd)"
docker image inspect pocketsensor-sim >/dev/null 2>&1 || docker build -q -t pocketsensor-sim "$DIR/sim" >/dev/null
sim() { docker run --rm -v "$DIR":/w:ro pocketsensor-sim bash -c "iverilog -g2012 -I/w/sim -o /tmp/t $1 && vvp -n /tmp/t"; }
out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
sim "/w/sim/tb_edgba.sv /w/src/fpga/edgba_bridge.sv" > "$out/1" & sim "/w/sim/tb_mbc7_tilt.sv /w/src/fpga/mbc7_tilt.sv" > "$out/2" & wait
grep -hE "ok:|FAIL|DONE|TIMEOUT|ERROR" "$out"/*
[ "$(cat "$out"/* | grep -cE 'DONE .*fails=0|DONE fails=0')" -eq 2 ]
