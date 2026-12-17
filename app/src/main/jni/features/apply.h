#pragma once

// Penerapan ModState -> game (langkah 6). Berjalan di hack_thread (thread
// terpisah dari UI): hanya membaca field ModState + menulis toastRequest.
// Semua panggilan game lewat Il2Cpp::SafeCall (guard null) atau patch hook.

namespace Features {

// Sekali setelah Il2Cpp::Init(): hook WalletModel.RemoveCurrency (2 argumen
// dan 3 argumen) untuk freeze coin/keys sesuai g_Mod.
void InstallFreezeHooks();

// Dipanggil loop hack_thread ~100ms: godmode, fly, high jump, speed,
// jump force, hoverboard lock, multiplier, pulse add, restart, no obstacles,
// hide HUD, game speed.
void ApplyTick();

} // namespace Features
