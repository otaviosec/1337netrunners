#!/usr/bin/env python3
"""
Pack PNG assets from assets/art/ into C byte arrays (include/assets_data.h and src/assets_data.c).
Keeps Desktop, WebAssembly, and Cloud Run builds completely self-contained.
"""

from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ART_DIR = ROOT / "assets" / "art"
OUT_H = ROOT / "include" / "assets_data.h"
OUT_C = ROOT / "src" / "assets_data.c"

ASSET_SPECS = [
    ("ASSET_BG_TITLE", "bg_title.png"),
    ("ASSET_BG_DESKTOP", "bg_desktop.png"),
    ("ASSET_BG_CITYMAP", "bg_citymap.png"),
    ("ASSET_CAM_ALLEY", "cam_alley.png"),
    ("ASSET_CAM_PLAZA", "cam_plaza.png"),
    ("ASSET_CAM_DOCKS", "cam_docks.png"),
    ("ASSET_CAM_PRECINCT", "cam_precinct.png"),
    ("ASSET_PORTRAIT_CORP", "portrait_corp.png"),
    ("ASSET_PORTRAIT_ACADEMIC", "portrait_academic.png"),
    ("ASSET_PORTRAIT_CRIMINAL", "portrait_criminal.png"),
    ("ASSET_PORTRAIT_POLICE", "portrait_police.png"),
    ("ASSET_GUARD_MANTIS", "guard_mantis.png"),
    ("ASSET_GUARD_OPTICS", "guard_optics.png"),
    ("ASSET_GUARD_HEAVY", "guard_heavy.png"),
    ("ASSET_GUARD_EMP", "guard_emp.png"),
]


def main() -> None:
    entries = []
    total_bytes = 0
    for enum_name, filename in ASSET_SPECS:
        path = ART_DIR / filename
        if not path.exists():
            raise FileNotFoundError(f"Missing art asset: {path}")
        raw = path.read_bytes()
        total_bytes += len(raw)
        sym = enum_name.lower()
        entries.append((enum_name, sym, filename, raw))

    h_lines = [
        "#ifndef ASSETS_DATA_H",
        "#define ASSETS_DATA_H",
        "",
        "#include <stddef.h>",
        "",
        "typedef enum {",
    ]
    for enum_name, _, _, _ in entries:
        h_lines.append(f"    {enum_name},")
    h_lines.extend([
        "    ASSET_COUNT",
        "} AssetId;",
        "",
        "typedef struct {",
        "    const unsigned char *data;",
        "    size_t size;",
        "    const char *name;",
        "} EmbeddedAsset;",
        "",
        "const EmbeddedAsset *AssetDataGet(AssetId id);",
        "",
        "#endif /* ASSETS_DATA_H */",
        "",
    ])
    OUT_H.write_text("\n".join(h_lines), encoding="utf-8")

    c_lines = [
        '#include "assets_data.h"',
        "",
    ]
    for _, sym, filename, raw in entries:
        c_lines.append(f"/* {filename} ({len(raw)} bytes) */")
        c_lines.append(f"static const unsigned char {sym}_png[] = {{")
        for i in range(0, len(raw), 16):
            chunk = raw[i : i + 16]
            hex_vals = ",".join(f"0x{b:02x}" for b in chunk)
            c_lines.append(f"    {hex_vals},")
        c_lines.append("};")
        c_lines.append("")

    c_lines.append("static const EmbeddedAsset kAssets[ASSET_COUNT] = {")
    for enum_name, sym, filename, raw in entries:
        c_lines.append(
            f'    [{enum_name}] = {{ {sym}_png, sizeof({sym}_png), "{filename}" }},'
        )
    c_lines.extend([
        "};",
        "",
        "const EmbeddedAsset *AssetDataGet(AssetId id) {",
        "    if (id < 0 || id >= ASSET_COUNT) return NULL;",
        "    return &kAssets[id];",
        "}",
        "",
    ])
    OUT_C.write_text("\n".join(c_lines), encoding="utf-8")
    print(f"Packed {len(entries)} assets ({total_bytes / 1024.0:.1f} KiB total) -> {OUT_H.name}, {OUT_C.name}")


if __name__ == "__main__":
    main()
