// Widget custom Void Mod — lihat widgets.h untuk API.
// Keputusan layout: baris fitur tinggi tetap (label kiri, kontrol kanan,
// keybind lewat klik kanan / tahan label), semua ukuran diskalakan dari
// style.FontScaleDpi agar ikut density layar.

#include "widgets.h"

#include <cctype>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "imgui.h"
#include "imgui_internal.h"

namespace Ui {

// ---------------------------------------------------------------------------
// Warna turunan dari tema (diisi ApplyTheme, dibaca semua widget).
// ---------------------------------------------------------------------------
static ImVec4 g_Accent(0.36f, 0.84f, 0.55f, 1.0f);
static ImVec4 g_Text(0.92f, 0.93f, 0.95f, 1.0f);
static ImVec4 g_TextDim(0.58f, 0.61f, 0.66f, 1.0f);
static ImVec4 g_RowHover(1.0f, 1.0f, 1.0f, 0.05f);
static ImVec4 g_Frame(0.10f, 0.11f, 0.13f, 1.0f);
static ImVec4 g_FrameHover(0.14f, 0.16f, 0.19f, 1.0f);

static float S() {
    float d = ImGui::GetStyle().FontScaleDpi;
    return d > 0.0f ? d : 1.0f;
}

static ImVec4 Mix(const ImVec4 &a, const ImVec4 &b, float t) {
    return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
                  a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t);
}

static ImVec4 WithAlpha(const ImVec4 &c, float a) {
    return ImVec4(c.x, c.y, c.z, a);
}

void ApplyTheme(const Theme &theme) {
    g_Accent = theme.accent;
    g_Text = theme.text;
    g_TextDim = theme.textDim;
    g_RowHover = theme.rowHover;
    g_Frame = ImVec4(0.10f, 0.11f, 0.13f, 1.0f);
    g_FrameHover = Mix(g_Frame, theme.accent, 0.30f);

    ImGuiStyle &st = ImGui::GetStyle();
    st.WindowRounding = 8.0f;
    st.ChildRounding = 8.0f;
    st.PopupRounding = 8.0f;
    st.FrameRounding = 5.0f;
    st.GrabRounding = 4.0f;
    st.ScrollbarRounding = 8.0f;
    st.WindowBorderSize = 1.0f;
    st.FrameBorderSize = 1.0f;

    ImVec4 *c = st.Colors;
    c[ImGuiCol_Text] = theme.text;
    c[ImGuiCol_TextDisabled] = theme.textDim;
    c[ImGuiCol_WindowBg] = theme.windowBg;
    c[ImGuiCol_ChildBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_PopupBg] = ImVec4(theme.windowBg.x, theme.windowBg.y, theme.windowBg.z, 0.98f);
    c[ImGuiCol_Border] = theme.border;
    c[ImGuiCol_BorderShadow] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_FrameBg] = g_Frame;
    c[ImGuiCol_FrameBgHovered] = g_FrameHover;
    c[ImGuiCol_FrameBgActive] = Mix(g_Frame, theme.accent, 0.50f);
    c[ImGuiCol_Button] = g_Frame;
    c[ImGuiCol_ButtonHovered] = Mix(g_Frame, theme.accent, 0.40f);
    c[ImGuiCol_ButtonActive] = Mix(g_Frame, theme.accent, 0.65f);
    c[ImGuiCol_Header] = WithAlpha(theme.accent, 0.28f);
    c[ImGuiCol_HeaderHovered] = WithAlpha(theme.accent, 0.44f);
    c[ImGuiCol_HeaderActive] = WithAlpha(theme.accent, 0.60f);
    c[ImGuiCol_CheckMark] = theme.accent;
    c[ImGuiCol_SliderGrab] = theme.accent;
    c[ImGuiCol_SliderGrabActive] = theme.accent;
    c[ImGuiCol_Separator] = theme.border;
    c[ImGuiCol_SeparatorHovered] = WithAlpha(theme.accent, 0.60f);
    c[ImGuiCol_SeparatorActive] = theme.accent;
    c[ImGuiCol_ResizeGrip] = WithAlpha(theme.accent, 0.25f);
    c[ImGuiCol_ResizeGripHovered] = WithAlpha(theme.accent, 0.45f);
    c[ImGuiCol_ResizeGripActive] = WithAlpha(theme.accent, 0.65f);
    c[ImGuiCol_NavHighlight] = theme.accent;
    c[ImGuiCol_ModalWindowDimBg] = ImVec4(0, 0, 0, 0.55f);
}

