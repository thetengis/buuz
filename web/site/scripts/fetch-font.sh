#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
# Copyright 2026 the Buuz contributors
#
# Download src/fonts/nunito-buuz.woff2: one variable Nunito file (OFL 1.1, see
# src/fonts/OFL.txt) with Latin, Cyrillic and the extra letters of the typing
# languages (ө ү ғ қ ң ұ һ ә ґ). The fontsource subsets put the space, а-я and
# ө/ү in three files, so Chrome cuts Mongolian text into many runs, and a long
# text in the output box took about 75 ms of layout per key on a slow phone
# (#156). One file takes about 14 ms. Run this only to change the letters.
set -euo pipefail
cd "$(dirname "$0")/.."

chars=$(python3 - <<'PY'
import urllib.parse
r = lambda a, b: "".join(chr(c) for c in range(a, b))
extra = [0x490, 0x491, 0x492, 0x493, 0x49A, 0x49B, 0x4A2, 0x4A3, 0x4AE, 0x4AF, 0x4B0, 0x4B1, 0x4BA, 0x4BB, 0x4D8, 0x4D9, 0x4E8, 0x4E9]
text = r(0x20, 0x7F) + r(0xA0, 0x100) + r(0x400, 0x460) + "".join(map(chr, extra)) + "–—‘’‚“”„…•‹›€№−←↑→↓"
print(urllib.parse.quote(text))
PY
)
ua="Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/120 Safari/537.36"
css=$(curl -fsS -A "$ua" "https://fonts.googleapis.com/css2?family=Nunito:wght@200..1000&display=swap&text=$chars")
url=$(printf '%s' "$css" | grep -o 'url([^)]*)' | head -1 | sed 's/^url(//; s/)$//')
curl -fsS -o src/fonts/nunito-buuz.woff2 "$url"
printf '%s\n' "$css" | grep unicode-range
echo "Copy the unicode-range above into the @font-face rule in src/style.css."
