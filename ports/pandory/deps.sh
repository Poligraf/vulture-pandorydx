#!/bin/sh
# Build the libraries the device lacks, for Vulture: SDL_mixer 1.2, SDL_ttf 1.2, libtheora (decoder, static); copy ogg/vorbis/png.
# Usage: sh deps.sh [--sdk DIR] [--out DIR]   (default out: <port>/../deps ; build.sh --deps <out>/arm uses the result)
set -e
SDK=/opt/pandorydx; OUT=""
while [ $# -gt 0 ]; do case "$1" in --sdk) SDK=$2; shift 2;; --out) OUT=$2; shift 2;; *) echo "unknown option $1" >&2; exit 2;; esac; done
HERE=$(cd "$(dirname "$0")" && pwd); [ -n "$OUT" ] || OUT=$HERE/../../../deps
mkdir -p "$OUT"; OUT=$(cd "$OUT" && pwd); A=$OUT/arm
TCD=$SDK/existing_toolchain_gcc_6.3.1_linaro; T=$TCD/bin/arm-linux-gnueabihf; C=$SDK/ports/.cache; L=$SDK/precompiles_sdl1_with_gl4es; LIBS=$SDK/libraries_from_pandoradx
# $C/sdl12-inc (SDL 1.2 headers from sdl12-compat release-1.2.64), $C/hypseus-deps (ARM ogg/vorbis + headers), $C/openbor-deps (ARM libpng16 + png headers), $C/openclaw-deps/freetype-2.8.1.tar.gz (headers only)
for f in "$C/sdl12-inc/SDL/SDL.h" "$C/hypseus-deps/lib/libvorbis.so.0" "$C/openbor-deps/lib/libpng16.so.16"; do [ -e "$f" ] || { echo "missing $f" >&2; exit 1; }; done
ARCH="-mcpu=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard"; CF="$ARCH -O3 -fPIC"
mkdir -p "$A/include" "$A/lib/shared" "$OUT/ft"; cd "$OUT"
[ -d sdl-mixer12 ] || git clone -q --depth 1 -b SDL-1.2 https://github.com/libsdl-org/SDL_mixer sdl-mixer12
[ -d sdl-ttf12 ] || git clone -q --depth 1 -b SDL-1.2 https://github.com/libsdl-org/SDL_ttf sdl-ttf12
[ -d libtheora ] || git clone -q --depth 1 -b v1.2.0 https://github.com/xiph/theora libtheora
tar xzf "$C/openclaw-deps/freetype-2.8.1.tar.gz" -C ft --strip-components=1 --wildcards '*/include/*'
# ogg/vorbis (ARM, from the toolchain cache), png
cp -r "$C/hypseus-deps/include/ogg" "$C/hypseus-deps/include/vorbis" "$A/include/"
cp "$C/hypseus-deps/lib/libogg.so.0" "$C/hypseus-deps/lib/libvorbis.so.0" "$C/hypseus-deps/lib/libvorbisfile.so.3" "$A/lib/shared/"
cp "$C/openbor-deps/include/png.h" "$C/openbor-deps/include/pngconf.h" "$C/openbor-deps/include/pnglibconf.h" "$A/include/"
cp "$C/openbor-deps/lib/libpng16.so.16" "$A/lib/shared/"
(cd "$A/lib/shared" && ln -sf libogg.so.0 libogg.so && ln -sf libvorbis.so.0 libvorbis.so && ln -sf libvorbisfile.so.3 libvorbisfile.so && ln -sf libpng16.so.16 libpng16.so)
# libtheora decoder, plain C, static
mkdir -p obj-theora; cp -r libtheora/include/theora "$A/include/"
for f in apiwrapper bitpack decapiwrapper decinfo decode dequant fragment huffdec idct info internal quant state; do
  $T-gcc $ARCH -O3 -Ilibtheora/include -Ilibtheora/lib -I"$A/include" -c libtheora/lib/$f.c -o obj-theora/$f.o; done
$T-ar rcs "$A/lib/libtheoradec.a" obj-theora/*.o
# SDL_ttf 1.2 (one file)
$T-gcc $CF -I$C/sdl12-inc -I$C/sdl12-inc/SDL -I"$OUT/ft/include" -shared sdl-ttf12/SDL_ttf.c -o "$A/lib/shared/libSDL_ttf-2.0.so.0" -Wl,-soname,libSDL_ttf-2.0.so.0 \
  $L/libSDL-1.2.so.0 $LIBS/libfreetype.so.6 -lm -Wl,-rpath-link,$LIBS -Wl,--allow-shlib-undefined
ln -sf libSDL_ttf-2.0.so.0 "$A/lib/shared/libSDL_ttf.so"; cp sdl-ttf12/SDL_ttf.h "$A/include/"
# SDL_mixer 1.2: WAV and Ogg only
rm -rf build-mixer; mkdir build-mixer; cd build-mixer
SDL_CFLAGS="-I$C/sdl12-inc/SDL" SDL_LIBS="$L/libSDL-1.2.so.0" CC=$T-gcc CFLAGS="$CF -I$C/sdl12-inc/SDL -I$A/include" LDFLAGS="-L$A/lib/shared -Wl,-rpath-link,$LIBS -Wl,--allow-shlib-undefined" \
  ../sdl-mixer12/configure --host=arm-linux-gnueabihf --disable-sdltest --disable-music-mod --disable-music-mod-shared --disable-music-mp3 --disable-music-mp3-shared \
  --disable-music-flac --disable-music-flac-shared --disable-music-midi --enable-music-ogg --disable-music-ogg-shared --disable-music-cmd --prefix="$A/mixer" > ../logs-mixer-configure.log 2>&1
make -j8 CFLAGS="$CF -I$C/sdl12-inc/SDL -I$A/include" EXTRA_CFLAGS="-D_GNU_SOURCE=1 -I$C/sdl12-inc/SDL -fvisibility=hidden -DHAVE_SIGNAL_H -DHAVE_SETBUF -DWAV_MUSIC -DOGG_MUSIC" > ../logs-mixer-make.log 2>&1
cp -L build/.libs/libSDL_mixer-1.2.so.0.12.1 "$A/lib/shared/libSDL_mixer-1.2.so.0"; ln -sf libSDL_mixer-1.2.so.0 "$A/lib/shared/libSDL_mixer.so"; cp ../sdl-mixer12/SDL_mixer.h "$A/include/"
echo "deps ready: $A"
