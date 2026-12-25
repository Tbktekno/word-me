#!/bin/bash
set -eu
mkdir -p pkg/usr/bin
inc=${QT_INC:-/usr/include/x86_64-linux-gnu/qt5}
g++ -std=c++17 -O2 -fPIC -I"$inc" -I"$inc/QtWidgets" -I"$inc/QtCore" -I"$inc/QtGui" -I"$inc/QtPrintSupport" -c qt.cpp -o qt.o
rustc --edition=2021 -O main.rs -C link-arg=qt.o -C link-arg=-l:libQt5PrintSupport.so.5 -C link-arg=-l:libQt5Widgets.so.5 -C link-arg=-l:libQt5Gui.so.5 -C link-arg=-l:libQt5Core.so.5 -C link-arg=-lstdc++ -o pkg/usr/bin/lembar
strip pkg/usr/bin/lembar
find pkg -type d -exec chmod 755 {} +
find pkg -type f -exec chmod 644 {} +
chmod 755 pkg/usr/bin/lembar
dpkg-deb --root-owner-group -Zxz --build pkg ../lembar_1.0_amd64.deb
