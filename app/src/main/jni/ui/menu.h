#pragma once

// Menu utama Void Mod: header, tab bar, search, konten tab, footer, toast,
// animasi buka-tutup. Semua state lewat UiState; tidak ada state game di sini.

#include "UiState.h"

namespace Ui {

// Gambar menu penuh. Panggil tiap frame setelah ImGui::NewFrame() dari
// RenderUI (native_imgui.cpp). false = menu tertutup penuh, tidak ada yang
// digambar frame itu.
bool DrawMenu(UiState &ui);

} // namespace Ui
