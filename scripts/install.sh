#!/bin/sh
# Installs the compiler from an archive of a release.
#
#   scripts/install.sh                  gets the archive for this system from METE_URL
#   scripts/install.sh FOLDER           takes it from FOLDER, `SHA256SUMS` too
#
# It goes to ~/.mete/versions/VERSION (METE_HOME names another folder than
# ~/.mete), and ~/.mete/bin/mete leads to it. To take it away: remove both.
# For Windows: unpack the .zip anywhere and put its `bin` in the PATH.
set -eu
from=${1:-}
home=${METE_HOME:-$HOME/.mete}

fail() {
	echo "error: $1" >&2
	exit 1
}

case $(uname -s) in
	Darwin) os=macos ;;
	Linux) os=linux ;;
	*) fail "there is no archive for $(uname -s) here" ;;
esac
case $(uname -m) in
	arm64 | aarch64) arch=aarch64 ;;
	x86_64 | amd64) arch=x86_64 ;;
	*) fail "there is no archive for $(uname -m)" ;;
esac

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
# `get FILE`: a file of the release into $work.
get() {
	if [ -n "$from" ]; then
		cp "$from/$1" "$work/$1"
	else
		[ -n "${METE_URL:-}" ] || fail "name the folder with the archives, or in METE_URL the address they are at"
		curl -fsSL -o "$work/$1" "$METE_URL/$1"
	fi
}
get SHA256SUMS
line=$(grep -- "-$arch-$os\.tar\.gz\$" "$work/SHA256SUMS") || fail "the release has nothing for $arch-$os"
hash=${line%% *}
file=${line##* }
get "$file"
if command -v sha256sum > /dev/null; then
	got=$(sha256sum "$work/$file")
else
	got=$(shasum -a 256 "$work/$file")
fi
[ "${got%% *}" = "$hash" ] || fail "$file is damaged: its SHA-256 is not the one of SHA256SUMS"

version=${file#mete-}
version=${version%-"$arch-$os".tar.gz}
tar -xzf "$work/$file" -C "$work"
to=$home/versions/$version
mkdir -p "$home/versions" "$home/bin"
rm -rf "$to"
mv "$work/${file%.tar.gz}" "$to"
ln -sfn "$to/bin/mete" "$home/bin/mete"
"$home/bin/mete" --version
case :$PATH: in
	*":$home/bin:"*) ;;
	*) echo "Put $home/bin in the PATH:  export PATH=\"$home/bin:\$PATH\"" ;;
esac
