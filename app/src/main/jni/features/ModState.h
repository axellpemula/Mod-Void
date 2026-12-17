#pragma once

// State semua fitur mod. UI (langkah 5) hanya membaca/menulis field ini;
// lapisan config + hook (langkah 6) yang menerapkan ke game dan menyimpan
// ke /sdcard/Android/data/com.kiloo.subwaysurf/files/config.json.
//
// Komentar tiap field = simbol dump.cs yang dipakai (lihat Offsets.hpp).

struct ModState {
    // --- Player -------------------------------------------------------------
    bool  godmode      = false;  // CharacterStumble.AddInvincibilityOwner 0x1F86FDC
    bool  highJump     = false;  // CharacterMotorAbilities.JumpLimit (SafeInt)
    float jumpLimit    = 5.0f;   // nilainya, 1..20
    bool  flyMode      = false;  // NEED: tanpa API terbang di dump —
                                 // alternatif kerja: CharacterMotor.
                                 // set_ColliderEnable(false) = noclip motor
    float walkSpeed    = 0.0f;   // 0 = biarkan game;>0 paksa ForwardSpeedTarget
                                 // (tak ada simbol WalkSpeed di dump.cs)
    float jumpForce    = 1.0f;   // pengali CharacterMotorConfig.JumpHeight 0x4C
                                 // + AirJumpHeight 0x50 (tak ada JumpForcePower)

    // --- Vehicle / Hoverboard ----------------------------------------------
    bool  hoverboardLock  = false; // Power._powerDuration + ResetDuration loop
    float hoverboardSpeed = 0.0f;  // 0 = biarkan game;>0 paksa ForwardSpeedTarget
                                   // saat CharacterGraphicsController.HoverboardActive
    bool  restartRun      = false; // pulse: CoreRunnerManager.StartRun 0x255A50C

    // --- Economy ------------------------------------------------------------
    bool  unlimitedCoins  = false; // patch RemoveCurrency 0x3DF9D84 (type=Coins)
    bool  unlimitedKeys   = false; // patch RemoveCurrency 0x3DF9D84 (type=Keys)
    float scoreMultiplier = 1.0f;  // ScoreMultiplierManager._gameMultiplier 0x60
    int   addCoinsPulse   = 0;     // pulse: WalletModel.AddCurrency 0x3DF9C60
    int   addKeysPulse    = 0;     // pulse: konsumsi di hook langkah 6

    // --- World --------------------------------------------------------------
    bool  noObstacles = false;     // hide HurdleDefault._hurdleRoot 0x20
    float gameSpeed   = 1.0f;      // 0.1..5 — NEED: Time vs SubwayTime (verif langkah 6)

    // --- Visual -------------------------------------------------------------
    bool  hideHud = false;         // FindObjectsOfType(Canvas) -> SetActive
};

inline ModState g_Mod{};
