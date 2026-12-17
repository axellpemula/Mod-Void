#pragma once

// Gambar konten tiap tab fitur. Mengembalikan true bila minimal satu baris
// digambar (dipakai menu untuk empty-state dan mode search lintas tab).
// Pencocokan per-baris: Ui::FilterMatch(ui, label) terhadap ui.search.

namespace Ui {
struct UiState;
} // namespace Ui

struct ModState;

namespace Features {

bool DrawPlayer(Ui::UiState &ui, ModState &mod);
bool DrawVehicle(Ui::UiState &ui, ModState &mod);
bool DrawEconomy(Ui::UiState &ui, ModState &mod);
bool DrawWorld(Ui::UiState &ui, ModState &mod);
bool DrawVisual(Ui::UiState &ui, ModState &mod);

} // namespace Features
