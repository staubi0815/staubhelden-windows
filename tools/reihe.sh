#!/bin/bash
# reihe.sh <Teil> <von>: jeder von-te Test aus tests/reihe.txt, vier gleichzeitig. Ausgaben in reihe/, am Ende die Liste. Vorher: cmake -B bau-regeln -DNUR_REGELN=ON
cd "$(dirname "$0")/.." && mkdir -p reihe
awk -v t="${1:-0}" -v v="${2:-1}" 'NF && (NR-1)%v==t' tests/reihe.txt | xargs -P4 -d '\n' -I{} bash -c 't="{}"; f="reihe/${t// /_}.txt"; s=$SECONDS; timeout 5400 ./bau-regeln/$t > "$f" 2>&1; e=$?; echo "$t  exit $e  $((SECONDS-s)) s  $(tail -n1 "$f" | cut -c1-140)" | tee -a reihe/liste.txt'
! grep -q "  exit [1-9]" reihe/liste.txt || { echo; echo "== Fehler"; for f in $(grep "  exit [1-9]" reihe/liste.txt | sed 's/  exit.*//; s/ /_/g'); do echo "-- $f"; grep -m12 FEHLER "reihe/$f.txt"; done; exit 1; }
