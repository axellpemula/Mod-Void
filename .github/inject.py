#!/usr/bin/env python3
"""Suntik mod Void Mod ke APK hasil decode apktool — sekaligus HAPUS mod lama.

Dipanggil build.yml:
  python3 .github/inject.py --game <dir hasil apktool d APK game> \
      --so <libnative_imgui.so>

Tahapan:
 1. Cek game harus arm64 (lib/arm64-v8a/libil2cpp.so ada).
 2. Hapus file lib yang mencurigakan (imgui/hack/cheat/... di semua ABI).
 3. Buang pemanggilan System.loadLibrary/load untuk lib yang dihapus.
 4. Buang instruksi yang mereferensikan Lcom/aide/imgui/ dari smali game
    (injected invoke-static Start lama) — invoke-*/check-cast aman dibuang;
    referensi lain (new-instance dll) dianggap butuh pembedahan → error.
 5. Hapus folder smali*/com/aide/imgui (kelas overlay mod lama).
 6. Bersihkan manifest: activity/alias/application-name com.aide.imgui.
 7. Cari activity LAUNCHER (setelah pembersihan) → sisip invoke-static
    MainActivity.Start ke onCreate (sama dengan MainActivity.INVOKE_SNIPPET).
 8. Salin .so mod ke lib/arm64-v8a/.

Class overlay BARU tidak lewat smali: dex-nya ditambahkan sebagai classesN.dex
setelah `apktool b` (lihat build.yml).
"""
import argparse
import glob
import os
import re
import shutil
import sys
import xml.etree.ElementTree as ET
import zipfile

ANDROID_NS = "{http://schemas.android.com/apk/res/android}"
ANDROID_URI = "http://schemas.android.com/apk/res/android"
TOOLS_URI = "http://schemas.android.com/tools"
SNIPPET = ("    invoke-static {p0}, "
           "Lcom/aide/imgui/MainActivity;->Start(Landroid/content/Context;)V\n")

# Nama lib yang dianggap milik mod (bukan milik game Unity/il2cpp).
MOD_LIB_RE = re.compile(r"(?i)(imgui|hack|cheat|modmenu|mod_menu|native_mod|voidmod)")


def die(msg: str) -> None:
    print(f"::error::{msg}")
    sys.exit(1)


def log(msg: str) -> None:
    print(f"::notice::{msg}")


def smali_roots(game: str):
    return sorted(glob.glob(os.path.join(game, "smali*")))


def delete_mod_libs(game: str) -> set:
    deleted = set()
    for so in glob.glob(os.path.join(game, "lib", "*", "*.so")):
        base = os.path.basename(so)
        if MOD_LIB_RE.search(base):
            os.remove(so)
            deleted.add(base)
            log(f"hapus lib: {so}")
    return deleted


def strip_load_calls(game: str, deleted: set) -> None:
    """Buang invoke System.loadLibrary/load yang menunjuk lib mod yang dihapus."""
    pat_cs = re.compile(r'const-string(?:/jumbo)?\s+([vp]\d+),\s*"([^"]+)"')
    pat_load = re.compile(
        r"invoke-static\s+\{([^}]*)\},\s*Ljava/lang/System;->load(?:Library)?"
        r"\(Ljava/lang/String;\)V")
    removed = 0
    warned = set()
    for root in smali_roots(game):
        for dirpath, _dirs, files in os.walk(root):
            for fn in files:
                if not fn.endswith(".smali"):
                    continue
                path = os.path.join(dirpath, fn)
                with open(path, encoding="utf-8", errors="replace") as f:
                    lines = f.readlines()
                regs = {}
                out = []
                changed = False
                for ln in lines:
                    m = pat_cs.match(ln.strip())
                    if m:
                        regs[m.group(1)] = m.group(2)
                    m2 = pat_load.search(ln)
                    if m2:
                        args = [x.strip() for x in m2.group(1).split(",")]
                        lib = regs.get(args[0], "") if args else ""
                        base = lib if lib.endswith(".so") else (
                            f"lib{lib}.so" if lib else "")
                        if base in deleted or (lib and MOD_LIB_RE.search(lib)):
                            removed += 1
                            changed = True
                            continue  # const-string dibiarkan (dead code, aman)
                        if lib:
                            warned.add((os.path.relpath(path, game), lib))
                    out.append(ln)
                if changed:
                    with open(path, "w", encoding="utf-8") as f:
                        f.writelines(out)
    log(f"loadLibrary/load mod dibuang: {removed}")
    if warned:
        head = sorted(warned)[:6]
        log("loadLibrary lain TIDAK disentuh: "
            + "; ".join(f"{p}->{l}" for p, l in head)
            + (f" (+{len(warned)-6} lagi)" if len(warned) > 6 else ""))


