// World — baris UI terikat ModState; hook langkah 6.
#include "features.h"

#include "ModState.h"
#include "../ui/UiState.h"
#include "../ui/widgets.h"

namespace Features {

bool DrawWorld(Ui::UiState &ui, ModState &mod) {
    bool any = false;

    if (Ui::FilterMatch(ui.search, "No obstacles")) {
        any = true;
        // Sembunyikan akar hurdle (HurdleDefault._hurdleRoot) — tak ada
        // kelas "Obstacle"/"Spawner" di dump.
        if (Ui::ToggleRow("noobst", "No obstacles", &mod.noObstacles, ui))
            ui.configDirty = true;
    }

    if (Ui::FilterMatch(ui.search, "Game speed")) {
        any = true;
        // Spec "Fast forward". NEED: verifikasi field mana yang dibaca game
        // (Unity Time.timeScale vs SYBO SubwayTime.timeScale) di langkah 6.
        if (Ui::SliderRow("gspeed", "Game speed", &mod.gameSpeed, 0.1f, 5.0f,
                          "%.1fx", ui))
            ui.configDirty = true;
    }

    return any;
}

} // namespace Features