// ---------------------------------------------------------------------------
// Animasi
// ---------------------------------------------------------------------------
float EaseOutCubic(float t) {
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    float inv = 1.0f - t;
    return 1.0f - inv * inv * inv;
}

float AnimTarget(const char *id, bool target, float durationSec) {
    ImGuiStorage *st = ImGui::GetStateStorage();
    ImGuiID iid = ImGui::GetID(id);
    float v = st->GetFloat(iid, target ? 1.0f : 0.0f);
    float step = ImGui::GetIO().DeltaTime / (durationSec > 0.0001f ? durationSec : 0.0001f);
    v = target ? (v + step > 1.0f ? 1.0f : v + step)
               : (v - step < 0.0f ? 0.0f : v - step);
    st->SetFloat(iid, v);
    return EaseOutCubic(v);
}

// ---------------------------------------------------------------------------
// Pencarian
// ---------------------------------------------------------------------------
bool FilterMatch(const char *text, const char *query) {
    if (query == nullptr || query[0] == '\0') return true;
    if (text == nullptr) return false;
    for (const char *t = text; *t != '\0'; ++t) {
        const char *a = t;
        const char *b = query;
        while (*a != '\0' && *b != '\0' &&
               tolower((unsigned char)*a) == tolower((unsigned char)*b)) {
            ++a;
            ++b;
        }
        if (*b == '\0') return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Keybind
// ---------------------------------------------------------------------------
const char *KeyName(int imguiKey) {
    if (imguiKey <= 0) return "NONE";
    const char *name = ImGui::GetKeyName((ImGuiKey)imguiKey);
    return (name != nullptr && name[0] != '\0') ? name : "NONE";
}

static int KeybindOf(const UiState &ui, const char *id) {
    auto it = ui.keybinds.find(std::string(id));
    return (it != ui.keybinds.end()) ? it->second : 0;
}

// Isi popup "Press any key" (dipanggil dari dalam baris, ID stack sudah unik).
static void DrawKeybindCapture(UiState &ui, const char *id) {
    ImGui::TextDisabled("Keybind: %s", id);
    ImGui::Text("Press any key...");
    ImGui::TextDisabled("Esc = clear, click outside = cancel");

    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        ui.keybinds[std::string(id)] = 0;
        ui.capturingKeybind = false;
        ImGui::CloseCurrentPopup();
        return;
    }
    for (int k = ImGuiKey_NamedKey_BEGIN; k < ImGuiKey_NamedKey_END; ++k) {
        if (k >= ImGuiKey_MouseLeft && k <= ImGuiKey_MouseWheelY) continue;
        if (ImGui::IsKeyPressed((ImGuiKey)k, false)) {
            ui.keybinds[std::string(id)] = k;
            ui.capturingKeybind = false;
            ImGui::CloseCurrentPopup();
            return;
        }
    }
}

// Deteksi pemicu keybind: klik kanan di seluruh baris, atau tahan label
// >0.45s (layar sentuh tidak punya klik kanan). Asumsi PushID(id) aktif.
static void PollKeybindTrigger(UiState &ui, const char *id, const ImVec2 &zoneMin,
                               const ImVec2 &zoneMax, bool rowHover) {
    if (ui.capturingKeybind) return;
    bool trigger = false;
    if (rowHover && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        trigger = true;
    }
    ImGuiStorage *st = ImGui::GetStateStorage();
    ImGuiID holdId = ImGui::GetID("##hold");
    if (rowHover && ImGui::IsMouseClicked(ImGuiMouseButton_Left) &&
        ImGui::IsMouseHoveringRect(zoneMin, zoneMax)) {
        st->SetFloat(holdId, (float)ImGui::GetTime());
    }
    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
        st->SetFloat(holdId, 0.0f);
    }
    float t0 = st->GetFloat(holdId, 0.0f);
    if (t0 > 0.0f && ImGui::GetTime() - t0 > 0.45 &&
        ImGui::IsMouseHoveringRect(zoneMin, zoneMax)) {
        st->SetFloat(holdId, 0.0f);
        trigger = true;
    }
    if (trigger) {
        ui.capturingKeybind = true;
        snprintf(ui.captureKeyId, sizeof(ui.captureKeyId), "%s", id);
        ImGui::OpenPopup("##kb");
    }
}