def strip_mod_references(game: str) -> None:
    """Buang invoke-*/check-cast ke Lcom/aide/imgui/ dari smali luar mod."""
    dropped = 0
    unknown = []
    for root in smali_roots(game):
        for dirpath, _dirs, files in os.walk(root):
            if os.path.join("com", "aide", "imgui") in dirpath.split(os.sep):
                continue
            for fn in files:
                if not fn.endswith(".smali"):
                    continue
                path = os.path.join(dirpath, fn)
                with open(path, encoding="utf-8", errors="replace") as f:
                    lines = f.readlines()
                changed = False
                out = []
                for ln in lines:
                    if "Lcom/aide/imgui/" in ln:
                        s = ln.strip()
                        if s.startswith("invoke-") or s.startswith("check-cast"):
                            dropped += 1
                            changed = True
                            continue
                        unknown.append((os.path.relpath(path, game), s))
                    out.append(ln)
                if changed:
                    with open(path, "w", encoding="utf-8") as f:
                        f.writelines(out)
    if unknown:
        for p, s in unknown[:20]:
            print(f"  {p}: {s}")
        die(f"referensi non-invoke ke com.aide.imgui di {len(unknown)} tempat "
            "(perlu pembedahan manual)")
    log(f"invoke/check-cast ke com.aide.imgui dibuang: {dropped}")


def remove_old_overlay_dirs(game: str) -> None:
    for d in smali_roots(game):
        p = os.path.join(d, "com", "aide", "imgui")
        if os.path.isdir(p):
            shutil.rmtree(p)
            log(f"hapus folder overlay lama: {p}")


def strip_manifest(game: str):
    mpath = os.path.join(game, "AndroidManifest.xml")
    ET.register_namespace("android", ANDROID_URI)
    ET.register_namespace("tools", TOOLS_URI)
    tree = ET.parse(mpath)
    root = tree.getroot()
    pkg = root.get("package")

    to_remove = []
    for parent in root.iter():
        for child in list(parent):
            name = child.get(f"{ANDROID_NS}name") or child.get(
                f"{ANDROID_NS}targetActivity") or ""
            if name.startswith("com.aide.imgui"):
                to_remove.append((parent, child))
    for parent, child in to_remove:
        parent.remove(child)
        log(f"hapus dari manifest: {child.tag} {child.get(f'{ANDROID_NS}name') or child.get(f'{ANDROID_NS}targetActivity')}")

    app = root.find("application")
    if app is not None:
        app_name = app.get(f"{ANDROID_NS}name")
        if app_name and app_name.startswith("com.aide.imgui"):
            del app.attrib[f"{ANDROID_NS}name"]
            log(f"hapus application android:name: {app_name}")

    tree.write(mpath, xml_declaration=True, encoding="utf-8")
    return root, pkg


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


