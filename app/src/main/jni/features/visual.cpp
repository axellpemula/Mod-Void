// Visual — baris UI terikat ModState; hook langkah 6.
#include "features.h"

#include "ModState.h"
#include "../ui/UiState.h"
#include "../ui/widgets.h"

namespace Features {

bool DrawVisual(Ui::UiState &ui, ModState &mod) {
    bool any = false;

    if (Ui::FilterMatch(ui.search, "Hide HUD")) {
        any = true;
        // Tak ada kelas HUD di dump — canvas via FindObjectsOfType(Canvas).
        if (Ui::ToggleRow("hidehud", "Hide HUD", &mod.hideHud, ui))
            ui.configDirty = true;
    }

    if (Ui::FilterMatch(ui.search, "Watermark")) {
        any = true;
        // Field sama dengan baris Settings (id beda) — satu sumber kebenaran.
        if (Ui::ToggleRow("watermarkV", "Watermark", &ui.watermark, ui))
            ui.configDirty = true;
    }

    return any;
}

} // namespace Features
