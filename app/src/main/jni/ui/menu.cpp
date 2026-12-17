// Menu utama Void Mod — lihat menu.h.
// Layout: header (judul + badge versi/arsitektur + FPS + collapse) ->
// body (tab bar scroll-horizontal, search, konten tab, footer) -> toast
// dirender di atas, watermark di pojok layar.
//
// Catatan: tombol footer hanya menandai flag wantSave/wantLoad/wantReset;
// lapisan config (langkah 6) yang menulis file dan mengisi savedFlash.

#include "menu.h"

#include <cfloat>
#include <cstdio>
#include <cstring>

#include "imgui.h"
#include "widgets.h"
#include "../features/ModState.h"
#include "../features/features.h"

namespace Ui {
namespace {

float S() {
    float d = ImGui::GetStyle().FontScaleDpi;
    return d > 0.0f ? d : 1.0f;
}

// Tinggi tetap tiap bagian body; dipakai untuk animasi collapse (clip) sehingga
// angka yang dipakai menghitung dan menggambar harus sama.
struct BodyMetrics {
    float tabs;
    float search;
    float content;
    float footer;
    float total;
};

BodyMetrics Metrics(float s, float displayH) {
    BodyMetrics m;
    m.tabs = ImGui::GetTextLineHeight() + 16.0f * s;
    m.search = ImGui::GetFrameHeight();
    m.content = 340.0f * s;
    float cap = displayH * 0.55f;
    if (m.content > cap) m.content = cap;
    if (m.content < 140.0f * s) m.content = 140.0f * s;
    m.footer = ImGui::GetFrameHeight();
    const float gap = 8.0f * s;
    m.total = m.tabs + gap + m.search + gap + m.content + gap + m.footer;
    return m;
}

// ---------------------------------------------------------------------------
// Header
// ---------------------------------------------------------------------------
void DrawHeader(UiState &ui, float s) {
    const float h = 34.0f * s;
    ImVec2 p = ImGui::GetCursorScreenPos();
    float fullW = ImGui::GetContentRegionAvail().x;
    ImDrawList *dl = ImGui::GetWindowDrawList();
    ImU32 colAccent = ImGui::GetColorU32(ui.theme.accent);
    ImU32 colText = ImGui::GetColorU32(ui.theme.text);
    ImU32 colDim = ImGui::GetColorU32(ui.theme.textDim);

    const char *title = "VOID MOD";
    ImVec2 ts = ImGui::CalcTextSize(title);
    dl->AddText(ImVec2(p.x, p.y + (h - ts.y) * 0.5f), colAccent, title);
    float x = p.x + ts.x + 8.0f * s;

    // Badge identitas build: versi game + arsitektur target (bukan hiasan).
    auto badge = [&](const char *txt, ImVec4 bg, ImU32 fg) {
        ImVec2 bts = ImGui::CalcTextSize(txt);
        float bw = bts.x + 10.0f * s;
        float bh = bts.y + 6.0f * s;
        float y = p.y + (h - bh) * 0.5f;
        dl->AddRectFilled(ImVec2(x, y), ImVec2(x + bw, y + bh),
                          ImGui::GetColorU32(bg), 4.0f * s);
        dl->AddText(ImVec2(x + 5.0f * s, y + (bh - bts.y) * 0.5f), fg, txt);
        x += bw + 6.0f * s;
    };
    badge("3.73.0", ImVec4(ui.theme.accent.x, ui.theme.accent.y, ui.theme.accent.z, 0.16f),
          colText);
    badge("arm64-v8a", ImVec4(1.0f, 1.0f, 1.0f, 0.08f), colDim);

    // Tombol collapse (kanan).
    float cb = 26.0f * s;
    ImVec2 cbP(p.x + fullW - cb, p.y + (h - cb) * 0.5f);
    ImGui::SetCursorScreenPos(cbP);
    ImGui::InvisibleButton("##collapse", ImVec2(cb, cb));
    if (ImGui::IsItemClicked()) ui.collapsed = !ui.collapsed;
    bool cbHover = ImGui::IsItemHovered();
    float cx = cbP.x + cb * 0.5f;
    float cy = cbP.y + cb * 0.5f;
    if (cbHover) {
        dl->AddRectFilled(cbP, ImVec2(cbP.x + cb, cbP.y + cb),
                          IM_COL32(255, 255, 255, 16), 5.0f * s);
    }
    ImVec2 chev[3];
    if (!ui.collapsed) {  // body terlihat -> chevron atas (aksi: tutup)
        chev[0] = ImVec2(cx - 4.0f * s, cy + 2.0f * s);
        chev[1] = ImVec2(cx, cy - 2.0f * s);
        chev[2] = ImVec2(cx + 4.0f * s, cy + 2.0f * s);
    } else {              // tersembunyi -> chevron bawah (aksi: buka)
        chev[0] = ImVec2(cx - 4.0f * s, cy - 2.0f * s);
        chev[1] = ImVec2(cx, cy + 2.0f * s);
        chev[2] = ImVec2(cx + 4.0f * s, cy - 2.0f * s);
    }
    dl->AddPolyline(chev, 3, cbHover ? colText : colDim, ImDrawFlags_None, 2.0f * s);

    // Indikator FPS (di kiri collapse).
    char fpsBuf[24];
    snprintf(fpsBuf, sizeof(fpsBuf), "%.0f FPS", ui.fps);
    ImVec2 fts = ImGui::CalcTextSize(fpsBuf);
    dl->AddText(ImVec2(cbP.x - 10.0f * s - fts.x, p.y + (h - fts.y) * 0.5f),
                colDim, fpsBuf);

    // Garis bawah header + majukan kursor.
    dl->AddLine(ImVec2(p.x, p.y + h - 1.0f), ImVec2(p.x + fullW, p.y + h - 1.0f),
                ImGui::GetColorU32(ui.theme.border));
    ImGui::SetCursorScreenPos(p);
    ImGui::Dummy(ImVec2(fullW, h));
}

// ---------------------------------------------------------------------------
// Konten tab game (Player / Vehicle / World / Visual)
// ---------------------------------------------------------------------------
bool DrawGameTabContent(UiState &ui, TabId tab, const char *query) {
    // Pencocokan per-baris lewat Ui::FilterMatch(ui, label) di tiap fitur
    // (query = nullptr saat tab aktif; mode search memanggil semua tab).
    (void)query;
    switch (tab) {
        case Tab_Player:  return Features::DrawPlayer(ui, g_Mod);
        case Tab_Vehicle: return Features::DrawVehicle(ui, g_Mod);
        case Tab_Economy: return Features::DrawEconomy(ui, g_Mod);
        case Tab_World:   return Features::DrawWorld(ui, g_Mod);
        case Tab_Visual:  return Features::DrawVisual(ui, g_Mod);
        default:          return false;
    }
}

// ---------------------------------------------------------------------------
// Settings
// ---------------------------------------------------------------------------
void DrawSettings(UiState &ui, float s) {
    // Pilih warna aksen (satu aksen untuk seluruh tema).
    ImVec2 p = ImGui::GetCursorScreenPos();
    float fullW = ImGui::GetContentRegionAvail().x;
    ImGui::TextUnformatted("Accent color");
    const float sw = 22.0f * s;
    const float gap = 6.0f * s;
    float totalW = kAccentCount * sw + (kAccentCount - 1) * gap;
    float x0 = p.x + fullW - totalW;
    for (int i = 0; i < kAccentCount; ++i) {
        ImGui::SetCursorScreenPos(ImVec2(x0 + i * (sw + gap), p.y));
        ImGui::PushID(i);
        ImGui::InvisibleButton("##a", ImVec2(sw, sw));
        bool clicked = ImGui::IsItemClicked();
        ImVec2 a = ImGui::GetItemRectMin();
        ImVec2 b = ImGui::GetItemRectMax();
        ImDrawList *dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(a, b, ImGui::GetColorU32(AccentColor(i)), 4.0f * s);
        bool selected = (ui.theme.accentPreset == i);
        dl->AddRect(a, b,
                    selected ? IM_COL32(240, 242, 245, 255) : IM_COL32(255, 255, 255, 60),
                    4.0f * s, 0, selected ? 2.0f : 1.0f);
        if (clicked) {
            ui.theme.accentPreset = i;
            ui.theme.accent = AccentColor(i);
            ui.configDirty = true;
        }
        ImGui::PopID();
    }
    ImGui::SetCursorScreenPos(p);
    ImGui::Dummy(ImVec2(fullW, sw));

    ImGui::Spacing();
    if (ToggleRow("watermark", "Watermark", &ui.watermark, ui)) {
        ui.configDirty = true;
    }

    ImGui::Spacing();
    // Keybind menu: tombol mandiri di kanan baris.
    ImVec2 r = ImGui::GetCursorScreenPos();
    float rw = ImGui::GetContentRegionAvail().x;
    ImGui::TextUnformatted("Menu key");
    int menuKey = 0;
    {
        auto it = ui.keybinds.find(std::string("menu"));
        if (it != ui.keybinds.end()) menuKey = it->second;
    }
    float labelW = ImGui::CalcTextSize(KeyName(menuKey)).x;
    float btnW = labelW + ImGui::GetStyle().FramePadding.x * 2.0f + 4.0f * s;
    ImGui::SetCursorScreenPos(ImVec2(r.x + rw - btnW, r.y));
    if (KeybindButton("menu", ui)) {
        ui.configDirty = true;
    }
    ImGui::SetCursorScreenPos(r);
    ImGui::Dummy(ImVec2(rw, ImGui::GetFrameHeight()));

    ImGui::Spacing();
    ImGui::TextDisabled("Config: /sdcard/Android/data/com.kiloo.subwaysurf/files/config.json");

    ImGui::Spacing();
    // Reset seluruh fitur ke default pabrik ModState (config ikut ditandai).
    if (SmallButton("Reset feature defaults")) {
        g_Mod = ModState{};
        ui.configDirty = true;
    }
}

// ---------------------------------------------------------------------------
// About
// ---------------------------------------------------------------------------
void DrawAbout(UiState &ui, float s) {
    (void)ui;
    (void)s;
    ImGui::TextUnformatted("Void Mod");
    ImGui::Spacing();
    ImGui::TextDisabled("Game: Subway Surfers 3.73.0");
    ImGui::TextDisabled("Package: com.kiloo.subwaysurf");
    ImGui::TextDisabled("Arch: arm64-v8a (base IL2CPP)");
    ImGui::TextDisabled("Offsets: dump.cs 3.73.0 -> Offsets.hpp");
    ImGui::TextDisabled("UI: Dear ImGui " IMGUI_VERSION);
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::TextDisabled("Config dir: Android/data/com.kiloo.subwaysurf/files");
}

// ---------------------------------------------------------------------------
// Footer
// ---------------------------------------------------------------------------
void DrawFooter(UiState &ui, float s) {
    ImVec2 p = ImGui::GetCursorScreenPos();
    float fullW = ImGui::GetContentRegionAvail().x;
    float btnH = ImGui::GetFrameHeight();

    if (SmallButton("Save")) ui.wantSave = true;
    ImGui::SameLine(0, 6.0f * s);
    if (SmallButton("Load")) ui.wantLoad = true;
    ImGui::SameLine(0, 6.0f * s);
    if (SmallButton("Reset")) ui.wantReset = true;

    const char *status;
    ImVec4 statusCol;
    if (ui.configDirty) {
        status = "UNSAVED";
        statusCol = ImVec4(1.0f, 0.70f, 0.0f, 1.0f);
    } else if (ui.savedFlash > 0.0f) {
        status = "SAVED";
        statusCol = ui.theme.accent;
    } else {
        status = "saved";
        statusCol = ui.theme.textDim;
    }
    ImVec2 sts = ImGui::CalcTextSize(status);
    ImGui::GetWindowDrawList()->AddText(
        ImVec2(p.x + fullW - sts.x, p.y + (btnH - sts.y) * 0.5f),
        ImGui::GetColorU32(statusCol), status);
}

} // namespace

// ---------------------------------------------------------------------------
// DrawMenu
// ---------------------------------------------------------------------------
bool DrawMenu(UiState &ui) {
    ImGuiIO &io = ImGui::GetIO();
    ApplyTheme(ui.theme);
    ui.fps = io.Framerate;

    // Toast dari thread apply (hack_thread) — dikonsumsi di sini (GL thread).
    int req = ui.toastRequest.exchange(0);
    if (req == 1) {
        PushToast(ui, "Run restarted");
    } else if (req == 2) {
        PushToast(ui, "Added 1000 coins");
    } else if (req == 3) {
        PushToast(ui, "Added 10 keys");
    }
    if (ui.savedFlash > 0.0f) {
        ui.savedFlash -= io.DeltaTime;
        if (ui.savedFlash < 0.0f) ui.savedFlash = 0.0f;
    }

    const float s = S();
    const float anim = AnimTarget("menu", ui.open, 0.18f);
    if (!ui.open && anim <= 0.004f) return false;

    const float w = 372.0f * s;
    ImGui::SetNextWindowPos(ImVec2(16.0f * s, 28.0f * s), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(ImVec2(w, 0.0f), ImVec2(w, FLT_MAX));
    ImGui::SetNextWindowBgAlpha(ui.theme.windowBg.w * anim);

    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar |
                                   ImGuiWindowFlags_NoResize |
                                   ImGuiWindowFlags_NoCollapse |
                                   ImGuiWindowFlags_NoScrollbar;
    bool visible = ImGui::Begin("Void Mod", nullptr, flags);
    ImVec2 winMin(0.0f, 0.0f);
    ImVec2 winMax(0.0f, 0.0f);
    ImVec2 toastAnchor(0.0f, 0.0f);
    if (visible) {
        winMin = ImGui::GetWindowPos();
        winMax = ImVec2(winMin.x + ImGui::GetWindowSize().x,
                        winMin.y + ImGui::GetWindowSize().y);

        DrawHeader(ui, s);
        toastAnchor = ImGui::GetCursorScreenPos();

        BodyMetrics m = Metrics(s, io.DisplaySize.y);
        float bodyT = AnimTarget("body", !ui.collapsed, 0.18f);
        if (bodyT > 0.004f) {
            ImGui::BeginChild("##body", ImVec2(0.0f, m.total * bodyT),
                              ImGuiChildFlags_None, ImGuiWindowFlags_NoScrollbar);
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 8.0f * s));

            // Tab bar horizontal (scroll drag untuk layar sempit).
            ImGui::BeginChild("##tabs", ImVec2(0.0f, m.tabs), ImGuiChildFlags_None,
                              ImGuiWindowFlags_HorizontalScrollbar);
            for (int i = 0; i < kTabCount; ++i) {
                if (i > 0) ImGui::SameLine(0, 4.0f * s);
                if (TabButton(kTabNames[i], ui.activeTab == i)) ui.activeTab = i;
            }
            ImGui::EndChild();

            // Search: filter realtime lintas tab.
            if (ui.wantSearchFocus) {
                ImGui::SetKeyboardFocusHere();
                ui.wantSearchFocus = false;
            }
            SearchBox(ui.search, sizeof(ui.search));

            ImGui::BeginChild("##content", ImVec2(0.0f, m.content),
                              ImGuiChildFlags_None, ImGuiWindowFlags_None);
            const char *query = ui.search;
            if (query[0] != '\0') {
                bool any = false;
                for (int t = 0; t <= Tab_Visual; ++t) {
                    if (DrawGameTabContent(ui, (TabId)t, query)) any = true;
                }
                if (!any) ImGui::TextDisabled("No features match \"%s\".", query);
            } else if (ui.activeTab <= Tab_Visual) {
                DrawGameTabContent(ui, (TabId)ui.activeTab, nullptr);
            } else if (ui.activeTab == Tab_Settings) {
                DrawSettings(ui, s);
            } else {
                DrawAbout(ui, s);
            }
            ImGui::EndChild();

            DrawFooter(ui, s);

            ImGui::PopStyleVar();
            ImGui::EndChild();
        }
    }
    ImGui::End();

    // Toast di bawah header (digambar terakhir agar di atas konten).
    if (visible) {
        float toastW = w - ImGui::GetStyle().WindowPadding.x * 2.0f;
        DrawToasts(ui, toastAnchor, toastW);
    }

    // Penutupan: konten menggelap saat background memudar (ease-out 180ms).
    if (!ui.open && anim < 0.999f && visible) {
        int darken = (int)(230.0f * (1.0f - anim));
        ImGui::GetForegroundDrawList()->AddRectFilled(
            winMin, winMax, IM_COL32(0, 0, 0, darken),
            ImGui::GetStyle().WindowRounding);
    }

    if (ui.watermark) Watermark("Void Mod - 3.73.0");
    return ui.open;
}

} // namespace Ui
