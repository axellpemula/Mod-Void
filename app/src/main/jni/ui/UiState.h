#pragma once

// State UI murni: tidak ada satu pun field di sini yang menyentuh state game.
// State fitur (Godmode, speed, dll) hidup di struct ModState per kategori pada
// features/*.h (langkah 5); widget di widgets.cpp hanya menerima pointer ke
// nilai primitif sehingga pemisahan ini tetap terjaga.

#include <atomic>
#include <cstdint>
#include <string>
#include <unordered_map>

#include "imgui.h"

namespace Ui {

// Tab bar: satu tab per kategori fitur.
enum TabId {
    Tab_Player = 0,
    Tab_Vehicle,
    Tab_Economy,
    Tab_World,
    Tab_Visual,
    Tab_Settings,
    Tab_About,
    kTabCount
};
constexpr const char *kTabNames[kTabCount] = {
    "Player", "Vehicle", "Economy", "World", "Visual", "Settings", "About",
};

// ---------------------------------------------------------------------------
// Tema: satu warna aksen (dipilih dari Settings) + background gelap.
// ---------------------------------------------------------------------------
constexpr int kAccentCount = 6;

inline ImVec4 AccentColor(int i) {
    switch (i) {
        case 0: return ImVec4(0.36f, 0.84f, 0.55f, 1.0f); // Mint
        case 1: return ImVec4(0.31f, 0.76f, 0.97f, 1.0f); // Sky
        case 2: return ImVec4(1.00f, 0.70f, 0.00f, 1.0f); // Amber
        case 3: return ImVec4(1.00f, 0.32f, 0.32f, 1.0f); // Coral
        case 4: return ImVec4(0.70f, 0.53f, 1.00f, 1.0f); // Violet
        default: return ImVec4(0.69f, 0.75f, 0.78f, 1.0f); // Steel
    }
}

inline const char *AccentName(int i) {
    switch (i) {
        case 0: return "Mint";
        case 1: return "Sky";
        case 2: return "Amber";
        case 3: return "Coral";
        case 4: return "Violet";
        default: return "Steel";
    }
}

struct Theme {
    int accentPreset = 0;
    ImVec4 accent = ImVec4(0.36f, 0.84f, 0.55f, 1.0f);
    ImVec4 windowBg = ImVec4(0.055f, 0.062f, 0.075f, 0.94f);
    ImVec4 border = ImVec4(1.0f, 1.0f, 1.0f, 0.10f);
    ImVec4 text = ImVec4(0.92f, 0.93f, 0.95f, 1.0f);
    ImVec4 textDim = ImVec4(0.58f, 0.61f, 0.66f, 1.0f);
    ImVec4 rowHover = ImVec4(1.0f, 1.0f, 1.0f, 0.05f);
};

// ---------------------------------------------------------------------------
// Toast: muncul di bawah header saat fitur diaktifkan/dimatikan.
// ---------------------------------------------------------------------------
constexpr int kMaxToasts = 6;

struct Toast {
    bool active = false;
    float age = 0.0f;
    float life = 2.4f;
    char text[112] = {};
};

// ---------------------------------------------------------------------------
// UiState
// ---------------------------------------------------------------------------
struct UiState {
    // menu
    bool open = true;
    bool collapsed = false;     // header tetap tampil, body disembunyikan
    float openAnim = 1.0f;      // progres 0..1, ease-out 180ms (AnimTarget)
    int activeTab = Tab_Player;

    // permintaan ke lapisan config (langkah 6) — dikonsumsi lalu di-reset
    bool wantSave = false;
    bool wantLoad = false;
    bool wantReset = false;

    // search: memfilter baris toggle lintas tab (dihandle menu.cpp)
    char search[64] = {};
    bool wantSearchFocus = false;

    // keybind: klik kanan / tahan label pada baris -> popup "Press any key".
    // Key disimpan per fitur (id baris) sebagai ImGuiKey; 0 = tidak terikat.
    bool capturingKeybind = false;
    char captureKeyId[48] = {};
    std::unordered_map<std::string, int> keybinds;

    // buffer ketik slider (id baris -> teks yang sedang diedit)
    std::unordered_map<std::string, std::string> editBuffers;

    // toast
    Toast toasts[kMaxToasts];

    // permintaan toast dari thread apply (hack_thread) — dikonsumsi DrawMenu
    // di thread GL: 1=Run restarted, 2=Added 1000 coins, 3=Added 10 keys.
    std::atomic<int> toastRequest{0};

    // footer status config (diisi langkah 6)
    bool configDirty = false;   // true = ada perubahan belum disimpan
    float savedFlash = 0.0f;    // >0: indikator "saved" masih menyala

    // header
    float fps = 0.0f;

    // tema
    Theme theme;
    bool watermark = true;
};

// Format + dorong toast ke slot kosong (atau slot tertua bila penuh).
void PushToast(UiState &ui, const char *fmt, ...);

} // namespace Ui

// Instance global: ditulis RenderUI/GL thread + dibaca hack_thread (field
// primitif/atomik saja yang lintas thread).
inline Ui::UiState g_Ui{};
