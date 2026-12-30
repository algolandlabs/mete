#!/bin/sh
# Builds the compiler from nothing but its source and one binary, stage 0: an
# earlier compiler, named with its hash in `bootstrap.toml`.
#
#   stage 0  builds  stage 1    this source, by the code of the earlier compiler
#   stage 1  builds  stage 2    this source, by its own code
#   stage 2  builds  stage 3    the same bytes as stage 2, or something is wrong
#
#   scripts/bootstrap.sh            stage 0 is in build/stage0, or is downloaded
#   scripts/bootstrap.sh FOLDER     the archive of stage 0 is in FOLDER
#
# At the end build/mete is stage 2.
set -eu
from=${1:-}
[ -z "$from" ] || from=$(cd "$from" && pwd)
cd "$(dirname "$0")/.."

fail() {
	echo "error: $1" >&2
	exit 1
}

case $(uname -s) in
	Darwin) os=macos ;;
	Linux) os=linux ;;
	MINGW* | MSYS* | CYGWIN*) os=windows ;;
	*) fail "there is no stage 0 for $(uname -s)" ;;
esac
case $(uname -m) in
	arm64 | aarch64) arch=aarch64 ;;
	x86_64 | amd64) arch=x86_64 ;;
	*) fail "there is no stage 0 for $(uname -m)" ;;
esac
exe=
[ $os != windows ] || exe=.exe

# What bootstrap.toml says of a key: at its top, or in the table $2.
said() {
	awk -v key="$1" -v table="${2:-}" '
		/^\[/ { now = substr($0, 2, index($0, "]") - 2) }
		now == table && $1 == key { gsub(/^[^"]*"|"[^"]*$/, ""); print; exit }
	' bootstrap.toml
}
system=$arch-$os
file=$(said file "$system")
hash=$(said sha256 "$system")
[ -n "$file" ] || fail "bootstrap.toml names no stage 0 for $system"

mkdir -p build/stage0
archive=build/stage0/$file
[ -z "$from" ] || cp "$from/$file" "$archive"
if [ ! -f "$archive" ]; then
	url=$(said url)
	[ -n "$url" ] || fail "$archive is not there, and bootstrap.toml has no \`url\` to get it from"
	echo "stage 0: $url/$file"
	curl -fsSL -o "$archive.part" "$url/$file"
	mv "$archive.part" "$archive"
fi
if command -v sha256sum > /dev/null; then
	got=$(sha256sum "$archive")
else
	got=$(shasum -a 256 "$archive")
fi
[ "${got%% *}" = "$hash" ] || fail "$archive is not the file that bootstrap.toml names: its SHA-256 is ${got%% *}"
earlier=build/stage0/files
rm -rf "$earlier"
mkdir "$earlier"
case $file in
	*.zip)
		unzip -q "$archive" -d "$earlier"
		mv "$earlier"/*/* "$earlier"
		;;
	*) tar -xzf "$archive" -C "$earlier" --strip-components 1 ;;
esac

METE_STD_DIR=${METE_STD_DIR:-$PWD/lib/std}
METE_VENDOR_DIR=${METE_VENDOR_DIR:-$PWD/lib/vendor}
export METE_STD_DIR METE_VENDOR_DIR
[ -f "$METE_STD_DIR/lib.mete" ] || fail "there is no standard library at $METE_STD_DIR"

# `stage N FOLDER`: stage N, by the compiler in FOLDER. The program has one name in
# all of them: it holds its own.
stage() {
	echo "stage $1"
	mkdir -p "build/stage$1"
	"$2/mete$exe" build --release compiler/main.mete -o "build/stage$1/mete$exe"
}
stage 1 "$earlier/bin"
stage 2 build/stage1
stage 3 build/stage2
cmp "build/stage2/mete$exe" "build/stage3/mete$exe" || fail "stage 2 and stage 3 differ"
cp "build/stage2/mete$exe" "build/mete$exe.new"
mv "build/mete$exe.new" "build/mete$exe"
echo "build/mete$exe: stage 2 and stage 3 are the same"
