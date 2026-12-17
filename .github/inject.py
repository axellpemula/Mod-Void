#!/usr/bin/env python3
"""Suntik mod Void Mod ke APK hasil decode apktool.

Dipanggil build.yml dengan:
  python3 .github/inject.py --game <dir hasil apktool d APK game> \
      --overlay <dir hasil apktool d app/build/bin/app.apk> \
      --so <libnative_imgui.so>

Langkah: cek arm64 -> salin .so -> salin smali com.aide.imgui ->
patch onCreate activity LAUNCHER dengan MainActivity.Start (INVOKE_SNIPPET
sama persis dengan MainActivity.INVOKE_SNIPPET di source template).
"""
import argparse
import glob
import os
import re
import shutil
import sys
import xml.etree.ElementTree as ET

ANDROID_NS = "{http://schemas.android.com/apk/res/android}"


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
    ap.add_argument("--overlay", required=True)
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

    # 3. Salin smali overlay (com.aide.imgui.*) ke smali base game.
    src_imgui = None
    for d in sorted(glob.glob(os.path.join(a.overlay, "smali*"))):
        p = os.path.join(d, "com", "aide", "imgui")
        if os.path.isdir(p):
            src_imgui = p
            break
    if src_imgui is None:
        die("class com.aide.imgui tidak ditemukan di app/build/bin/app.apk")
    base_smali = os.path.join(a.game, "smali")
    shutil.copytree(src_imgui, os.path.join(base_smali, "com", "aide", "imgui"),
                    dirs_exist_ok=True)

    # 4. Activity LAUNCHER dari manifest hasil decode.
    root = ET.parse(os.path.join(a.game, "AndroidManifest.xml")).getroot()
    pkg = root.get("package")
    target = find_launcher(root)
    if target is None:
        die("activity LAUNCHER tidak ditemukan di AndroidManifest.xml")
    if target.startswith("."):
        target = pkg + target
    elif "." not in target:
        target = pkg + "." + target

    # 5. File smali activity tsb (cari di semua folder smali*).
    rel = target.replace(".", "/") + ".smali"
    smali_file = None
    for d in sorted(glob.glob(os.path.join(a.game, "smali*"))):
        p = os.path.join(d, rel)
        if os.path.isfile(p):
            smali_file = p
            break
    if smali_file is None:
        die(f"file smali untuk {target} tidak ditemukan")

    # 6. Sisipkan invoke-static setelah invoke-super onCreate(Bundle).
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

    snippet = ("    invoke-static {p0}, "
               "Lcom/aide/imgui/MainActivity;->Start(Landroid/content/Context;)V\n")
    lines.insert(insert_at, snippet)
    with open(smali_file, "w", encoding="utf-8") as f:
        f.writelines(lines)
    print(f"OK: package={pkg}, launcher={target}, smali={smali_file}, "
          f"sisip setelah baris {insert_at}")


if __name__ == "__main__":
    main()
