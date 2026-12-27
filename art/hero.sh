#!/bin/sh
# Builds the main character from nothing: body, clothes, paint, model. About a minute. Then build the game.
#   art/hero.sh          all of it
#   art/hero.sh paint    only colours and the model file (art/hero_paint.py), from the last run of Blender
# What it needs lies in ~/.cache/gridlock-art/hero and is fetched if it is missing: the Blender add-on MPFB (a tool, GPL, not part of the game) and the
# CC0 skin, eyes and eyebrows of MakeHuman. Blender (Flatpak) gets its own settings folder there, the user's Blender stays as it is.
# To look at him in Blender: ~/.cache/gridlock-art/hero/hero.blend. Python needs numpy, scipy and Pillow.
set -e
art=$(cd "$(dirname "$0")" && pwd); c=${GRIDLOCK_ART:-$HOME/.cache/gridlock-art/hero}; mkdir -p "$c"
python3 "$art/hero_get.py" "$c"
if [ "$1" != paint ]; then
  flatpak run --env=BLENDER_USER_RESOURCES="$c/bl" org.blender.Blender --background --python-exit-code 3 --python "$art/hero.py" -- "$c/pack" "$c/hero.npz" "$c" 2>&1 |
    grep -v "INFO\|WARN\|OBJ\|Saved\|Applied modifier"
fi
python3 "$art/hero_paint.py" "$c/hero.npz" "$c/pack"
