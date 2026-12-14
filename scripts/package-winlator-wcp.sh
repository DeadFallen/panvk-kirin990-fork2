#!/bin/sh
# package-winlator-wcp.sh <adrenotools.zip> <version> [outdir]
# Wrap a validated AdrenoTools ZIP in the Winlator Content Manager WCP format.
set -eu
ZIP="$1"
VER="$2"
OUT="${3:-$(dirname "$ZIP")}"
TARGET="${PANVK_TARGET_NAME:-PanVK-G52-MT6769-Redmi14C}"
CODE="${PANVK_WCP_VERSION_CODE:-1}"

case "$VER" in
  ""|*[!A-Za-z0-9._-]*) echo "Invalid version string: $VER" >&2; exit 2 ;;
esac
case "$CODE" in
  ""|0|0*|*[!0-9]*) echo "PANVK_WCP_VERSION_CODE must be a canonical positive integer" >&2; exit 2 ;;
esac
[ "$CODE" -gt 0 ] || { echo "PANVK_WCP_VERSION_CODE must be positive" >&2; exit 2; }
case "$TARGET" in
  ""|*[!A-Za-z0-9._-]*) echo "Invalid target identifier: $TARGET" >&2; exit 2 ;;
esac
[ -f "$ZIP" ] || { echo "AdrenoTools ZIP not found: $ZIP" >&2; exit 1; }
command -v tar >/dev/null 2>&1 || { echo "tar is required" >&2; exit 1; }
command -v xz >/dev/null 2>&1 || { echo "xz is required for WCP compression" >&2; exit 1; }
command -v python3 >/dev/null 2>&1 || { echo "python3 is required to validate the AdrenoTools ZIP" >&2; exit 1; }

DRIVER_ID="$TARGET-$VER"
ZIP_NAME="$(basename "$ZIP")"
case "$ZIP_NAME" in
  ""|*[!A-Za-z0-9._-]*) echo "Invalid ZIP filename: $ZIP_NAME" >&2; exit 2 ;;
esac
python3 - "$ZIP" "$DRIVER_ID" <<'PY'
import json
import sys
import zipfile

archive, expected_id = sys.argv[1:3]
with zipfile.ZipFile(archive) as zf:
    names = set(zf.namelist())
    candidates = [name for name in names if name == "meta.json" or name.endswith("/meta.json")]
    if "meta.json" in candidates:
        meta_path = "meta.json"
    elif len(candidates) == 1:
        meta_path = candidates[0]
    else:
        raise SystemExit("AdrenoTools ZIP must contain one root or single-folder meta.json")
    prefix = meta_path[:-len("meta.json")]
    meta = json.loads(zf.read(meta_path).decode("utf-8"))
    if meta.get("name") != expected_id:
        raise SystemExit("AdrenoTools meta.json name does not match the WCP driverId")
    library = meta.get("libraryName", "")
    if not library or library.startswith("/") or "\\" in library:
        raise SystemExit("Invalid AdrenoTools libraryName")
    parts = library.split("/")
    if any(part in ("", ".", "..") for part in parts):
        raise SystemExit("Unsafe AdrenoTools libraryName")
    library_path = prefix + library
    if library_path not in names:
        raise SystemExit("AdrenoTools library declared in meta.json is missing")
    # Reject placeholder files, host binaries, 32-bit builds and non-shared objects.
    # Winlator on Redmi 14C needs an Android AArch64 Vulkan ICD.
    import struct
    elf = zf.read(library_path)
    if len(elf) < 64 or elf[:4] != b"\\x7fELF":
        raise SystemExit("AdrenoTools library is not a valid ELF object")
    if elf[4] != 2 or elf[5] != 1:
        raise SystemExit("PanVK library must be 64-bit little-endian ELF")
    e_type, e_machine = struct.unpack_from("<HH", elf, 16)
    if e_type != 3 or e_machine != 183:
        raise SystemExit("PanVK library must be an AArch64 shared object (ET_DYN)")
PY
STAGE="$(mktemp -d)"
trap 'rm -rf "$STAGE"' EXIT HUP INT TERM
mkdir -p "$STAGE/driver"
cp "$ZIP" "$STAGE/driver/$ZIP_NAME"
cat > "$STAGE/profile.json" <<JSON
{
  "type": "PanVK",
  "versionName": "$VER",
  "versionCode": $CODE,
  "description": "PanVK for Redmi 14C Mali-G52 MC2 (MediaTek MT6769). Experimental user-space Vulkan driver.",
  "driverId": "$DRIVER_ID",
  "driverArchive": "driver/$ZIP_NAME",
  "files": []
}
JSON
mkdir -p "$OUT"
WCP="$OUT/$TARGET-$VER.wcp"
rm -f "$WCP"
tar -cJf "$WCP" -C "$STAGE" profile.json driver
echo "Created Winlator WCP: $WCP"
sha256sum "$WCP"
