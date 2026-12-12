#!/bin/sh
#
# Shared packaging helpers for build-macos.sh and build-linux.sh.
# Source this file after setting ROOT to the repository root.
# VisualStudio/dist-windows.ps1 ships the same set of files on Windows.

# JP edition date as YYYYMMDD, from Source_Files/Misc/alephversion_jp.h.
jp_version() {
	sed -n 's/^#define A1JP_DISPLAY_DATE_VERSION "\(.*\)"/\1/p' \
		"$ROOT/Source_Files/Misc/alephversion_jp.h" | tr -d -
}

# stage_docs DEST: copy the readme, licenses, documentation and extras into DEST.
#   DEST/README.txt, COPYING.txt, THANKS.txt
#   DEST/docs/{Lua,Lua_HUD,MML}.html
#   DEST/docs/Library Licenses/
#   DEST/docs/Japanese Fonts/   (licenses of the fonts compiled into the binary)
#   DEST/Extras/                (optional MML and Lua)
stage_docs() {
	dest=$1
	mkdir -p "$dest/docs/Library Licenses" "$dest/docs/Japanese Fonts" "$dest/Extras"

	cp "$ROOT/docs/README.txt" "$dest/README.txt"
	cp "$ROOT/COPYING" "$dest/COPYING.txt"
	cp "$ROOT/THANKS" "$dest/THANKS.txt"

	cp "$ROOT/docs/Lua.html" "$ROOT/docs/Lua_HUD.html" "$ROOT/docs/MML.html" "$dest/docs/"
	cp "$ROOT/Resources/Library Licenses/"* "$dest/docs/Library Licenses/"

	fonts="$ROOT/data/Japanese_Font"
	cp "$fonts/Readme.md" \
		"$fonts/AlephJPSansMonoLicense.txt" \
		"$fonts/SourceHanMono-License.md" \
		"$fonts/SourceHanMono-Lisence.txt" \
		"$fonts/DotGothic16-Readme.md" \
		"$fonts/mplus-license.txt" \
		"$dest/docs/Japanese Fonts/"

	cp "$ROOT/data/Transparent_Liquids.mml" \
		"$ROOT/data/Transparent_Sprites.mml" \
		"$ROOT/data/Software_Transparent_Liquids.mml" \
		"$ROOT/data/Carnage_Messages.mml" \
		"$ROOT/examples/lua/Cheats.lua" \
		"$dest/Extras/"
}
