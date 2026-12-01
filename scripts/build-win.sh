#!/bin/bash
# Build a Windows-hosted (x86_64-w64-mingw32, UCRT, posix threads, SEH) gcc/g++ from a GCC source
# tree, as a Canadian cross on Linux, and package it as a zip.
#
#   usage: build-win.sh <gcc-source-dir>        (env: J=12 parallel jobs)
#
# Everything lives under /opt/p3294/win:
#   src/     downloaded tarballs (verified) and unpacked binutils / mingw-w64 / gmp / mpfr / mpc
#   build/   build dirs; stamps/ marks the steps that do not depend on the gcc commit
#   cross/   linux -> mingw cross toolchain (same gcc source; needed to build the target libs)
#   deps-win/ static gmp/mpfr/mpc for the mingw host
#   gcc-token-injection-win64-ucrt/   final relocatable prefix (recreated on every run)
# Rerun on a newer commit: downloads, binutils, mingw-w64, gmp/mpfr/mpc are reused; both gcc
# builds are incremental `make` in their existing build dirs (keyed by the source dir's name).
set -euo pipefail

W=/opt/p3294/win
SRC=$(readlink -f "${1:?usage: build-win.sh <gcc-source-dir>}")
J=${J:-12}
T=x86_64-w64-mingw32
BLD=x86_64-linux-gnu
BINUTILS=binutils-2.47
MINGW=mingw-w64-v14.0.0
GMP=gmp-6.3.0
MPFR=mpfr-4.2.2
MPC=mpc-1.4.1
MINGW_URL=https://sourceforge.net/projects/mingw-w64/files/mingw-w64/mingw-w64-release
MINGW_KEY=CAF5641F74F7DFBA88AE205693BDB53CD4EBC740   # mingw-w64 release signing key

SHA=$(git -C "$SRC" rev-parse --short=11 HEAD)
TAG=$(basename "$SRC")
S=$W/src B=$W/build ST=$W/build/stamps L=$W/logs
X=$W/cross D=$W/deps-win
PFX=gcc-token-injection-win64-ucrt
P=$W/$PFX
mkdir -p "$S" "$B" "$ST" "$L" "$X" "$D"
export PATH=$X/bin:$PATH
T0=$(date +%s)

say() { echo "[$(( $(date +%s) - T0 ))s] $*"; }
# run NAME FUNC: run FUNC with output to logs/NAME.log
run() {
  say "$1"
  if ! ( set -euo pipefail; "$2" ) > "$L/$1.log" 2>&1; then
    tail -40 "$L/$1.log"; echo "FAILED: $1 (see $L/$1.log)"; exit 1
  fi
}
# once NAME FUNC: like run, but skipped when already done
once() { if [ -e "$ST/$1" ]; then say "$1 (cached)"; else run "$1" "$2"; touch "$ST/$1"; fi; }

