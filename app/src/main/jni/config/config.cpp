// JSON datar (satu objek, semua nilai angka) — schema tetap sehingga parser
// cukup cari `"key"` lalu baca angka setelah ':'. Tanpa dependensi eksternal.
#include "config.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>

#include "Includes/Macros.h" // obfuscate.h + Utils.h (Logger LOGE)
#include "ui/widgets.h"

namespace Config {
namespace {

double NowSec() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

// Cari "key" : <angka> di dalam teks; false bila tidak ada.
bool FindNum(const std::string &text, const char *key, double *out) {
    std::string pat = std::string("\"") + key + "\"";
    size_t p = text.find(pat);
    if (p == std::string::npos) return false;
    p = text.find(':', p + pat.size());
    if (p == std::string::npos) return false;
    const char *start = text.c_str() + p + 1;
    char *end = nullptr;
    double v = strtod(start, &end);
    if (end == start) return false;
    *out = v;
    return true;
}

void MkdirBest(const char *path) {
    // Abaikan bila sudah ada / gagal — game biasanya sudah membuat direktori.
    mkdir(path, 0777);
}

void EnsureDirs() {
    MkdirBest("/sdcard/Android");
    MkdirBest("/sdcard/Android/data");
    MkdirBest("/sdcard/Android/data/com.kiloo.subwaysurf");
    MkdirBest("/sdcard/Android/data/com.kiloo.subwaysurf/files");
}

void ApplyLoaded(Ui::UiState &ui, ModState &mod, const std::string &t) {
    double v = 0.0;
    if (FindNum(t, "accent", &v)) {
        int i = (int)v;
        if (i < 0 || i >= Ui::kAccentCount) i = 0;
        ui.theme.accentPreset = i;
        ui.theme.accent = Ui::AccentColor(i);
    }
    if (FindNum(t, "watermark", &v)) ui.watermark = (v != 0.0);
    if (FindNum(t, "menuKey", &v)) ui.keybinds["menu"] = (int)v;

    if (FindNum(t, "godmode", &v)) mod.godmode = (v != 0.0);
    if (FindNum(t, "highJump", &v)) mod.highJump = (v != 0.0);
    if (FindNum(t, "jumpLimit", &v)) mod.jumpLimit = (float)v;
    if (FindNum(t, "flyMode", &v)) mod.flyMode = (v != 0.0);
    if (FindNum(t, "walkSpeed", &v)) mod.walkSpeed = (float)v;
    if (FindNum(t, "jumpForce", &v)) mod.jumpForce = (float)v;
    if (FindNum(t, "hbLock", &v)) mod.hoverboardLock = (v != 0.0);
    if (FindNum(t, "hbSpeed", &v)) mod.hoverboardSpeed = (float)v;
    if (FindNum(t, "unlimitedCoins", &v)) mod.unlimitedCoins = (v != 0.0);
    if (FindNum(t, "unlimitedKeys", &v)) mod.unlimitedKeys = (v != 0.0);
    if (FindNum(t, "multiplier", &v)) mod.scoreMultiplier = (float)v;
    if (FindNum(t, "noObstacles", &v)) mod.noObstacles = (v != 0.0);
    if (FindNum(t, "gameSpeed", &v)) mod.gameSpeed = (float)v;
    if (FindNum(t, "hideHud", &v)) mod.hideHud = (v != 0.0);

    // Rentang aman (file bisa diedit tangan).
    if (mod.jumpLimit < 1.0f) mod.jumpLimit = 1.0f;
    if (mod.jumpLimit > 20.0f) mod.jumpLimit = 20.0f;
    if (mod.jumpForce < 0.5f) mod.jumpForce = 0.5f;
    if (mod.jumpForce > 4.0f) mod.jumpForce = 4.0f;
    if (mod.walkSpeed < 0.0f || mod.walkSpeed > 20.0f) mod.walkSpeed = 0.0f;
    if (mod.hoverboardSpeed < 0.0f || mod.hoverboardSpeed > 8.0f) mod.hoverboardSpeed = 0.0f;
    if (mod.scoreMultiplier < 1.0f) mod.scoreMultiplier = 1.0f;
    if (mod.scoreMultiplier > 100.0f) mod.scoreMultiplier = 100.0f;
    if (mod.gameSpeed < 0.1f || mod.gameSpeed > 5.0f) mod.gameSpeed = 1.0f;
}

bool Load(Ui::UiState &ui, ModState &mod) {
    FILE *f = fopen(kPath, "rb");
    if (f == nullptr) return false;
    std::string text;
    char buf[4096];
    size_t n = 0;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) text.append(buf, n);
    fclose(f);
    if (text.empty()) return false;
    ApplyLoaded(ui, mod, text);
    return true;
}

void Save(const Ui::UiState &ui, const ModState &mod) {
    EnsureDirs();
    FILE *f = fopen(kPath, "wb");
    if (f == nullptr) {
        LOGE("config save gagal buka %s", kPath);
        return;
    }
    // JSON datar: bool sebagai 0/1, angka sebagai int/float.
    fprintf(f,
            "{\n"
            "  \"accent\": %d,\n"
            "  \"watermark\": %d,\n"
            "  \"menuKey\": %d,\n"
            "  \"godmode\": %d,\n"
            "  \"highJump\": %d,\n"
            "  \"jumpLimit\": %.0f,\n"
            "  \"flyMode\": %d,\n"
            "  \"walkSpeed\": %.2f,\n"
            "  \"jumpForce\": %.2f,\n"
            "  \"hbLock\": %d,\n"
            "  \"hbSpeed\": %.2f,\n"
            "  \"unlimitedCoins\": %d,\n"
            "  \"unlimitedKeys\": %d,\n"
            "  \"multiplier\": %.0f,\n"
            "  \"noObstacles\": %d,\n"
            "  \"gameSpeed\": %.2f,\n"
            "  \"hideHud\": %d\n"
            "}\n",
            ui.theme.accentPreset, ui.watermark ? 1 : 0,
            [&ui] {
                auto it = ui.keybinds.find("menu");
                return (it != ui.keybinds.end()) ? it->second : 0;
            }(),
            mod.godmode ? 1 : 0, mod.highJump ? 1 : 0, mod.jumpLimit,
            mod.flyMode ? 1 : 0, mod.walkSpeed, mod.jumpForce,
            mod.hoverboardLock ? 1 : 0, mod.hoverboardSpeed,
            mod.unlimitedCoins ? 1 : 0, mod.unlimitedKeys ? 1 : 0,
            mod.scoreMultiplier, mod.noObstacles ? 1 : 0, mod.gameSpeed,
            mod.hideHud ? 1 : 0);
    fclose(f);
}

} // namespace

