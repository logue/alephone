#!/bin/sh
#
# Build Aleph One JP for macOS (Xcode + vcpkg).
#
#   ./build-macos.sh [arm64|x86_64]       (default: this Mac's architecture)
#
# Requirements: Xcode, vcpkg (https://github.com/microsoft/vcpkg), and
#   brew install pkg-config nasm
#
# The app is written to dist/macos/<arch>/Aleph One.app (ad-hoc signed).
#
# Environment overrides:
#   VCPKG_ROOT                  vcpkg checkout (otherwise ~/.vcpkg/vcpkg.path.txt or ~/vcpkg)
#   CONFIGURATION               Xcode configuration (default: Release)
#   MACOSX_DEPLOYMENT_TARGET    default 12.0 (the oldest Xcode 26+ accepts)
#   CODE_SIGN_IDENTITY          default "-" (ad-hoc)
#   DEVELOPMENT_TEAM            default empty

set -eu

ROOT=$(cd "$(dirname "$0")" && pwd)
ARCH=${1:-$(uname -m)}
CONFIGURATION=${CONFIGURATION:-Release}
MACOSX_DEPLOYMENT_TARGET=${MACOSX_DEPLOYMENT_TARGET:-12.0}
CODE_SIGN_IDENTITY=${CODE_SIGN_IDENTITY:--}
DEVELOPMENT_TEAM=${DEVELOPMENT_TEAM:-}

case "$ARCH" in
	arm64)  TRIPLET=arm64-osx; INSTALL_ROOT=installed-arm64-osx ;;
	x86_64) TRIPLET=x64-osx;   INSTALL_ROOT=installed-x64-osx ;;
	*) echo "usage: $0 [arm64|x86_64]" >&2; exit 1 ;;
esac

# --- vcpkg -------------------------------------------------------------------
if [ -n "${VCPKG_ROOT:-}" ] && [ -x "$VCPKG_ROOT/vcpkg" ]; then
	VCPKG="$VCPKG_ROOT/vcpkg"
elif [ -f "$HOME/.vcpkg/vcpkg.path.txt" ]; then
	VCPKG_ROOT=$(cat "$HOME/.vcpkg/vcpkg.path.txt")
	VCPKG="$VCPKG_ROOT/vcpkg"
elif [ -x "$HOME/vcpkg/vcpkg" ]; then
	VCPKG_ROOT="$HOME/vcpkg"
	VCPKG="$VCPKG_ROOT/vcpkg"
else
	echo "vcpkg not found. Clone https://github.com/microsoft/vcpkg, run its" >&2
	echo "bootstrap-vcpkg.sh, and set VCPKG_ROOT to that directory." >&2
	exit 1
fi

echo "==> Installing dependencies for $TRIPLET"
# Use vcpkg's pinned CMake: newer Homebrew CMake fails to configure some ports (boost-locale).
(cd "$ROOT/vcpkg" && VCPKG_FORCE_DOWNLOADED_BINARIES=1 "$VCPKG" --vcpkg-root="$VCPKG_ROOT" \
	--overlay-triplets=custom-triplets --triplet="$TRIPLET" \
	--x-install-root="$INSTALL_ROOT" --feature-flags=versions install)

# --- Xcode -------------------------------------------------------------------
# xcodebuild needs the full Xcode, not just the Command Line Tools.
if ! xcodebuild -version >/dev/null 2>&1; then
	if [ -d /Applications/Xcode.app ]; then
		export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
	else
		echo "Xcode is required (xcode-select points to the Command Line Tools)." >&2
		exit 1
	fi
fi

echo "==> Building Aleph One JP ($ARCH, $CONFIGURATION)"
xcodebuild \
	-project "$ROOT/Xcode/AlephOneJP.xcodeproj" \
	-scheme "Aleph One JP" \
	-configuration "$CONFIGURATION" \
	-destination "platform=macOS,arch=$ARCH" \
	-derivedDataPath "$ROOT/build/macos" \
	ARCHS="$ARCH" ONLY_ACTIVE_ARCH=YES \
	MACOSX_DEPLOYMENT_TARGET="$MACOSX_DEPLOYMENT_TARGET" \
	CODE_SIGN_IDENTITY="$CODE_SIGN_IDENTITY" \
	DEVELOPMENT_TEAM="$DEVELOPMENT_TEAM" \
	CODE_SIGN_STYLE=Automatic \
	build

OUT="$ROOT/dist/macos/$ARCH"
rm -rf "$OUT"
mkdir -p "$OUT"
ditto "$ROOT/build/macos/Build/Products/$CONFIGURATION/Aleph One.app" "$OUT/Aleph One.app"
echo "==> $OUT/Aleph One.app"
