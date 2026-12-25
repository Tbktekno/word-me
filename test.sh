#!/bin/bash
set -eu
tmp=$(mktemp -d)
rustc --edition=2021 --test main.rs -C link-arg=-l:libhunspell-1.7.so.0 -o "$tmp/tests"
"$tmp/tests"
cp -r build.sh main.rs review.rs qt.cpp icons.h Banda.html "$tmp/"
cd "$tmp"
CXXFLAGS=-DLEMBAR_TEST bash build.sh
XDG_CONFIG_HOME="$tmp" QT_QPA_PLATFORM=offscreen timeout 20 pkg/usr/bin/lembar "$tmp/Banda.html"
test "$(pdfinfo test-pages.pdf | awk '/^Pages:/ {print $2}')" = 2
pdftotext -f 1 -l 1 test-pages.pdf - | grep -q Halo
pdftotext -f 2 -l 2 test-pages.pdf - | grep -q Dunia
echo "Tes berhasil. Hasil render berada di $tmp"
