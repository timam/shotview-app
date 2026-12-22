#!/bin/sh
# Fetch Qt and build the RAW libraries for the oldest supported macOS on Apple silicon.
# Homebrew's copies only run on the macOS version of the machine that installed them.
set -eu

sdk=$1
minimum=$2
qt=https://download.qt.io/online/qtsdkrepository/mac_x64/desktop/qt6_6121/qt6_6121
qt_build=6.12.1-0-202611180803
qt_platform=MacOS-MacOS_26-Clang-MacOS-MacOS_26-X86_64-ARM64.7z

mkdir -p "$sdk/downloads"
sdk=$(cd "$sdk" && pwd)
# Rebuild when this script or the minimum macOS changes.
stamp="$minimum $(shasum -a 256 < "$0")"
if [ "$(cat "$sdk/stamp" 2>/dev/null)" = "$stamp" ]; then
    exit 0
fi

fetch() { # file, SHA-256, URL
    echo "$2  $sdk/downloads/$1" > "$sdk/downloads/$1.sha256"
    shasum -a 256 -c "$sdk/downloads/$1.sha256" >/dev/null 2>&1 && return
    echo "Downloading $1..."
    curl -fL --progress-bar --retry 3 -o "$sdk/downloads/$1" "$3"
    shasum -a 256 -c "$sdk/downloads/$1.sha256" >/dev/null
}
run() { # log name, command
    log="$sdk/$1.log"
    shift
    "$@" > "$log" 2>&1 || { tail -20 "$log" >&2; exit 1; }
}

fetch qtbase.7z e62976c77ce878b1aa04eac204a5e77eafe08cba7aae7fbf545f00b7df12978c \
    "$qt/qt.qt6.6121.clang_64/${qt_build}qtbase-$qt_platform"
fetch qtdeclarative.7z 08f53c1a370e2f86f9bc5f7c6b4987b385069f1573fc20555208b54040415106 \
    "$qt/qt.qt6.6121.clang_64/${qt_build}qtdeclarative-$qt_platform"
fetch qtsvg.7z ea786535052c13deea2a54124572df363a5c29d4de0908995f13ce2130df3860 \
    "$qt/qt.qt6.6121.clang_64/${qt_build}qtsvg-$qt_platform"
fetch qtimageformats.7z 3fb74cea5f8105f023082ddc0e4b62e6be5225cc431eab5a0c224f5a061cabd4 \
    "$qt/qt.qt6.6121.addons.qtimageformats.clang_64/${qt_build}qtimageformats-$qt_platform"
fetch LibRaw-0.22.3.tar.gz 789f3c33466210a1a0907f747a97c715d21bbf4af712f257fcbbd90111b227e4 \
    https://www.libraw.org/data/LibRaw-0.22.3.tar.gz
fetch libjpeg-turbo-3.2.2.tar.gz 6d47c2b56790451c118a7a5d6a905c7a0f0ca51ba7adeaf5321f576d95ed385a \
    https://github.com/libjpeg-turbo/libjpeg-turbo/releases/download/3.2.2/libjpeg-turbo-3.2.2.tar.gz
fetch llvm-project-23.1.8.src.tar.xz 3c29e3e3f31b01df916fabbbf3590bb1901e6e88f96daa1891f9722a33916433 \
    https://github.com/llvm/llvm-project/releases/download/llvmorg-23.1.8/llvm-project-23.1.8.src.tar.xz

echo "Preparing Qt and the RAW libraries for macOS $minimum. This takes a few minutes once..."
rm -rf "$sdk/qt" "$sdk/libs" "$sdk/src"
mkdir -p "$sdk/qt" "$sdk/src"
for part in qtbase qtdeclarative qtsvg qtimageformats; do
    tar xf "$sdk/downloads/$part.7z" -C "$sdk/qt"
done
cd "$sdk/src"
tar xf ../downloads/LibRaw-0.22.3.tar.gz
tar xf ../downloads/libjpeg-turbo-3.2.2.tar.gz
llvm=llvm-project-23.1.8.src
tar xf ../downloads/$llvm.tar.xz $llvm/openmp $llvm/cmake $llvm/runtimes $llvm/llvm/cmake $llvm/third-party/unittest

set -- -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$minimum" -DCMAKE_IGNORE_PREFIX_PATH=/opt/homebrew \
    -DCMAKE_INSTALL_PREFIX="$sdk/libs" -DCMAKE_INSTALL_NAME_DIR="$sdk/libs/lib" \
    -DCMAKE_SKIP_INSTALL_RPATH=ON
run jpeg cmake -S libjpeg-turbo-3.2.2 -B jpeg "$@" -DENABLE_STATIC=OFF -DWITH_JPEG8=ON -DWITH_TURBOJPEG=OFF
run jpeg cmake --build jpeg --parallel 4 --target install
run openmp cmake -S $llvm/runtimes -B openmp "$@" -DLLVM_ENABLE_RUNTIMES=openmp \
    -DLLVM_INCLUDE_TESTS=OFF -DLIBOMP_INSTALL_ALIASES=OFF
run openmp cmake --build openmp --parallel 4 --target install

cd LibRaw-0.22.3
export MACOSX_DEPLOYMENT_TARGET="$minimum"
flags="-O3 -arch arm64 -DUSE_X3FTOOLS -I$sdk/libs/include"
# libtool splits the usual "-Xpreprocessor -fopenmp", which Apple's linker driver then rejects.
run libraw ./configure --prefix="$sdk/libs" --disable-static --disable-examples --disable-lcms \
    CFLAGS="$flags" CXXFLAGS="$flags" LDFLAGS="-L$sdk/libs/lib" LIBS=-lomp \
    ax_cv_c_openmp=-Wp,-fopenmp
run libraw make -j4 install
echo "$stamp" > "$sdk/stamp"
