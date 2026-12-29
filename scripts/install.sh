#!/bin/sh
# Installs the compiler from an archive of a release.
#
#   scripts/install.sh                  gets the archive for this system from GitHub
#   scripts/install.sh FOLDER           takes it from FOLDER, `SHA256SUMS` too
#
# METE_VERSION names another version, METE_URL another address the files are at.
# It goes to ~/.mete/versions/VERSION (METE_HOME names another folder than
# ~/.mete), ~/.mete/bin/mete leads to it, and that folder is put in the PATH by a
# line in the shell's own file. To take it away: remove ~/.mete and that line.
# For Windows: scripts/install.ps1.
set -eu
release=1.0.0-beta.1

# All of it is a function: a script that came only in part does nothing.
main() {
	from=${1:-}
	home=${METE_HOME:-$HOME/.mete}
	url=${METE_URL:-https://github.com/algolandlabs/mete/releases/download/v${METE_VERSION:-$release}}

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
			curl -fsSL -o "$work/$1" "$url/$1" || fail "$url/$1 was not got"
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
		*":$home/bin:"*) echo "Next: mete new hello" ;;
		*) add_to_path "$home/bin" ;;
	esac
}

# Puts the folder $1 in the PATH of new terminals: a line in the file that the
# user's shell reads, once.
add_to_path() {
	line="export PATH=\"$1:\$PATH\""
	case ${SHELL##*/} in
		zsh) rc=${ZDOTDIR:-$HOME}/.zshrc ;;
		bash)
			rc=$HOME/.bashrc
			# A terminal of macOS starts a login shell, which reads only the first
			# of these: a new one would hide those after it.
			if [ "$os" = macos ]; then
				rc=$HOME/.bash_profile
				for f in "$HOME/.bash_profile" "$HOME/.bash_login" "$HOME/.profile"; do
					if [ -f "$f" ]; then
						rc=$f
						break
					fi
				done
			fi
			;;
		fish)
			rc=${XDG_CONFIG_HOME:-$HOME/.config}/fish/conf.d/mete.fish
			line="set -gx PATH \"$1\" \$PATH"
			;;
		*) rc=$HOME/.profile ;;
	esac
	if ! grep -qsF "$line" "$rc"; then
		if ! { mkdir -p "$(dirname "$rc")" && printf '\n# Mete\n%s\n' "$line" >> "$rc"; } 2> /dev/null; then
			echo "$rc cannot be written. Put this line where your shell reads it:  $line"
			return
		fi
	fi
	echo "$1 is in the PATH ($rc)."
	echo "Open a new terminal, then: mete new hello"
}
main "$@"
