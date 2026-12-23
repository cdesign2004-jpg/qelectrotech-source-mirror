#!/usr/bin/env bash
# Make a portable QElectroTech folder and zip from a Release build
# (MSYS2 UCRT64 shell).
#   windows-dist.sh BUILD_DIR KF5_PREFIX OUTPUT_DIR
# Copies qelectrotech.exe, the Qt/MSYS2/KF5 DLLs, the Qt plugins, the
# elements, title blocks and translations to OUTPUT_DIR/<name>, zips it as
# OUTPUT_DIR/<name>.zip and, on GitHub Actions, writes name=<name> to
# GITHUB_OUTPUT.
set -euo pipefail

BUILD="$(cd "$1" && pwd)"
KF5="$(cd "$2" && pwd)"
mkdir -p "$3"
OUT="$(cd "$3" && pwd)"
SRC="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
export PATH="/ucrt64/bin:$KF5/bin:$PATH"
QT_PLUGINS="/ucrt64/share/qt5/plugins"
QT_L10N="/ucrt64/share/qt5/translations"

log() { echo; echo "== $*"; }

SHA="$(git -C "$SRC" rev-parse --short=9 HEAD)"
BRANCH="${GITHUB_REF_NAME:-$(git -C "$SRC" rev-parse --abbrev-ref HEAD)}"
NAME="QElectroTech-0.100-dev-$(TZ=JST-9 date +%Y%m%d-%H%M)-$SHA"
DIST="$OUT/$NAME"

log "Copy to $DIST"
rm -rf "$DIST" "$DIST.zip"
mkdir -p "$DIST/l10n"
cp "$BUILD/qelectrotech.exe" "$DIST/"
cp -r "$SRC/elements" "$DIST/elements"
rm -rf "$DIST/elements/.git"
cp -r "$SRC/titleblocks" "$DIST/titleblocks"
cp "$BUILD"/lang/*.qm "$DIST/l10n/"
for qm in qt_ja.qm qtbase_ja.qm qt_fr.qm qtbase_fr.qm; do
	if [ -f "$QT_L10N/$qm" ]; then cp "$QT_L10N/$qm" "$DIST/l10n/"; fi
done
cp "$SRC/LICENSE" "$SRC/ELEMENTS.LICENSE" "$DIST/"
printf '%s\r\n' "QElectroTech 0.100 (dev) $BRANCH $SHA" \
	"https://github.com/${GITHUB_REPOSITORY:-cdesign2004-jpg/qelectrotech-source-mirror}/commit/$(git -C "$SRC" rev-parse HEAD)" \
	"built $(date '+%Y-%m-%d %H:%M %Z')" > "$DIST/VERSION.txt"

log "Qt plugins"
for dir in platforms styles imageformats iconengines printsupport; do
	if [ -d "$QT_PLUGINS/$dir" ]; then
		mkdir -p "$DIST/$dir"
		cp "$QT_PLUGINS/$dir"/*.dll "$DIST/$dir/"
	fi
done
	# Only SQLite is used (project database), the other drivers need
	# client libraries of their servers
mkdir -p "$DIST/sqldrivers"
cp "$QT_PLUGINS/sqldrivers/qsqlite.dll" "$DIST/sqldrivers/"

log "DLLs (MSYS2 UCRT64 and KF5)"
# Copy every DLL the exe and the plugins need, until nothing is missing
for pass in 1 2 3 4 5 6; do
	added=0
	while IFS= read -r dll; do
		base="$(basename "$dll")"
		if [ ! -f "$DIST/$base" ]; then
			cp "$dll" "$DIST/"
			added=$((added + 1))
		fi
	done < <(find "$DIST" -maxdepth 2 \( -name '*.exe' -o -name '*.dll' \) -print0 \
		| xargs -0 ldd 2>/dev/null \
		| awk '$3 ~ /^\// {print $3}' \
		| grep -viE '^/c/windows/' \
		| grep -vF "$DIST/" | sort -u || true)
	echo "pass $pass: $added DLLs added"
	[ "$added" -eq 0 ] && break
done

missing="$(find "$DIST" -maxdepth 2 \( -name '*.exe' -o -name '*.dll' \) -print0 \
	| xargs -0 ldd 2>/dev/null | grep -i 'not found' | sort -u || true)"
if [ -n "$missing" ]; then
	echo "!! Missing DLLs (check that qelectrotech.exe starts):"
	echo "$missing"
fi

log "Zip"
(cd "$OUT" && zip -qr9 "$NAME.zip" "$NAME")
ls -la "$OUT"

if [ -n "${GITHUB_OUTPUT:-}" ]; then
	echo "name=$NAME" >> "$GITHUB_OUTPUT"
fi