// Tutup state capture bila popup ditutup dari luar (klik di luar).
static void EndKeybindPopup(UiState &ui, const char *id) {
    if (ImGui::BeginPopup("##kb")) {
        DrawKeybindCapture(ui, id);
        ImGui::EndPopup();
    } else if (ui.capturingKeybind && strcmp(ui.captureKeyId, id) == 0) {
        ui.capturingKeybind = false;
    }
}

// Gambar latar baris + label; mengembalikan rect baris.
static void BeginRowSurface(const char *label, float rowH, bool rowHover,
                            const ImVec2 &start, float fullW) {
    ImDrawList *dl = ImGui::GetWindowDrawList();
    if (rowHover) {
        dl->AddRectFilled(start, ImVec2(start.x + fullW, start.y + rowH),
                          ImGui::GetColorU32(g_RowHover), 6.0f * S());
    }
    ImVec2 ts = ImGui::CalcTextSize(label);
    dl->AddText(ImVec2(start.x + 8.0f * S(), start.y + (rowH - ts.y) * 0.5f),
                ImGui::GetColorU32(g_Text), label);
}

// Badge keybind di sisi kanan label (bila terikat).
static void DrawKeybindBadge(int key, float rightEdge, float cy) {
    if (key <= 0) return;
    const float s = S();
    const char *kn = KeyName(key);
    ImVec2 ks = ImGui::CalcTextSize(kn);
    float bw = ks.x + 10.0f * s;
    float bh = ks.y + 4.0f * s;
    ImVec2 bp(rightEdge - bw, cy - bh * 0.5f);
    ImDrawList *dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(bp, ImVec2(bp.x + bw, bp.y + bh),
                      ImGui::GetColorU32(WithAlpha(g_Accent, 0.18f)), 4.0f * s);
    dl->AddText(ImVec2(bp.x + 5.0f * s, bp.y + (bh - ks.y) * 0.5f),
                ImGui::GetColorU32(g_TextDim), kn);
}

// ---------------------------------------------------------------------------
// Switch geser
// ---------------------------------------------------------------------------
bool ToggleSwitch(const char *id, bool *value) {
    const float s = S();
    const float h = 20.0f * s;
    const float w = 40.0f * s;
    const float r = h * 0.5f;

    ImGui::PushID(id);
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##sw", ImVec2(w, h));
    bool clicked = ImGui::IsItemClicked();
    if (clicked && value != nullptr) *value = !*value;

    ImGuiStorage *st = ImGui::GetStateStorage();
    ImGuiID animId = ImGui::GetID("##anim");
    float target = (value != nullptr && *value) ? 1.0f : 0.0f;
    float a = st->GetFloat(animId, target);
    float t = ImGui::GetIO().DeltaTime * 14.0f;
    if (t > 1.0f) t = 1.0f;
    a += (target - a) * t;
    st->SetFloat(animId, a);

    ImDrawList *dl = ImGui::GetWindowDrawList();
    ImVec4 track = Mix(ImVec4(0.22f, 0.24f, 0.27f, 1.0f), g_Accent, a);
    dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), ImGui::GetColorU32(track), r);
    float cx = p.x + r + a * (w - 2.0f * r);
    dl->AddCircleFilled(ImVec2(cx, p.y + r), r - 3.0f * s,
                        ImGui::GetColorU32(ImVec4(0.96f, 0.97f, 0.98f, 1.0f)), 20);
    dl->AddRect(p, ImVec2(p.x + w, p.y + h),
                ImGui::GetColorU32(WithAlpha(g_TextDim, 0.25f)), r, 0, 1.0f);

    ImGui::PopID();
    return clicked;
}

// ---------------------------------------------------------------------------
// Baris toggle
// ---------------------------------------------------------------------------
bool ToggleRow(const char *id, const char *label, bool *value, UiState &ui) {
    const float s = S();
    const float rowH = ImGui::GetTextLineHeight() + 14.0f * s;
    const float swW = 40.0f * s;
    const float swH = 20.0f * s;
    const float padX = 8.0f * s;

    ImGui::PushID(id);
    ImVec2 start = ImGui::GetCursorScreenPos();
    float fullW = ImGui::GetContentRegionAvail().x;
    ImVec2 swPos(start.x + fullW - padX - swW, start.y + (rowH - swH) * 0.5f);

    bool inWindow = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByPopup |
                                           ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
    bool rowHover = inWindow && ImGui::IsMouseHoveringRect(
                                       start, ImVec2(start.x + fullW, start.y + rowH));

    BeginRowSurface(label, rowH, rowHover, start, fullW);
    float cy = start.y + rowH * 0.5f;
    DrawKeybindBadge(KeybindOf(ui, id), swPos.x - 8.0f * s, cy);

    ImVec2 zoneMin = start;
    ImVec2 zoneMax(swPos.x - 8.0f * s, start.y + rowH);
    PollKeybindTrigger(ui, id, zoneMin, zoneMax, rowHover);

    ImGui::SetCursorScreenPos(swPos);
    bool changed = ToggleSwitch("##sw", value);

    ImGui::SetCursorScreenPos(start);
    ImGui::Dummy(ImVec2(fullW, rowH));
    EndKeybindPopup(ui, id);
    ImGui::PopID();
    return changed;
}

