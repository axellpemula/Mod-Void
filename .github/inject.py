#!/usr/bin/env python3
"""Suntik mod Void Mod ke APK hasil decode apktool (hanya sisi SMALI + .so).

Dipanggil build.yml:
  python3 .github/inject.py --game <dir hasil apktool d APK game> \
      --so <libnative_imgui.so>

- Cek game harus arm64 (lib/arm64-v8a/libil2cpp.so ada).
- Salin .so mod ke lib/arm64-v8a/.
- Suntik invoke-static MainActivity.Start ke onCreate activity LAUNCHER
  (snippet sama persis dengan MainActivity.INVOKE_SNIPPET di source template).

Class overlay TIDAK lewat smali: dex-nya ditambahkan sebagai classesN.dex
setelah `apktool b` (lihat build.yml) — ART membaca semua classes*.dex.
"""
import argparse
import glob
import os
import re
import shutil
import sys
import xml.etree.ElementTree as ET

ANDROID_NS = "{http://schemas.android.com/apk/res/android}"
SNIPPET = ("    invoke-static {p0}, "
           "Lcom/aide/imgui/MainActivity;->Start(Landroid/content/Context;)V\n")


def die(msg: str) -> None:
    print(f"::error::{msg}")
    sys.exit(1)


def find_launcher(root) -> str | None:
    for tag in ("activity", "activity-alias"):
        for act in root.iter(tag):
            name = act.get(f"{ANDROID_NS}name")
            if tag == "activity-alias":
                name = act.get(f"{ANDROID_NS}targetActivity")
            if not name:
                continue
            for inf in act.findall("intent-filter"):
                actions = [x.get(f"{ANDROID_NS}name") for x in inf.findall("action")]
                cats = [x.get(f"{ANDROID_NS}name") for x in inf.findall("category")]
                if "android.intent.action.MAIN" in actions and any(
                    c in ("android.intent.category.LAUNCHER",
                          "android.intent.category.LEANBACK_LAUNCHER")
                    for c in cats
                ):
                    return name
    return None


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--game", required=True)
    ap.add_argument("--so", required=True)
    a = ap.parse_args()

    # 1. Syarat keras: game harus punya il2cpp arm64 (dump + .so kita arm64-v8a).
    il2cpp = os.path.join(a.game, "lib", "arm64-v8a", "libil2cpp.so")
    if not os.path.isfile(il2cpp):
        libs = sorted(glob.glob(os.path.join(a.game, "lib", "*")))
        die("APK tidak punya lib/arm64-v8a/libil2cpp.so (ada: "
            + ", ".join(libs) + ") — pakai APK arm64")

    # 2. Salin .so mod.
    dst_lib = os.path.join(a.game, "lib", "arm64-v8a")
    os.makedirs(dst_lib, exist_ok=True)
    shutil.copy2(a.so, os.path.join(dst_lib, "libnative_imgui.so"))

    # 3. Activity LAUNCHER dari manifest hasil decode.
    root = ET.parse(os.path.join(a.game, "AndroidManifest.xml")).getroot()
    pkg = root.get("package")
    target = find_launcher(root)
    if target is None:
        die("activity LAUNCHER tidak ditemukan di AndroidManifest.xml")
    if target.startswith("."):
        target = pkg + target
    elif "." not in target:
        target = pkg + "." + target

    # 4. File smali activity tsb (cari di semua folder smali*).
    rel = target.replace(".", "/") + ".smali"
    smali_file = None
    for d in sorted(glob.glob(os.path.join(a.game, "smali*"))):
        p = os.path.join(d, rel)
        if os.path.isfile(p):
            smali_file = p
            break
    if smali_file is None:
        found = sorted(glob.glob(os.path.join(a.game, "smali*")))
        die(f"file smali untuk {target} tidak ditemukan (folder: {found})")

    # 5. Sisipkan invoke-static setelah invoke-super onCreate(Bundle).
    with open(smali_file, encoding="utf-8") as f:
        lines = f.readlines()
    if any("Lcom/aide/imgui/MainActivity;->Start" in l for l in lines):
        print(f"OK (sudah tersuntik): {target} @ {smali_file}")
        return

    method_idx = None
    for i, line in enumerate(lines):
        if re.match(r"\.method\b.*\bonCreate\(Landroid/os/Bundle;\)V\b", line):
            method_idx = i
            break
    if method_idx is None:
        die(f"onCreate(Landroid/os/Bundle;)V tidak ada di {smali_file}")

    insert_at = None
    for j in range(method_idx + 1, len(lines)):
        if lines[j].startswith(".method"):
            break
        if "invoke-super" in lines[j] and "->onCreate(Landroid/os/Bundle;)V" in lines[j]:
            insert_at = j + 1
            break
    if insert_at is None:  # fallback: setelah prolog .locals/.registers
        for j in range(method_idx + 1, len(lines)):
            if lines[j].startswith((".locals", ".registers")):
                insert_at = j + 1
                break
    if insert_at is None:
        die(f"gagal menentukan titik sisip di {smali_file}")

    lines.insert(insert_at, SNIPPET)
    with open(smali_file, "w", encoding="utf-8") as f:
        f.writelines(lines)
    print(f"OK: package={pkg}, launcher={target}, smali={smali_file}, "
          f"sisip setelah baris {insert_at}")


if __name__ == "__main__":
    main()
