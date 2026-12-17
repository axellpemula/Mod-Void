// Economy — baris UI terikat ModState; hook langkah 6.
#include "features.h"

#include "ModState.h"
#include "../ui/UiState.h"
#include "../ui/widgets.h"

namespace Features {

bool DrawEconomy(Ui::UiState &ui, ModState &mod) {
    bool any = false;

    if (Ui::FilterMatch(ui.search, "Unlimited coins")) {
        any = true;
        if (Ui::ToggleRow("coins", "Unlimited coins", &mod.unlimitedCoins, ui))
            ui.configDirty = true;
    }

    if (Ui::FilterMatch(ui.search, "Unlimited keys")) {
        any = true;
        if (Ui::ToggleRow("keys", "Unlimited keys", &mod.unlimitedKeys, ui))
            ui.configDirty = true;
    }

    if (Ui::FilterMatch(ui.search, "Score multiplier")) {
        any = true;
        if (Ui::SliderRow("mult", "Score multiplier", &mod.scoreMultiplier,
                          1.0f, 100.0f, "%.0fx", ui))
            ui.configDirty = true;
    }

    if (Ui::FilterMatch(ui.search, "Add coins")) {
        any = true;
        // Pulse sekali-pakai; nilai +1000 / +10 dikonsumsi hook langkah 6
        // via WalletModel.AddCurrency(CurrencyType, int).
        float s = ImGui::GetStyle().FontScaleDpi;
        if (s <= 0.0f) s = 1.0f;
        if (Ui::SmallButton("Add 1000 coins")) mod.addCoinsPulse += 1;
        ImGui::SameLine(0, 6.0f * s);
        if (Ui::SmallButton("Add 10 keys")) mod.addKeysPulse += 1;
    }

    return any;
}

} // namespace Features
