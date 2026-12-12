#!/bin/sh
#
# Build Aleph One JP for Linux (autotools, --enable-japanese).
#
#   ./build-linux.sh             build inside Docker (Ubuntu 24.04, see Dockerfile.linux)
#   ./build-linux.sh --native    build on this Linux machine with installed packages
#                                (the package list is in Dockerfile.linux)
#   --package                    also make dist/AlephOneJP-<YYYYMMDD>-Linux-<arch>.tar.gz
#                                (the install tree plus README, licenses, documentation
#                                and extras in usr/local/share/doc/AlephOneJP)
#
# The source tree is copied before building, so the checkout is not modified.
# The result is installed into dist/linux (prefix /usr/local):
#   dist/linux/usr/local/bin/alephone, dist/linux/usr/local/share/AlephOneJP, ...
#
# Environment overrides:
#   CONFIGURE_OPTIONS   extra ./configure options
#   DOCKER              docker command (default: docker; e.g. podman)
#   IMAGE               image tag (default: alephone-jp-linux-build)

set -eu

ROOT=$(cd "$(dirname "$0")" && pwd)
OUT="$ROOT/dist/linux"
CONFIGURE_OPTIONS=${CONFIGURE_OPTIONS:-}
DOCKER=${DOCKER:-docker}
IMAGE=${IMAGE:-alephone-jp-linux-build}

# Runs inside the container (or natively): $1 = source, $2 = install destination.
build_in() {
	src=$1
	dest=$2
	work=$(mktemp -d)
	trap 'rm -rf "$work"' EXIT
	echo "==> Copying sources"
	# Skip VCS data, local dependency trees and anything a previous in-tree build left behind.
	(cd "$src" && tar cf - \
		--exclude=./.git --exclude=./vcpkg/installed-* --exclude=./vcpkg_installed \
		--exclude=./vcpkg_binary --exclude=./build --exclude=./dist \
		--exclude=./config.status --exclude=./config.log --exclude=./config.h \
		--exclude=./stamp-h1 --exclude=./autom4te.cache \
		--exclude='*.o' --exclude='*.a' --exclude=Makefile --exclude=.deps \
		.) | (cd "$work" && tar xf -)
	cd "$work"
	echo "==> Configuring"
	autoreconf -i
	# shellcheck disable=SC2086
	./configure --prefix=/usr/local --enable-japanese $CONFIGURE_OPTIONS
	echo "==> Building"
	make -j"$(nproc)"
	rm -rf "$dest"/*
	make install DESTDIR="$dest"
	echo "==> Installed into $dest"
}

NATIVE=
PACKAGE=
for arg in "$@"; do
	case "$arg" in
		--inside) build_in /src /out; exit 0 ;;
		--native) NATIVE=1 ;;
		--package) PACKAGE=1 ;;
		*) echo "usage: $0 [--native] [--package]" >&2; exit 1 ;;
	esac
done

mkdir -p "$OUT"
if [ -n "$NATIVE" ]; then
	build_in "$ROOT" "$OUT"
else
	echo "==> Preparing build image $IMAGE"
	"$DOCKER" build -t "$IMAGE" - < "$ROOT/Dockerfile.linux"

	"$DOCKER" run --rm \
		--user "$(id -u):$(id -g)" \
		-e CONFIGURE_OPTIONS="$CONFIGURE_OPTIONS" \
		-v "$ROOT":/src:ro \
		-v "$OUT":/out \
		"$IMAGE" sh /src/build-linux.sh --inside
	echo "==> $OUT/usr/local/bin/alephone"
fi

[ -n "$PACKAGE" ] || exit 0

# --- Tarball -----------------------------------------------------------------
. "$ROOT/tools/dist-common.sh"
# Name the archive after the binary's architecture (the Docker build may differ from the host).
case "$(file -b "$OUT/usr/local/bin/alephone")" in
	*x86-64*) ARCH=x86_64 ;;
	*aarch64*) ARCH=aarch64 ;;
	*80386*) ARCH=i386 ;;
	*) ARCH=$(uname -m) ;;
esac
TARBALL="$ROOT/dist/AlephOneJP-$(jp_version)-Linux-$ARCH.tar.gz"
echo "==> Packaging $TARBALL"
rm -rf "$OUT/usr/local/share/doc/AlephOneJP"
stage_docs "$OUT/usr/local/share/doc/AlephOneJP"
COPYFILE_DISABLE=1 tar czf "$TARBALL" -C "$OUT" usr
echo "==> $TARBALL"