# ---------------------------------------------------------------- downloads
fetch() {
  export GNUPGHOME=$S/gnupg; mkdir -p "$GNUPGHOME"; chmod 700 "$GNUPGHOME"
  cd "$S"
  get() { [ -s "$2" ] || { curl -fL --retry 3 -o "$2.part" "$1" && mv "$2.part" "$2"; }; }
  get https://ftp.gnu.org/gnu/gnu-keyring.gpg gnu-keyring.gpg
  get https://ftp.gnu.org/gnu/binutils/$BINUTILS.tar.xz $BINUTILS.tar.xz
  get https://ftp.gnu.org/gnu/binutils/$BINUTILS.tar.xz.sig $BINUTILS.tar.xz.sig
  get https://ftp.gnu.org/gnu/gmp/$GMP.tar.xz $GMP.tar.xz
  get https://ftp.gnu.org/gnu/gmp/$GMP.tar.xz.sig $GMP.tar.xz.sig
  get https://ftp.gnu.org/gnu/mpfr/$MPFR.tar.xz $MPFR.tar.xz
  get https://ftp.gnu.org/gnu/mpfr/$MPFR.tar.xz.sig $MPFR.tar.xz.sig
  get https://ftp.gnu.org/gnu/mpc/$MPC.tar.xz $MPC.tar.xz
  get https://ftp.gnu.org/gnu/mpc/$MPC.tar.xz.sig $MPC.tar.xz.sig
  get $MINGW_URL/$MINGW.tar.bz2/download $MINGW.tar.bz2
  get $MINGW_URL/$MINGW.tar.bz2.sig/download $MINGW.tar.bz2.sig
  for f in $BINUTILS $GMP $MPFR $MPC; do
    gpg --batch --no-default-keyring --keyring ./gnu-keyring.gpg --verify $f.tar.xz.sig $f.tar.xz
  done
  # mingw-w64: its key is not in the GNU keyring; fetch it by full fingerprint and verify.
  # A failure here is reported but not fatal (sha256 is recorded in the log either way).
  if gpg --batch --keyserver hkps://keyserver.ubuntu.com --recv-keys $MINGW_KEY &&
     gpg --batch --verify $MINGW.tar.bz2.sig $MINGW.tar.bz2; then
    echo "mingw-w64 signature OK" | tee mingw-sig.status
  else
    echo "mingw-w64 signature NOT VERIFIED" | tee mingw-sig.status
  fi
  sha256sum *.tar.* | tee SHA256SUMS
  for f in $BINUTILS $GMP $MPFR $MPC; do [ -d $f ] || tar xf $f.tar.xz; done
  # patch: GCC 16+ predeclares __stack_chk_guard as uintptr_t; v14.0.0 defines it as void*
  [ -d $MINGW ] || { tar xf $MINGW.tar.bz2
    patch -d $MINGW -p0 < $W/patches/mingw-w64-stack_chk_guard-uintptr.patch; }
}

# ---------------------------------------------------------------- stage 1: linux -> mingw cross
binutils_cross() {
  mkdir -p $B/binutils-cross; cd $B/binutils-cross
  $S/$BINUTILS/configure --prefix=$X --target=$T --disable-multilib --disable-nls --disable-werror \
    --disable-gprofng
  make -j$J; make install
}
MINGW_INST=()   # mingw-w64 build dirs whose `make install DESTDIR=` populates <prefix>/$T
headers() {
  mkdir -p $B/mingw-headers; cd $B/mingw-headers
  $S/$MINGW/mingw-w64-headers/configure --host=$T --prefix=/$T --with-default-msvcrt=ucrt
  make install DESTDIR=$X
}
GCC_COMMON=(--target=$T --enable-languages=c,c++ --disable-multilib --disable-nls
  --enable-checking=release --disable-bootstrap --enable-threads=posix --disable-lto
  --disable-libgomp --disable-libssp --disable-libquadmath --disable-libvtv --disable-libitm
  --disable-libstdcxx-pch --with-gnu-as --with-gnu-ld --without-isl
  "--with-pkgversion=token-injection win64-ucrt"
  CFLAGS=-O2 CXXFLAGS=-O2 CFLAGS_FOR_TARGET=-O2 CXXFLAGS_FOR_TARGET=-O2)
GX=$B/gcc-cross-$TAG
GW=$B/gcc-win-$TAG
gcc_cross_configure() {
  mkdir -p $GX; cd $GX
  [ -e Makefile ] || $SRC/configure --prefix=$X "${GCC_COMMON[@]}"
}
gcc_cross_compiler() { cd $GX; make -j$J all-gcc; make install-gcc; }
crt() {
  mkdir -p $B/mingw-crt; cd $B/mingw-crt
  $S/$MINGW/mingw-w64-crt/configure --host=$T --prefix=/$T --with-default-msvcrt=ucrt \
    --disable-lib32 --enable-lib64
  make -j$J; make install DESTDIR=$X
}
winpthreads() {
  mkdir -p $B/winpthreads; cd $B/winpthreads
  $S/$MINGW/mingw-w64-libraries/winpthreads/configure --host=$T --prefix=/$T \
    --enable-shared --enable-static CFLAGS=-O2
  make -j$J; make install DESTDIR=$X
}
gcc_cross_all() { cd $GX; make -j$J; make install; }