// ---------------------------------------------------------------------------
// Baris slider: track rounded + value box yang bisa diketik.
// Commit value box: Enter atau kehilangan fokus; Esc membatalkan edit.
// ---------------------------------------------------------------------------
bool SliderRow(const char *id, const char *label, float *value, float lo, float hi,
               const char *fmt, UiState &ui) {
    const float s = S();
    const float rowH = ImGui::GetTextLineHeight() + 14.0f * s;
    const float boxW = 64.0f * s;
    const float gap = 8.0f * s;
    const float trackH = 7.0f * s;
    const float hitH = 22.0f * s;
    float trackW = ImGui::GetContentRegionAvail().x * 0.45f;
    if (trackW < 70.0f * s) trackW = 70.0f * s;
    if (trackW > 200.0f * s) trackW = 200.0f * s;

    ImGui::PushID(id);
    ImVec2 start = ImGui::GetCursorScreenPos();
    float fullW = ImGui::GetContentRegionAvail().x;
    float rightX = start.x + fullW - (trackW + gap + boxW);
    ImVec2 trackPos(rightX, start.y + (rowH - trackH) * 0.5f);
    float cy = start.y + rowH * 0.5f;

    bool inWindow = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByPopup |
                                           ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
    bool rowHover = inWindow && ImGui::IsMouseHoveringRect(
                                       start, ImVec2(start.x + fullW, start.y + rowH));

    BeginRowSurface(label, rowH, rowHover, start, fullW);
    DrawKeybindBadge(KeybindOf(ui, id), rightX - 8.0f * s, cy);

    ImVec2 zoneMin = start;
    ImVec2 zoneMax(rightX - 8.0f * s, start.y + rowH);
    PollKeybindTrigger(ui, id, zoneMin, zoneMax, rowHover);

    // Track: drag selama tombol kiri aktif.
    ImGui::SetCursorScreenPos(ImVec2(rightX, start.y + (rowH - hitH) * 0.5f));
    ImGui::InvisibleButton("##track", ImVec2(trackW, hitH));
    bool dragging = ImGui::IsItemActive();
    bool changed = false;
    if (dragging && value != nullptr && hi > lo) {
        float t = (ImGui::GetIO().MousePos.x - rightX) / trackW;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        float nv = lo + t * (hi - lo);
        if (nv != *value) {
            *value = nv;
            changed = true;
        }
    }

    // Gambar track + knob.
    float frac = 0.0f;
    if (value != nullptr && hi > lo) {
        frac = (*value - lo) / (hi - lo);
        if (frac < 0.0f) frac = 0.0f;
        if (frac > 1.0f) frac = 1.0f;
    }
    ImDrawList *dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(trackPos, ImVec2(trackPos.x + trackW, trackPos.y + trackH),
                      ImGui::GetColorU32(ImVec4(0.22f, 0.24f, 0.27f, 1.0f)),
                      trackH * 0.5f);
    dl->AddRectFilled(trackPos, ImVec2(trackPos.x + trackW * frac, trackPos.y + trackH),
                      ImGui::GetColorU32(g_Accent), trackH * 0.5f);
    dl->AddCircleFilled(ImVec2(rightX + trackW * frac, trackPos.y + trackH * 0.5f),
                        7.0f * s, ImGui::GetColorU32(ImVec4(0.96f, 0.97f, 0.98f, 1.0f)),
                        20);

    // Value box ketik.
    ImGui::SetCursorScreenPos(ImVec2(rightX + trackW + gap, start.y + (rowH - hitH) * 0.5f));
    ImGui::SetNextItemWidth(boxW);
    std::string &slot = ui.editBuffers[id];
    ImGuiID vid = ImGui::GetID("##val");
    bool editing = (ImGui::GetActiveID() == vid);
    char buf[32];
    if (!editing) {
        snprintf(buf, sizeof(buf), (fmt != nullptr) ? fmt : "%.1f",
                 (value != nullptr) ? *value : 0.0f);
        slot = buf;
    } else {
        snprintf(buf, sizeof(buf), "%s", slot.c_str());
    }
    auto commit = [&](const char *text) {
        char *end = nullptr;
        float parsed = strtof(text, &end);
        if (end != text && value != nullptr) {
            if (parsed < lo) parsed = lo;
            if (parsed > hi) parsed = hi;
            if (parsed != *value) {
                *value = parsed;
                changed = true;
            }
        }
        slot.clear();
    };
    if (ImGui::InputText("##val", buf, sizeof(buf),
                         ImGuiInputTextFlags_EnterReturnsTrue |
                             ImGuiInputTextFlags_CharsDecimal |
                             ImGuiInputTextFlags_AutoSelectAll)) {
        commit(buf);
    } else if (ImGui::IsItemActive()) {
        slot = buf;
    } else if (ImGui::IsItemDeactivatedAfterEdit()) {
        commit(buf);
    }

    ImGui::SetCursorScreenPos(start);
    ImGui::Dummy(ImVec2(fullW, rowH));
    EndKeybindPopup(ui, id);
    ImGui::PopID();
    return changed;
}