void Tick(Ui::UiState &ui, ModState &mod) {
    static bool loadedOnce = false;
    static double lastSave = 0.0;

    if (!loadedOnce) {
        loadedOnce = true;
        if (Load(ui, mod)) {
            ui.configDirty = false;
            ui.savedFlash = 1.2f; // indikator "saved" setelah auto-load
        }
    }

    if (ui.wantSave) {
        ui.wantSave = false;
        Save(ui, mod);
        ui.configDirty = false;
        ui.savedFlash = 1.2f;
        Ui::PushToast(ui, "Config saved");
        lastSave = NowSec();
        return;
    }
    if (ui.wantLoad) {
        ui.wantLoad = false;
        if (Load(ui, mod)) {
            ui.configDirty = false;
            Ui::PushToast(ui, "Config loaded");
        } else {
            Ui::PushToast(ui, "Config file not found");
        }
        return;
    }
    if (ui.wantReset) {
        ui.wantReset = false;
        mod = ModState{};
        ui.theme.accentPreset = 0;
        ui.theme.accent = Ui::AccentColor(0);
        ui.watermark = true;
        ui.keybinds["menu"] = ImGuiKey_M;
        Save(ui, mod);
        ui.configDirty = false;
        ui.savedFlash = 1.2f;
        Ui::PushToast(ui, "Config reset");
        lastSave = NowSec();
        return;
    }

    // Autosave: 1.5s setelah perubahan terakhir; tanpa toast (footer SAVED).
    if (ui.configDirty) {
        double now = NowSec();
        if (now - lastSave >= 1.5) {
            Save(ui, mod);
            ui.configDirty = false;
            ui.savedFlash = 1.2f;
            lastSave = now;
        }
    }
}

} // namespace Config
