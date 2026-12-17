// Vehicle / Hoverboard — baris UI terikat ModState; hook langkah 6.
#include "features.h"

#include "ModState.h"
#include "../ui/UiState.h"
#include "../ui/widgets.h"

namespace Features {

bool DrawVehicle(Ui::UiState &ui, ModState &mod) {
    bool any = false;

    if (Ui::FilterMatch(ui.search, "Infinite hoverboard")) {
        any = true;
        // PowerType.DefaultBoard = 1 (tak ada member "Hoverboard" di dump).
        if (Ui::ToggleRow("hbLock", "Infinite hoverboard", &mod.hoverboardLock, ui))
            ui.configDirty = true;
    }

    if (Ui::FilterMatch(ui.search, "Hoverboard speed")) {
        any = true;
        // 0 = biarkan kecepatan game; hanya aktif saat hoverboard terpakai.
        if (Ui::SliderRow("hbSpeed", "Hoverboard speed (0=off)", &mod.hoverboardSpeed,
                          0.0f, 8.0f, "%.1f", ui))
            ui.configDirty = true;
    }

    if (Ui::FilterMatch(ui.search, "Restart run")) {
        any = true;
        // Pulse sekali-pakai; toast "Run restarted" dikirim saat dikonsumsi.
        if (Ui::SmallButton("Restart run")) mod.restartRun = true;
    }

    return any;
}

} // namespace Features
