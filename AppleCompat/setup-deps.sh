#!/bin/bash
# Fetches and builds what the headless engine needs on an Apple Silicon Mac, all inside one folder.
# Nothing is installed system-wide; delete the folder to undo it.
# Needs Xcode (or its command line tools) and either uv or python3 (for cmake and ninja).
#
# Usage: AppleCompat/setup-deps.sh [folder, default .deps]
set -euo pipefail

repo=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "${1:-$repo/.deps}"
deps=$(cd "${1:-$repo/.deps}" && pwd)
mkdir -p "$deps/dl" "$deps/src" "$deps/install/include"
export MACOSX_DEPLOYMENT_TARGET=14.0

fetch() { # name sha256 url
	local file="$deps/dl/$1.tgz"
	[ -f "$file" ] || curl -fsSL --retry 2 -o "$file" "$3"
	echo "$2  $file" | shasum -a 256 -c - >/dev/null || { echo "Wrong checksum: $file" >&2; exit 1; }
	rm -rf "${deps:?}/src/$1"
	mkdir -p "$deps/src/$1"
	tar xzf "$file" -C "$deps/src/$1" --strip-components 1
}
fetch Python-2.7.18 da3080e3b488f648a3d7a4560ddee895284c3380b11d6de75edb986526b9a814 https://www.python.org/ftp/python/2.7.18/Python-2.7.18.tgz
fetch pybind11-2.9.2 6bd528c4dbe2276635dc787b6b1f2e5316cf6b49ee3e150264e455a0d68d19c1 https://github.com/pybind/pybind11/archive/refs/tags/v2.9.2.tar.gz
fetch pugixml-1.15 655ade57fa703fb421c2eb9a0113b5064bddb145d415dd1f88c79353d90d511a https://github.com/zeux/pugixml/releases/download/v1.15/pugixml-1.15.tar.gz
fetch CLI11-2.5.0 17e02b4cddc2fa348e5dbdbb582c59a3486fa2b2433e70a0c3bacb871334fd55 https://github.com/CLIUtils/CLI11/archive/refs/tags/v2.5.0.tar.gz
fetch SFML-3.1.0 91209a112c2bd0bc6f4ce0d5f3e413cfb48b57c0de59f5507dc81f71b1ad7a5c https://github.com/SFML/SFML/archive/refs/tags/3.1.0.tar.gz
fetch simde-0.8.2 ed2a3268658f2f2a9b5367628a85ccd4cf9516460ed8604eed369653d49b25fb https://github.com/simd-everywhere/simde/archive/refs/tags/v0.8.2.tar.gz

# --- cmake and ninja, in a virtual environment
if [ ! -x "$deps/venv/bin/cmake" ]; then
	if command -v uv >/dev/null; then
		uv venv -q "$deps/venv"
		uv pip install -q --python "$deps/venv/bin/python" cmake ninja
	else
		python3 -m venv "$deps/venv"
		"$deps/venv/bin/pip" install -q cmake ninja
	fi
fi
cmake="$deps/venv/bin/cmake"
ninja="$deps/venv/bin/ninja"

# --- CLI11: the engine includes the single-header name
cp -R "$deps/src/CLI11-2.5.0/include/CLI" "$deps/install/include/"
echo '#include <CLI/CLI.hpp>' > "$deps/install/include/CLI11.hpp"

# --- pugixml
"$cmake" -S "$deps/src/pugixml-1.15" -B "$deps/build-pugixml" -G Ninja -DCMAKE_MAKE_PROGRAM="$ninja" \
	-DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$deps/install" > "$deps/pugixml.log" 2>&1
"$ninja" -C "$deps/build-pugixml" install >> "$deps/pugixml.log" 2>&1

# --- Python 2.7.18. Its configure script predates arm64 Macs and stops at `arch`.
# UCS2 matches the Windows Python. _ctypes, _ssl and _tkinter don't get built; that is expected.
# setup.py doesn't find the SDK's zlib, so that module is compiled in through Setup.local.
/usr/bin/perl -0pi -e 's/(case `\/usr\/bin\/arch` in\n)(\s*)i386\)/$1$2arm64)\n$2\tMACOSX_DEFAULT_ARCH="arm64"\n$2\t;;\n$2i386)/g' "$deps/src/Python-2.7.18/configure"
rm -rf "$deps/build-python" && mkdir "$deps/build-python"
(
	cd "$deps/build-python"
	mkdir Modules
	echo "zlib zlibmodule.c -lz" > Modules/Setup.local # Before configure: make doesn't notice later changes.
	../src/Python-2.7.18/configure --prefix="$deps/python27" --enable-shared --enable-unicode=ucs2 --without-ensurepip \
		ac_cv_func_getentropy=no CC=clang CXX=clang++ \
		CFLAGS="-O2 -w -Wno-error=implicit-function-declaration -Wno-error=implicit-int -Wno-error=int-conversion -Wno-error=incompatible-function-pointer-types"
	make -j8
	make install
) > "$deps/python.log" 2>&1
"$deps/python27/bin/python2.7" -c 'import sys, random, cPickle, zlib; assert zlib.crc32("abc") & 0xffffffff == 0x352441c2; assert sys.maxunicode == 0xffff'

# --- Configure helper
cat > "$deps/configure.sh" <<END
#!/bin/sh
# Usage: configure.sh <build folder> [more cmake arguments]
build=\$1; shift
exec "$cmake" -S "$repo" -B "\$build" -G Ninja -DCMAKE_MAKE_PROGRAM="$ninja" -DCMAKE_BUILD_TYPE=Release \\
	-DCMAKE_OSX_DEPLOYMENT_TARGET=26.0 -DCMAKE_PREFIX_PATH="$deps/install" \\
	-DPython2_ROOT_DIR="$deps/python27" -DPython2_FIND_STRATEGY=LOCATION \\
	-DPYBIND11_INC_DIR="$deps/src/pybind11-2.9.2/include" -DSFML_INC_DIR="$deps/src/SFML-3.1.0/include" \\
	-DSIMDE_INC_DIR="$deps/src/simde-0.8.2" -DCLI11_INC_DIR="$deps/install/include" "\$@"
END
chmod +x "$deps/configure.sh"
echo "Dependencies ready in $deps"
