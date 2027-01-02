#!/bin/sh
# Pictures of the game on one sheet: tests/shoot.sh BUILD OUT.png SIZE COLUMNS "SCENES of tests/look.py" PICTURES...
#   tests/shoot.sh build-test /tmp/a.png 900x900 4 "chest carry hero2" c_front c_side b_left p_aim p_fall
set -e
root=$(cd "$(dirname "$0")/.." && pwd); b=$1; out=$2; size=$3; cols=$4; scenes=$5; shift 5; t=$(mktemp -d)
python3 "$root/tests/look.py" "$b"; "$b/look" --out "$t" --size "$size" $scenes | grep "errors\|SPEED\|SOLES\|FIGHTS" || true
python3 - "$t" "$out" "$cols" "$@" <<'P'
import sys
from PIL import Image
t, out, c, n = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4:]; im = [Image.open("%s/%s.png" % (t, k)).convert("RGB") for k in n]; w = 1920//c; h = im[0].height*w//im[0].width
s = Image.new("RGB", (c*w, -(-len(im)//c)*h)); [s.paste(i.resize((w, h)), (k % c*w, k//c*h)) for k, i in enumerate(im)]; s.save(out)
P
rm -r "$t"
