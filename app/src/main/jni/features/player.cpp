// Player — baris UI terikat ModState; penerapan lewat hook langkah 6.
#include "features.h"

#include "ModState.h"
#include "../ui/UiState.h"
#include "../ui/widgets.h"

namespace Features {

bool DrawPlayer(Ui::UiState &ui, ModState &mod) {
    bool any = false;

    if (Ui::FilterMatch(ui.search, "God mode")) {
        any = true;
        if (Ui::ToggleRow("godmode", "God mode", &mod.godmode, ui)) ui.configDirty = true;
    }

    if (Ui::FilterMatch(ui.search, "High jump")) {
        any = true;
        if (Ui::ToggleRow("highjump", "High jump", &mod.highJump, ui)) ui.configDirty = true;
        if (mod.highJump &&
            Ui::SliderRow("jumplimit", "Jump limit", &mod.jumpLimit, 1.0f, 20.0f,
                          "%.0f", ui))
            ui.configDirty = true;
    }

    if (Ui::FilterMatch(ui.search, "Fly")) {
        any = true;
        // NEED: dump.cs tidak punya mode terbang — diterapkan sebagai
        // nonaktifkan CharacterCollisions (noclip) di langkah 6.
        if (Ui::ToggleRow("flymode", "Fly", &mod.flyMode, ui)) ui.configDirty = true;
    }

    if (Ui::FilterMatch(ui.search, "Walk speed")) {
        any = true;
        // 0 = biarkan kecepatan game (tak ada simbol WalkSpeed di dump).
        if (Ui::SliderRow("walkspeed", "Walk speed (0=off)", &mod.walkSpeed, 0.0f, 20.0f,
                          "%.1f", ui))
            ui.configDirty = true;
    }

    if (Ui::FilterMatch(ui.search, "Jump force")) {
        any = true;
        // Pengali JumpHeight/AirJumpHeight (1 = default game).
        if (Ui::SliderRow("jumpforce", "Jump force (1=default)", &mod.jumpForce, 0.5f, 4.0f,
                          "%.2fx", ui))
            ui.configDirty = true;
    }

    return any;
}

} // namespace Features
