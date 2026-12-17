#pragma once

// Widget custom Void Mod. Semua kontrol visual non-standar ada di sini:
// switch geser, slider rounded + value box ketik, baris fitur (label kunci,
// kontrol kanan, keybind), tab, badge, toast, watermark.
//
// Konvensi: fungsi yang mengubah nilai mengembalikan true saat nilai berubah
// (pemanggil — menu.cpp — yang memutuskan push toast / tandai configDirty).

#include <cstddef>

#include "UiState.h"

namespace Ui {

// Terapkan tema ke ImGui style + simpan warna turunan untuk widget.
void ApplyTheme(const Theme &theme);

// Animasi
float EaseOutCubic(float t);
// Progres 0..1 menuju `target` dalam durationSec; state per id di ImGuiStorage.
float AnimTarget(const char *id, bool target, float durationSec);

// Pencarian case-insensitive substring; query kosong = cocok semua.
bool FilterMatch(const char *text, const char *query);

// ---------------------------------------------------------------------------
// Baris fitur: label kiri, kontrol kanan, area baris ter-highlight saat hover.
// Klik kanan di baris (atau tahan label >0.45s untuk layar sentuh) membuka
// popup "Press any key". id = kunci keybind + storage (unik, tanpa spasi).
// ---------------------------------------------------------------------------
bool ToggleRow(const char *id, const char *label, bool *value, UiState &ui);
// fmt = format tampilan value box, contoh "%.1f" (juga dipakai snprintf).
bool SliderRow(const char *id, const char *label, float *value, float lo, float hi,
               const char *fmt, UiState &ui);

// Kontrol dasar
bool ToggleSwitch(const char *id, bool *value);
bool SearchBox(char *buf, int bufSize);
bool TabButton(const char *label, bool active);
bool SmallButton(const char *label);
void Badge(const char *text, const ImVec4 &bg);
void Watermark(const char *text);

// Toast dirender mulai dari `anchor` (di bawah header), lebar `width`.
void DrawToasts(UiState &ui, const ImVec2 &anchor, float width);

// Tombol keybind mandiri (untuk menu key di Settings): klik untuk mengubah.
// true bila keybind berubah.
bool KeybindButton(const char *id, UiState &ui);

// Nama key untuk ditampilkan; 0/invalid -> "NONE".
const char *KeyName(int imguiKey);

} // namespace Ui
