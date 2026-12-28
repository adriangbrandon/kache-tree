#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Space/time of the multiplication for several block sizes.
#   scripts/run-mult.sh                        synthetic matrices (1000 x 1000)
#   scripts/run-mult.sh <pairs_dir> <logside>  your own .pairs files
# Environment: BUILD (default: build), OUT (default: exp), BLOCKS (default: "128 512 2048 8192")
set -euo pipefail
BUILD=${BUILD:-build}; OUT=${OUT:-exp}; BLOCKS=${BLOCKS:-128 512 2048 8192}
mkdir -p "$OUT"
if [ $# -ge 2 ]; then
    PAIRS=$1; LOGSIDE=$2
else
    PAIRS=$OUT/pairs; LOGSIDE=10
    mkdir -p "$PAIRS"
    "$BUILD/generate-syntheticN" 1000 10000 "$PAIRS" 20 > /dev/null
fi
echo "b;total_bytes;ms_per_mult"
for b in $BLOCKS; do
    "$BUILD/build-kache-tree" "$PAIRS" "$OUT/kache" "$LOGSIDE" "$b" > /dev/null
    echo "$b;$("$BUILD/exp-mult" "$OUT/kache-$b" 2>&1 >/dev/null)"
done