def strip_undecoded_mod_dex(game: str, apk_path: str) -> None:
    """Hapus dex mod yang TIDAK didecode apktool (tidak punya folder smali*).

    Dex non-standar (mis. classes13.dex buatan AIDE) tidak menjadi smali dan
    apktool membawanya lagi saat rebuild — kalau berisi kelas mod, buang
    salinannya dari hasil decode agar tidak ikut terpasang.
    """
    with zipfile.ZipFile(apk_path) as z:
        dex_names = [n for n in z.namelist() if n.endswith(".dex")]
        for dn in dex_names:
            base = os.path.basename(dn)
            m = re.fullmatch(r"classes(\d+)\.dex", base)
            if base == "classes.dex":
                smali_dir = os.path.join(game, "smali")
            elif m and int(m.group(1)) >= 2:
                smali_dir = os.path.join(game, f"smali_classes{m.group(1)}")
            else:
                smali_dir = None
            if smali_dir is not None and os.path.isdir(smali_dir):
                continue  # didecode → folder smali sudah dibersihkan di atas
            data = z.read(dn)
            if b"Lcom/aide/imgui/" not in data:
                log(f"dex tak-didecode tanpa kelas mod: {dn}")
                continue
            copies = [p for p in glob.glob(os.path.join(game, "**", base),
                                           recursive=True)
                      if os.path.isfile(p)]
            for p in copies:
                os.remove(p)
                log(f"dex mod tak-didecode dibuang: {p} (dari {dn}, "
                    f"{len(data)} byte)")
            if not copies:
                log(f"CATATAN: {dn} berisi kelas mod tapi tidak ada salinan "
                    "di hasil decode (kemungkinan apktool tidak membawanya "
                    "saat rebuild — cek langkah verifikasi)")


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--game", required=True)
    ap.add_argument("--apk", required=True, help="APK asli sebelum decode")
    ap.add_argument("--so", required=True)
    a = ap.parse_args()

    # 1. Syarat keras: game harus punya il2cpp arm64 (dump + .so kita arm64-v8a).
    il2cpp = os.path.join(a.game, "lib", "arm64-v8a", "libil2cpp.so")
    if not os.path.isfile(il2cpp):
        libs = sorted(glob.glob(os.path.join(a.game, "lib", "*")))
        die("APK tidak punya lib/arm64-v8a/libil2cpp.so (ada: "
            + ", ".join(libs) + ") — pakai APK arm64")

    # 2-6. Pembersihan mod lama.
    deleted = delete_mod_libs(a.game)
    strip_load_calls(a.game, deleted)
    strip_mod_references(a.game)
    remove_old_overlay_dirs(a.game)
    strip_undecoded_mod_dex(a.game, a.apk)
    root, pkg = strip_manifest(a.game)

    # 7. Activity LAUNCHER (setelah manifest dibersihkan).
    target = find_launcher(root)
    if target is None:
        acts = [e.get(f"{ANDROID_NS}name") for e in root.iter("activity")]
        die("activity LAUNCHER tidak ditemukan setelah pembersihan; "
            f"activity di manifest: {acts}")
    if target.startswith("."):
        target = pkg + target
    elif "." not in target:
        target = pkg + "." + target

    # 8. File smali activity tsb → sisip snippet.
    rel = target.replace(".", "/") + ".smali"
    smali_file = None
    for d in smali_roots(a.game):
        p = os.path.join(d, rel)
        if os.path.isfile(p):
            smali_file = p
            break
    if smali_file is None:
        die(f"file smali untuk {target} tidak ditemukan")

    with open(smali_file, encoding="utf-8") as f:
        lines = f.readlines()
    if any("Lcom/aide/imgui/MainActivity;->Start" in l for l in lines):
        log(f"sudah tersuntik: {target} @ {smali_file}")
    else:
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
        if insert_at is None:
            for j in range(method_idx + 1, len(lines)):
                if lines[j].startswith((".locals", ".registers")):
                    insert_at = j + 1
                    break
        if insert_at is None:
            die(f"gagal menentukan titik sisip di {smali_file}")
        lines.insert(insert_at, SNIPPET)
        with open(smali_file, "w", encoding="utf-8") as f:
            f.writelines(lines)
        log(f"tersuntik: package={pkg}, launcher={target}, smali={smali_file}, "
            f"setelah baris {insert_at}")

    # 9. Salin .so mod.
    dst_lib = os.path.join(a.game, "lib", "arm64-v8a")
    os.makedirs(dst_lib, exist_ok=True)
    shutil.copy2(a.so, os.path.join(dst_lib, "libnative_imgui.so"))
    log(f".so disalin: {a.so} -> {dst_lib}")


if __name__ == "__main__":
    main()
