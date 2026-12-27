#!/bin/bash
# Spielkabine: ein Minispiel nur nach Bildern spielen, das Spiel wartet auf jeden Befehl (docs/TESTUMGEBUNG.md)
#   kabine.sh start <name> <Level[b|c|x]> [Spieler 1-4] [Stufe 0-3]   x: der Boss dort. Vorher einmal: tools/bauen.sh pc
#   kabine.sh <name> tafel                                          die Tafel vor dem Spiel
#   kabine.sh <name> spiel "20:rechts 3:B+rechts 30:rechts A"       Takte (60 = 1 Sekunde) und Tasten, ohne Zahl: kurz antippen
#   kabine.sh <name> nachspielen <verlauf.txt>                      eine frühere Sitzung wiederholen
#   kabine.sh <name> ende
# Tasten: A B X Y R L ZL ZR, Stick: links rechts hoch runter, rechts+hoch, 30grad (0 rechts, 90 hoch), nichts
# Nach jedem Befehl liegt das Bild in ausgabe/kabine-<name>/bild.png, alle früheren daneben als bild-001.jpg …
set -euo pipefail
cd "$(dirname "$0")/.."
hilfe() { sed -n '2,10s/^# \?//p' "$0"; exit 2; }
[ $# -ge 2 ] || hilfe
[ "$1" = start ] && N=$2 || N=$1
[[ $N =~ ^[A-Za-z0-9_-]+$ ]] || { echo "Name: nur Buchstaben, Ziffern, - und _"; exit 2; }
D=ausgabe/kabine-$N; C=kabine-$(basename "$PWD")-$N
laeuft() { [ "$(docker inspect -f '{{.State.Running}}' "$C" 2>/dev/null)" = true ]; }
warte() {  # auf die Antwort mit dieser Nummer
  for _ in $(seq 1200); do
    [ -f $D/antwort.txt ] && [ "$(head -n1 $D/antwort.txt)" = "$1" ] && { tail -n +2 $D/antwort.txt; return; }
    [ $((++z % 20)) = 0 ] && ! laeuft && { echo "Die Kabine läuft nicht mehr:"; tail -5 $D/ausgabe.txt 2>/dev/null; exit 1; }
    sleep .05
  done
  echo "keine Antwort"; exit 1
}
z=0
schicke() {
  laeuft || { echo "Kabine $N läuft nicht, erst: kabine.sh start $N <Level>"; exit 1; }
  local nr=$(($(cat $D/nr) + 1)); echo $nr > $D/nr
  echo "$nr $*" > $D/befehl; warte $nr
}
bild() { echo "Bild: $PWD/$D/bild.png"; }
spiel() {
  local t; t=$(schicke spiel "$1"); echo "$t"
  if [[ $t =~ ^Bild\ ([0-9]+) ]]; then  # klein aufheben, für den Bogen am Ende
    python3 -c "import sys; from PIL import Image; Image.open(sys.argv[1]).convert('RGB').save(sys.argv[2], quality=80)" $D/bild.png "$D/bild-$(printf %03d "${BASH_REMATCH[1]}").jpg" 2>/dev/null || true
  fi
}
if [ "$1" = start ]; then
  [ $# -ge 3 ] || hilfe
  ! laeuft || { echo "$N läuft schon, erst: kabine.sh $N ende"; exit 1; }
  [ -x bau-pc/staubhelden ] || { echo "erst tools/bauen.sh pc"; exit 1; }
  mkdir -p $D; rm -f $D/antwort.txt $D/befehl $D/verlauf.txt $D/bild*.png $D/bild-*.jpg; echo 0 > $D/nr
  docker run -d --init --rm --name "$C" -u "$(id -u):$(id -g)" -e HOME=/tmp -e KABINE="$N" -e SPIELER="${4:-1}" -e STUFE="${5:-1}" -e STAUB_PROBEN="${STAUB_PROBEN:-2}" -v "$PWD:/w" -w /w staubhelden-pc \
    bash -c "xvfb-run -a -s '-screen 0 1280x720x24' ./bau-pc/staubhelden --kabine $(printf %q "$3") > $D/ausgabe.txt 2>&1" > /dev/null
  warte 0; bild; exit
fi
case $2 in
  tafel) schicke tafel; bild ;;
  spiel) [ $# = 3 ] || hilfe; spiel "$3"; bild ;;
  nachspielen) grep -v '^#' "$3" | cut -d'|' -f2 | while read -r b; do spiel "$b"; done; bild ;;
  ende) schicke ende || true; docker stop -t 3 "$C" > /dev/null 2>&1 || true; echo "Verlauf: $PWD/$D/verlauf.txt" ;;
  *) hilfe ;;
esac
