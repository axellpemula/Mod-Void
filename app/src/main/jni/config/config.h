#pragma once

// Lapisan konfigurasi (langkah 6): JSON datar di path spec — auto-load saat
// pertama dipanggil, autosave 1.5s setelah perubahan, dan konsumsi flag
// wantSave/wantLoad/wantReset dari footer menu. Semua di thread GL.

#include "features/ModState.h"
#include "ui/UiState.h"

namespace Config {

// Path sesuai spesifikasi proyek.
constexpr const char *kPath = "/sdcard/Android/data/com.kiloo.subwaysurf/files/config.json";

// Panggil tiap frame dari RenderUI sebelum Ui::DrawMenu.
void Tick(Ui::UiState &ui, ModState &mod);

} // namespace Config
