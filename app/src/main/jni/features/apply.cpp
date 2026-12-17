// Penerapan fitur ke game — lihat apply.h. Semua simbol dari Offsets.hpp
// (dump.cs 3.73.0); field layout dari Fields:: (dump.cs juga).
#include "apply.h"

#include <cstring>
#include <mutex>
#include <time.h>
#include <vector>

#include "ModState.h"
#include "Includes/Il2CppBridge.h"
#include "Offsets.hpp"
#include "ui/UiState.h"

namespace Features {

using namespace Il2Cpp; // Addr<>, SafeCall, GetClass, api::...

namespace {

using Fn0 = void (*)(void *);            // instance, tanpa argumen
using GetObj = void *(*)(void *);
using GetBool = bool (*)(void *);
using GetFloat = float (*)(void *);
using GetInt = int (*)(void *);
using SetBool = void (*)(void *, bool);
using SetFloat = void (*)(void *, float);
using SetInt = void (*)(void *, int);

double NowSec() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

// ProfileManager.Current (0x98) -> ProfileModel.Wallet (0x18).
void *CurrentWallet() {
    void *pm = Il2Cpp::GetManager("ProfileManager");
    if (pm == nullptr) return nullptr;
    void *model = *reinterpret_cast<void **>(static_cast<char *>(pm) +
                                             Offsets::Fields::ProfileManager_Current);
    if (model == nullptr) return nullptr;
    return *reinterpret_cast<void **>(static_cast<char *>(model) +
                                      Offsets::Fields::ProfileModel_Wallet);
}

// ABI List<T> Il2CPP: _items @+0x10, _size @+0x14 (runtime, bukan dump).
void *ListItems(void *list) {
    if (list == nullptr) return nullptr;
    return *reinterpret_cast<void **>(static_cast<char *>(list) + 0x10);
}
int ListSize(void *list) {
    if (list == nullptr) return 0;
    int n = *reinterpret_cast<int *>(static_cast<char *>(list) + 0x14);
    return (n > 0) ? n : 0;
}
void *ListElem(void *list, int i) {
    void *items = ListItems(list);
    if (items == nullptr || i < 0) return nullptr;
    return *reinterpret_cast<void **>(static_cast<char *>(items) + 0x20 +
                                      static_cast<size_t>(i) * 8);
}

// ---------------------------------------------------------------------------
// Freeze RemoveCurrency — hook dipasang sekali; guard baca g_Mod (bool
// benign race). Asal: WalletModel.RemoveCurrency(CurrencyType, int[, origin]).
// ---------------------------------------------------------------------------
void (*s_OrigRemove2)(void *, int, int) = nullptr;
void (*s_OrigRemove3)(void *, int, int, int) = nullptr;

bool Freeze(int type) {
    return (type == Offsets::Const::CurrencyType_Coins && g_Mod.unlimitedCoins) ||
           (type == Offsets::Const::CurrencyType_Keys && g_Mod.unlimitedKeys);
}

void Hk_Remove2(void *wallet, int type, int amount) {
    if (Freeze(type)) return;
    if (s_OrigRemove2 != nullptr) s_OrigRemove2(wallet, type, amount);
}

void Hk_Remove3(void *wallet, int type, int amount, int origin) {
    if (Freeze(type)) return;
    if (s_OrigRemove3 != nullptr) s_OrigRemove3(wallet, type, amount, origin);
}

} // namespace

void InstallFreezeHooks() {
    static std::once_flag once;
    std::call_once(once, [] {
        uintptr_t base = Il2Cpp::Base();
        if (base == 0) return;
        int r1 = hook(reinterpret_cast<void *>(base + Offsets::Game::WalletModel_RemoveCurrency_typeAmount),
                      reinterpret_cast<void *>(&Hk_Remove2),
                      reinterpret_cast<void **>(&s_OrigRemove2));
        int r2 = hook(reinterpret_cast<void *>(base + Offsets::Game::WalletModel_RemoveCurrency_typeAmountOrigin),
                      reinterpret_cast<void *>(&Hk_Remove3),
                      reinterpret_cast<void **>(&s_OrigRemove3));
        if (r1 != CHOOK_OK && r1 != CHOOK_ERR_ALREADY) LOGE("freeze hook RemoveCurrency(2): %d", r1);
        if (r2 != CHOOK_OK && r2 != CHOOK_ERR_ALREADY) LOGE("freeze hook RemoveCurrency(3): %d", r2);
        LOGI("InstallFreezeHooks done (%d, %d)", r1, r2);
    });
}

void ApplyTick() {
    if (!Il2Cpp::isInitialized.load(std::memory_order_acquire)) return;
    ModState &mod = g_Mod;
    Ui::UiState &ui = g_Ui;
    const double now = NowSec();

    // Refresh objek player tiap 500ms — CharacterInfo baru tiap run.
    static double nextRefresh = 0.0;
    static void *info = nullptr;
    static void *motor = nullptr;
    if (now >= nextRefresh) {
        nextRefresh = now + 0.5;
        info = Il2Cpp::FindObjectOfType("SYBO.Subway", "CharacterInfo");
        motor = nullptr;
        if (info != nullptr) {
            motor = SafeCall(Addr<GetObj>(Offsets::Game::CharacterInfo_get_Motor), info);
        }
    }

    // --- God mode: AddInvincibilityOwner per stumble (re-run ganti objek) ---
    static void *s_GodOwner = nullptr;
    static void *s_Stumble = nullptr;
    static bool s_GodOn = false;
    if (mod.godmode && info != nullptr) {
        void *st = SafeCall(Addr<GetObj>(Offsets::Game::CharacterInfo_get_Stumble), info);
        if (st != nullptr && (!s_GodOn || st != s_Stumble)) {
            if (s_GodOwner == nullptr) {
                void *sysObj = Il2Cpp::GetClass("System", "Object");
                if (sysObj != nullptr) s_GodOwner = Il2Cpp::api::object_new(sysObj);
            }
            if (s_GodOwner != nullptr) {
                using AddFn = void (*)(void *, void *);
                SafeCall(Addr<AddFn>(Offsets::Game::CharacterStumble_AddInvincibilityOwner),
                         st, s_GodOwner);
                s_Stumble = st;
                s_GodOn = true;
            }
        }
    } else if (!mod.godmode && s_GodOn && s_Stumble != nullptr && s_GodOwner != nullptr) {
        using RemFn = void (*)(void *, void *);
        SafeCall(Addr<RemFn>(Offsets::Game::CharacterStumble_RemoveInvincibilityOwner),
                 s_Stumble, s_GodOwner);
        s_GodOn = false;
        s_Stumble = nullptr;
    }

    // --- Fly: motor tanpa tabrakan (tak ada API terbang di dump.cs) ---
    static bool s_FlyOn = false;
    if (mod.flyMode && motor != nullptr) {
        SafeCall(Addr<SetBool>(Offsets::Game::CharacterMotor_set_ColliderEnable),
                 motor, (bool)false);
        s_FlyOn = true;
    } else if (!mod.flyMode && s_FlyOn && motor != nullptr) {
        SafeCall(Addr<SetBool>(Offsets::Game::CharacterMotor_set_ColliderEnable),
                 motor, (bool)true);
        s_FlyOn = false;
    }

    // --- High jump: tulis JumpAbilityInstance (re-create tiap run -> tulis
    // ulang tiap 500ms; nilai asli disimpan sekali untuk restore) ---
    struct JumpCache {
        void *obj;
        int limit;
        bool on;
    };
    static JumpCache s_JumpCache[16];
    static int s_JumpCacheN = 0;
    static bool s_HighJumpOn = false;
    static double s_NextJump = 0.0;
    if (mod.highJump && info != nullptr && now >= s_NextJump) {
        s_NextJump = now + 0.5;
        void *ab = Il2Cpp::FindObjectOfType("SYBO.RunnerCore.Character",
                                            "CharacterMotorAbilities");
        if (ab != nullptr) {
            void *list = *reinterpret_cast<void **>(
                static_cast<char *>(ab) + Offsets::Fields::CharacterMotorAbilities_jumpAbilities);
            const int size = ListSize(list);
            for (int i = 0; i < size && i < 32; ++i) {
                void *elem = ListElem(list, i);
                if (elem == nullptr) continue;
                void *klass = Il2Cpp::api::object_get_class(elem);
                const char *kn = (klass != nullptr) ? Il2Cpp::api::class_get_name(klass) : nullptr;
                if (kn == nullptr || std::strcmp(kn, "JumpAbilityInstance") != 0) continue;
                bool cached = false;
                for (int c = 0; c < s_JumpCacheN; ++c) {
                    if (s_JumpCache[c].obj == elem) { cached = true; break; }
                }
                if (!cached && s_JumpCacheN < 16) {
                    s_JumpCache[s_JumpCacheN].obj = elem;
                    s_JumpCache[s_JumpCacheN].limit =
                        *reinterpret_cast<int *>(static_cast<char *>(elem) +
                                                Offsets::Fields::JumpAbilityInstance_JumpLimit);
                    s_JumpCache[s_JumpCacheN].on =
                        *reinterpret_cast<bool *>(static_cast<char *>(elem) +
                                                 Offsets::Fields::JumpAbilityInstance_JumpLimitOn);
                    ++s_JumpCacheN;
                }
                *reinterpret_cast<int *>(static_cast<char *>(elem) +
                                        Offsets::Fields::JumpAbilityInstance_JumpLimit) =
                    (int)mod.jumpLimit;
                *reinterpret_cast<bool *>(static_cast<char *>(elem) +
                                         Offsets::Fields::JumpAbilityInstance_JumpLimitOn) = true;
            }
            s_HighJumpOn = true;
        }
    } else if (!mod.highJump && s_HighJumpOn) {
        for (int c = 0; c < s_JumpCacheN; ++c) {
            if (s_JumpCache[c].obj == nullptr) continue;
            *reinterpret_cast<int *>(static_cast<char *>(s_JumpCache[c].obj) +
                                    Offsets::Fields::JumpAbilityInstance_JumpLimit) =
                s_JumpCache[c].limit;
            *reinterpret_cast<bool *>(static_cast<char *>(s_JumpCache[c].obj) +
                                     Offsets::Fields::JumpAbilityInstance_JumpLimitOn) =
                s_JumpCache[c].on;
        }
        s_JumpCacheN = 0;
        s_HighJumpOn = false;
    }

    if (motor != nullptr) {
        // --- Speed: satu setter ForwardSpeedTarget untuk walk + hoverboard
        // (tak ada simbol WalkSpeed; keadaan hoverboard saling eksklusif) ---
        bool hbActive = false;
        if (info != nullptr) {
            void *gfx = SafeCall(Addr<GetObj>(Offsets::Game::CharacterInfo_get_Graphics), info);
            if (gfx != nullptr) {
                hbActive = SafeCall(Addr<GetBool>(Offsets::Game::CharacterGraphicsController_get_HoverboardActive),
                                    gfx);
            }
        }
        const bool wantHb = hbActive && mod.hoverboardSpeed > 0.0f;
        const bool wantWalk = !hbActive && mod.walkSpeed > 0.0f;
        static bool s_SpeedApplied = false;
        static float s_OrigSpeed = 0.0f;
        if (wantHb || wantWalk) {
            if (!s_SpeedApplied) {
                float cur = SafeCall(Addr<GetFloat>(Offsets::Game::CharacterMotor_get_ForwardSpeedTarget),
                                     motor);
                if (cur > 0.1f) s_OrigSpeed = cur;
                s_SpeedApplied = true;
            }
            float target = wantHb ? mod.hoverboardSpeed : mod.walkSpeed;
            SafeCall(Addr<SetFloat>(Offsets::Game::CharacterMotor_set_ForwardSpeedTarget),
                     motor, target);
        } else if (s_SpeedApplied) {
            // Kembalikan nilai yang terbaca saat fitur dinyalakan; bila game
            // sudah menulis ulang sendiri, restore ini tidak berefek.
            if (s_OrigSpeed > 0.1f) {
                SafeCall(Addr<SetFloat>(Offsets::Game::CharacterMotor_set_ForwardSpeedTarget),
                         motor, s_OrigSpeed);
            }
            s_SpeedApplied = false;
        }

        // --- Jump force: pengali CharacterMotorConfig.JumpHeight/AirJumpHeight
        // (tak ada simbol JumpForcePower; config bisa berganti antar-run) ---
        void *cfg = *reinterpret_cast<void **>(static_cast<char *>(motor) +
                                               Offsets::Fields::CharacterMotor_config);
        if (cfg != nullptr) {
            static void *s_Cfg = nullptr;
            static float s_OrigJump = 0.0f;
            static float s_OrigAir = 0.0f;
            if (cfg != s_Cfg) {
                s_OrigJump = *reinterpret_cast<float *>(
                    static_cast<char *>(cfg) + Offsets::Fields::CharacterMotorConfig_JumpHeight);
                s_OrigAir = *reinterpret_cast<float *>(
                    static_cast<char *>(cfg) + Offsets::Fields::CharacterMotorConfig_AirJumpHeight);
                s_Cfg = (s_OrigJump > 0.0f) ? cfg : nullptr;
            }
            if (s_Cfg != nullptr) {
                *reinterpret_cast<float *>(static_cast<char *>(cfg) +
                                           Offsets::Fields::CharacterMotorConfig_JumpHeight) =
                    s_OrigJump * mod.jumpForce;
                *reinterpret_cast<float *>(static_cast<char *>(cfg) +
                                           Offsets::Fields::CharacterMotorConfig_AirJumpHeight) =
                    s_OrigAir * mod.jumpForce;
            }
        }
    }

    // --- Infinite hoverboard: ResetDuration per power DefaultBoard (1) ---
    static double s_NextHb = 0.0;
    if (mod.hoverboardLock && info != nullptr && now >= s_NextHb) {
        s_NextHb = now + 0.25;
        void *power = SafeCall(Addr<GetObj>(Offsets::Game::CharacterInfo_get_Power), info);
        void *list = (power != nullptr)
                         ? *reinterpret_cast<void **>(static_cast<char *>(power) +
                                                      Offsets::Fields::CharacterPower_activePowers)
                         : nullptr;
        const int size = ListSize(list);
        for (int i = 0; i < size && i < 16; ++i) {
            void *elem = ListElem(list, i);
            if (elem == nullptr) continue;
            int pt = SafeCall(Addr<GetInt>(Offsets::Game::Power_get_PowerType), elem);
            if (pt == Offsets::Const::PowerType_DefaultBoard) {
                SafeCall(Addr<Fn0>(Offsets::Game::Power_ResetDuration), elem);
            }
        }
    }

    // --- Score multiplier: SafeInt._gameMultiplier (0x60) via setter ---
    static int s_LastMult = -1;
    const int wantMult = (int)mod.scoreMultiplier;
    if (wantMult != s_LastMult) {
        void *mgr = Il2Cpp::GetManager("ScoreMultiplierManager");
        if (mgr != nullptr) {
            void *safeInt = static_cast<void *>(
                static_cast<char *>(mgr) + Offsets::Fields::ScoreMultiplierManager_gameMultiplier);
            SafeCall(Addr<SetInt>(Offsets::Game::SafeInt_set_Value), safeInt, wantMult);
            s_LastMult = wantMult;
        }
    }

    // --- Pulse add coins/keys: konsumsi hanya bila wallet siap (retry) ---
    if (mod.addCoinsPulse > 0 || mod.addKeysPulse > 0) {
        void *wallet = CurrentWallet();
        if (wallet != nullptr) {
            using AddCur = void (*)(void *, int, int, int, long long);
            int nCoins = mod.addCoinsPulse;
            int nKeys = mod.addKeysPulse;
            for (int i = 0; i < nCoins && i < 50; ++i) {
                SafeCall(Addr<AddCur>(Offsets::Game::WalletModel_AddCurrency), wallet,
                         Offsets::Const::CurrencyType_Coins, 1000, 0, 0LL);
            }
            for (int i = 0; i < nKeys && i < 50; ++i) {
                SafeCall(Addr<AddCur>(Offsets::Game::WalletModel_AddCurrency), wallet,
                         Offsets::Const::CurrencyType_Keys, 10, 0, 0LL);
            }
            mod.addCoinsPulse = 0;
            mod.addKeysPulse = 0;
            if (nCoins > 0) ui.toastRequest.store(2);
            if (nKeys > 0) ui.toastRequest.store(3);
        }
    }

    // --- Restart run: CoreRunnerManager.StartRun() ---
    if (mod.restartRun) {
        void *cr = Il2Cpp::GetManager("CoreRunnerManager");
        if (cr != nullptr) {
            mod.restartRun = false;
            SafeCall(Addr<Fn0>(Offsets::Game::CoreRunnerManager_StartRun), cr);
            ui.toastRequest.store(1);
        }
    }

    // --- No obstacles: sembunyikan _hurdleRoot (HurdleDefault di-scan ulang
    // tiap 500ms; objek yang sudah disembunyikan di-cache untuk restore) ---
    static double s_NextWorld = 0.0;
    static bool s_ObstOn = false;
    static std::vector<void *> s_Hidden;
    if (mod.noObstacles) {
        if (now >= s_NextWorld) {
            s_NextWorld = now + 0.5;
            void *arr = Il2Cpp::FindObjectsOfType("SYBO", "HurdleDefault");
            for (int i = 0; i < Il2Cpp::ArrayLen(arr); ++i) {
                void *h = Il2Cpp::ArrayGet(arr, i);
                if (h == nullptr) continue;
                void *root = *reinterpret_cast<void **>(static_cast<char *>(h) +
                                                        Offsets::Fields::HurdleDefault_hurdleRoot);
                if (root == nullptr) continue;
                bool known = false;
                for (void *p : s_Hidden) {
                    if (p == root) { known = true; break; }
                }
                if (!known) {
                    SafeCall(Addr<SetBool>(Offsets::Unity::GameObject_SetActive), root, (bool)false);
                    s_Hidden.push_back(root);
                }
            }
            s_ObstOn = true;
        }
    } else if (s_ObstOn) {
        for (void *root : s_Hidden) {
            SafeCall(Addr<SetBool>(Offsets::Unity::GameObject_SetActive), root, (bool)true);
        }
        s_Hidden.clear();
        s_ObstOn = false;
    }

    // --- Hide HUD: Canvas -> gameObject SetActive(false), cache restore ---
    static double s_NextHud = 0.0;
    static bool s_HudOn = false;
    static std::vector<void *> s_HudHidden;
    if (mod.hideHud) {
        if (now >= s_NextHud) {
            s_NextHud = now + 0.5;
            void *arr = Il2Cpp::FindObjectsOfType("UnityEngine", "Canvas");
            for (int i = 0; i < Il2Cpp::ArrayLen(arr); ++i) {
                void *cv = Il2Cpp::ArrayGet(arr, i);
                if (cv == nullptr) continue;
                void *go = SafeCall(Addr<GetObj>(Offsets::Unity::Component_get_gameObject), cv);
                if (go == nullptr) continue;
                bool known = false;
                for (void *p : s_HudHidden) {
                    if (p == go) { known = true; break; }
                }
                if (!known) {
                    SafeCall(Addr<SetBool>(Offsets::Unity::GameObject_SetActive), go, (bool)false);
                    s_HudHidden.push_back(go);
                }
            }
            s_HudOn = true;
        }
    } else if (s_HudOn) {
        for (void *go : s_HudHidden) {
            SafeCall(Addr<SetBool>(Offsets::Unity::GameObject_SetActive), go, (bool)true);
        }
        s_HudHidden.clear();
        s_HudOn = false;
    }

    // --- Game speed: Time.timeScale + SubwayTime.timeScale (keduanya; mana
    // yang dibaca game diverifikasi di runtime — keduanya aman ditulis).
    // Saat pause (timeScale==0) tidak ditulis supaya pause game tidak dilawan. ---
    static bool s_TimeApplied = false;
    using SetF0 = void (*)(float);
    using GetF0 = float (*)();
    if (mod.gameSpeed != 1.0f) {
        float ts = SafeCall(Addr<GetF0>(Offsets::Unity::Time_get_timeScale));
        if (ts != 0.0f) {
            float v = (float)mod.gameSpeed;
            SafeCall(Addr<SetF0>(Offsets::Unity::Time_set_timeScale), v);
            Il2Cpp::SetStaticField("SYBO.Subway", "SubwayTime", "timeScale", &v);
            s_TimeApplied = true;
        }
    } else if (s_TimeApplied) {
        float one = 1.0f;
        SafeCall(Addr<SetF0>(Offsets::Unity::Time_set_timeScale), one);
        Il2Cpp::SetStaticField("SYBO.Subway", "SubwayTime", "timeScale", &one);
        s_TimeApplied = false;
    }
}

} // namespace Features