# ---------------------------------------------------------------- stage 2: mingw-hosted pieces
deps_win() {
  mkdir -p $B/gmp-win; cd $B/gmp-win      # -std=gnu17: gmp 6.3.0 configure is not C23 clean
  $S/$GMP/configure --build=$BLD --host=$T --prefix=$D --disable-shared --enable-static \
    CC="$T-gcc -std=gnu17" CC_FOR_BUILD=gcc
  make -j$J; make install
  mkdir -p $B/mpfr-win; cd $B/mpfr-win
  $S/$MPFR/configure --build=$BLD --host=$T --prefix=$D --disable-shared --enable-static --with-gmp=$D
  make -j$J; make install
  mkdir -p $B/mpc-win; cd $B/mpc-win
  $S/$MPC/configure --build=$BLD --host=$T --prefix=$D --disable-shared --enable-static \
    --with-gmp=$D --with-mpfr=$D
  make -j$J; make install
}
binutils_win() {
  mkdir -p $B/binutils-win; cd $B/binutils-win
  $S/$BINUTILS/configure --build=$BLD --host=$T --target=$T --prefix=$P --disable-multilib \
    --disable-nls --disable-werror --disable-gprofng CFLAGS=-O2 CXXFLAGS=-O2 LDFLAGS=-static
  make -j$J
}
# The final prefix is recreated from scratch: mingw-w64 runtime + binutils first (the gcc build
# wants the system headers at <sysroot>/x86_64-w64-mingw32/include), gcc is installed afterwards.
prefix_base() {
  rm -rf /opt/p3294/win/gcc-token-injection-win64-ucrt
  mkdir -p $P
  for d in mingw-headers mingw-crt winpthreads; do make -C $B/$d install DESTDIR=$P; done
  make -C $B/binutils-win install
}
gcc_win() {
  mkdir -p $GW; cd $GW
  [ -e Makefile ] || $SRC/configure --build=$BLD --host=$T --prefix=$P \
    --with-sysroot=$P --with-native-system-header-dir=/$T/include \
    --with-gmp=$D --with-mpfr=$D --with-mpc=$D "${GCC_COMMON[@]}" LDFLAGS=-static
  make -j$J; make install
}
package() {
  cd $P
  # runtime DLLs for users' programs next to the compiler
  for f in libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll; do
    [ -e bin/$f ] || cp -v "$(find . -name $f | head -1)" bin/
  done
  find . -name '*.la' -delete
  find . -name '*.exe' -exec $T-strip {} +
  find . -name '*.dll' -exec $T-strip --strip-unneeded {} +
  rm -rf /opt/p3294/win/gcc-token-injection-win64-ucrt/share/man \
         /opt/p3294/win/gcc-token-injection-win64-ucrt/share/info
  { echo "gcc source commit: $SHA ($(git -C $SRC log -1 --format=%cd --date=short))"
    echo "target/host: $T, UCRT, posix threads (winpthreads), SEH"
    echo "$BINUTILS, $MINGW (--with-default-msvcrt=ucrt), $GMP, $MPFR, $MPC"
    echo "built $(date -u +%F) by build-win.sh"; } > BUILD-INFO.txt
  cd $W
  ZIP=$W/gcc-token-injection-$SHA-$T-ucrt.zip
  [ ! -e "$ZIP" ] || mv "$ZIP" "$ZIP.old"
  zip -qr "$ZIP" $PFX
  ls -l "$ZIP"
}

once fetch fetch
once binutils-cross binutils_cross
once mingw-headers headers
run  gcc-cross-configure gcc_cross_configure
if [ ! -e "$ST/winpthreads" ]; then
  run  gcc-cross-compiler gcc_cross_compiler
  once mingw-crt crt
  once winpthreads winpthreads
fi
run  gcc-cross-all gcc_cross_all
once deps-win deps_win
once binutils-win binutils_win
run  prefix-base prefix_base
run  gcc-win gcc_win
run  package package
say "done: $W/gcc-token-injection-$SHA-$T-ucrt.zip"