// ---------------------------------------------------------------------------
// Tombol keybind mandiri (menu key)
// ---------------------------------------------------------------------------
bool KeybindButton(const char *id, UiState &ui) {
    ImGui::PushID(id);
    int before = KeybindOf(ui, id);
    char label[40];
    snprintf(label, sizeof(label), "%s", KeyName(before));
    bool changed = false;
    if (SmallButton(label)) {
        ui.capturingKeybind = true;
        snprintf(ui.captureKeyId, sizeof(ui.captureKeyId), "%s", id);
        ImGui::OpenPopup("##kb");
    }
    EndKeybindPopup(ui, id);
    int after = KeybindOf(ui, id);
    changed = (after != before);
    ImGui::PopID();
    return changed;
}

// ---------------------------------------------------------------------------
// Kontrol kecil
// ---------------------------------------------------------------------------
bool SearchBox(char *buf, int bufSize) {
    const float s = S();
    if (buf == nullptr || bufSize <= 0) return false;
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    bool submitted = ImGui::InputTextWithHint(
        "##search", "Search features...", buf, (size_t)bufSize,
        ImGuiInputTextFlags_AutoSelectAll);
    bool cleared = false;
    if (buf[0] != '\0') {
        ImVec2 rmin = ImGui::GetItemRectMin();
        ImVec2 rmax = ImGui::GetItemRectMax();
        float cx = rmax.x - 16.0f * s;
        float cy = (rmin.y + rmax.y) * 0.5f;
        ImDrawList *dl = ImGui::GetWindowDrawList();
        dl->AddText(ImVec2(cx - 3.0f, cy - ImGui::GetTextLineHeight() * 0.5f),
                    ImGui::GetColorU32(g_TextDim), "x");
        if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            buf[0] = '\0';
            cleared = true;
        }
    }
    return submitted || cleared;
}

bool TabButton(const char *label, bool active) {
    const float s = S();
    ImVec2 ts = ImGui::CalcTextSize(label);
    float w = ts.x + 28.0f * s;
    float h = ts.y + 14.0f * s;
    ImGui::PushID(label);
    ImGui::InvisibleButton("##tab", ImVec2(w, h));
    bool hovered = ImGui::IsItemHovered();
    bool clicked = ImGui::IsItemClicked();
    ImVec2 p = ImGui::GetItemRectMin();
    ImVec2 pmax = ImGui::GetItemRectMax();
    ImDrawList *dl = ImGui::GetWindowDrawList();
    if (active) {
        dl->AddRectFilled(p, pmax, ImGui::GetColorU32(WithAlpha(g_Accent, 0.16f)),
                          6.0f * s);
        float uw = ts.x + 8.0f * s;
        float ux = p.x + (w - uw) * 0.5f;
        dl->AddRectFilled(ImVec2(ux, pmax.y - 2.0f * s), ImVec2(ux + uw, pmax.y),
                          ImGui::GetColorU32(g_Accent), 1.0f);
    } else if (hovered) {
        dl->AddRectFilled(p, pmax, ImGui::GetColorU32(ImVec4(1, 1, 1, 0.06f)),
                          6.0f * s);
    }
    ImVec4 col = active ? g_Accent : (hovered ? g_Text : g_TextDim);
    dl->AddText(ImVec2(p.x + 14.0f * s, p.y + (h - ts.y) * 0.5f),
                ImGui::GetColorU32(col), label);
    ImGui::PopID();
    return clicked;
}

bool SmallButton(const char *label) {
    ImGui::PushStyleColor(ImGuiCol_Button, g_Frame);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, g_FrameHover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,
                          Mix(g_Frame, g_Accent, 0.65f));
    bool pressed = ImGui::Button(label);
    ImGui::PopStyleColor(3);
    return pressed;
}

void Badge(const char *text, const ImVec4 &bg) {
    const float s = S();
    ImVec2 ts = ImGui::CalcTextSize(text);
    float w = ts.x + 12.0f * s;
    float h = ts.y + 6.0f * s;
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImDrawList *dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h),
                      ImGui::GetColorU32(bg), 4.0f * s);
    dl->AddText(ImVec2(p.x + 6.0f * s, p.y + (h - ts.y) * 0.5f),
                ImGui::GetColorU32(g_Text), text);
    ImGui::Dummy(ImVec2(w + 6.0f * s, 0.0f));
}

void Watermark(const char *text) {
    if (text == nullptr) return;
    ImVec2 ts = ImGui::CalcTextSize(text);
    ImVec2 display = ImGui::GetIO().DisplaySize;
    ImVec2 pos(display.x - ts.x - 12.0f, display.y - ts.y - 10.0f);
    ImGui::GetForegroundDrawList()->AddText(pos, IM_COL32(255, 255, 255, 88), text);
}

// ---------------------------------------------------------------------------
// Toast (di bawah header)
// ---------------------------------------------------------------------------
void PushToast(UiState &ui, const char *fmt, ...) {
    if (fmt == nullptr) return;
    int slot = -1;
    float oldest = -1.0f;
    for (int i = 0; i < kMaxToasts; ++i) {
        if (!ui.toasts[i].active) {
            slot = i;
            break;
        }
        if (ui.toasts[i].age > oldest) {
            oldest = ui.toasts[i].age;
            slot = i;
        }
    }
    if (slot < 0) return;
    Toast &t = ui.toasts[slot];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(t.text, sizeof(t.text), fmt, ap);
    va_end(ap);
    t.active = true;
    t.age = 0.0f;
    t.life = 2.4f;
}

void DrawToasts(UiState &ui, const ImVec2 &anchor, float width) {
    const float s = S();
    const float h = 30.0f * s;
    ImDrawList *dl = ImGui::GetWindowDrawList();
    int shown = 0;
    for (int i = 0; i < kMaxToasts; ++i) {
        Toast &t = ui.toasts[i];
        if (!t.active) continue;
        t.age += ImGui::GetIO().DeltaTime;
        if (t.age >= t.life) {
            t.active = false;
            continue;
        }
        float fin = t.age / 0.15f;
        if (fin > 1.0f) fin = 1.0f;
        float fout = (t.life - t.age) / 0.4f;
        if (fout > 1.0f) fout = 1.0f;
        float a = fin * fout;

        ImVec2 p0(anchor.x, anchor.y + shown * (h + 6.0f * s));
        ImVec2 p1(anchor.x + width, p0.y + h);
        dl->AddRectFilled(p0, p1, IM_COL32(18, 20, 24, (int)(235.0f * a)), 6.0f * s);
        dl->AddRectFilled(p0, ImVec2(p0.x + 3.0f * s, p1.y),
                          IM_COL32((int)(g_Accent.x * 255.0f),
                                   (int)(g_Accent.y * 255.0f),
                                   (int)(g_Accent.z * 255.0f), (int)(255.0f * a)),
                          6.0f * s);
        dl->AddRect(p0, p1,
                    IM_COL32(255, 255, 255, (int)(40.0f * a)), 6.0f * s);
        ImVec2 ts = ImGui::CalcTextSize(t.text);
        dl->AddText(ImVec2(p0.x + 12.0f * s, p0.y + (h - ts.y) * 0.5f),
                    IM_COL32(236, 238, 241, (int)(255.0f * a)), t.text);
        ++shown;
    }
}

} // namespace Ui
