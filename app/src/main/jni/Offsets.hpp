#pragma once

#include <cstdint>

// Semua RVA dari dump.cs Subway Surfers 3.73.0 (package com.kiloo.subwaysurf,
// arm64-v8a). Satu tempat saja; jangan sebar
// angka ini di file lain. Pakai via Offsets::Group_Nama, absolut =
// base(libil2cpp.so) + RVA (lihat Il2CppBridge::Addr<>).
//
// Konvensi: ClassName_MethodName. Komentar = deklarasi asli di dump.cs
// termasuk argumen default (native tetap menerima semua argumen).

namespace Offsets {

// ---------------------------------------------------------------------------
// UnityEngine.* (image: UnityEngine.CoreModule / dll terkait)
// ---------------------------------------------------------------------------
namespace Unity {
// Camera
constexpr uintptr_t Camera_get_main = 0x44C70C8;                    // static Camera Camera.get_main()
constexpr uintptr_t Camera_WorldToScreenPoint = 0x44C6814;          // Vector3 Camera.WorldToScreenPoint(Vector3 position)
constexpr uintptr_t Camera_get_fieldOfView = 0x44C3B40;             // float Camera.fieldOfView { get; }
constexpr uintptr_t Camera_set_fieldOfView = 0x44C3B7C;             // void Camera.fieldOfView { set; }

// RenderSettings (static)
constexpr uintptr_t RenderSettings_get_fog = 0x44D5034;             // static bool RenderSettings.fog { get; }
constexpr uintptr_t RenderSettings_set_fog = 0x44D505C;             // static void RenderSettings.fog { set; }
constexpr uintptr_t RenderSettings_get_ambientLight = 0x44D5690;    // static Color RenderSettings.ambientLight { get; }
constexpr uintptr_t RenderSettings_set_ambientLight = 0x44D5714;    // static void RenderSettings.ambientLight { set; }

// Application / Time (static)
constexpr uintptr_t Application_set_targetFrameRate = 0x44C1294;    // static void Application.targetFrameRate { set; }
constexpr uintptr_t Time_set_timeScale = 0x450CC10;                 // static void Time.timeScale { set; }
constexpr uintptr_t Time_get_timeScale = 0x450CBE8;                 // static float Time.timeScale { get; }

// Transform / Component / GameObject
constexpr uintptr_t Transform_get_position = 0x450F9C8;             // Vector3 Transform.position { get; }
constexpr uintptr_t Transform_set_position = 0x450FA68;             // void Transform.position { set; } (Vector3 by value, HFA 3 float)
constexpr uintptr_t Component_get_transform = 0x45023C0;            // Transform Component.transform { get; }
constexpr uintptr_t Component_get_gameObject = 0x45023FC;           // GameObject Component.gameObject { get; }
constexpr uintptr_t GameObject_Find = 0x4505AE8;                    // static GameObject GameObject.Find(string name)
constexpr uintptr_t GameObject_SetActive = 0x4505458;               // void GameObject.SetActive(bool value)
constexpr uintptr_t GameObject_get_activeSelf = 0x450549C;          // bool GameObject.activeSelf { get; }

// Object (static)
constexpr uintptr_t Object_FindObjectsOfType = 0x450A0E8;           // static Object[] Object.FindObjectsOfType(Type type)
constexpr uintptr_t Object_FindObjectOfType = 0x450A4CC;            // static Object Object.FindObjectOfType(Type type)

// Collider
constexpr uintptr_t CapsuleCollider_set_radius = 0x455E57C;         // void CapsuleCollider.radius { set; }
constexpr uintptr_t SphereCollider_set_radius = 0x455EC34;          // void SphereCollider.radius { set; }
constexpr uintptr_t CharacterController_set_radius = 0x455DD28;     // void CharacterController.radius { set; }
} // namespace Unity

// ---------------------------------------------------------------------------
// Assembly-CSharp (SYBO.Subway / game logic)
// ---------------------------------------------------------------------------
namespace Game {

// --- Player: CharacterStumble (kematian/stumble) ---
constexpr uintptr_t CharacterStumble_AddInvincibilityOwner = 0x1F86FDC;   // void CharacterStumble.AddInvincibilityOwner(object owner)
constexpr uintptr_t CharacterStumble_RemoveInvincibilityOwner = 0x1F87248; // void CharacterStumble.RemoveInvincibilityOwner(object owner)
constexpr uintptr_t CharacterStumble_Stumble = 0x1F87400;                  // void CharacterStumble.Stumble(StumbleGroup group, EntityType entityType)

// --- Player: CharacterMotor (gerak/lompat/tabrakan) ---
constexpr uintptr_t CharacterMotor_get_ForwardSpeedTarget = 0x1F4583C;    // float CharacterMotor.ForwardSpeedTarget { get; }
constexpr uintptr_t CharacterMotor_set_ForwardSpeedTarget = 0x1F4778C;    // void CharacterMotor.ForwardSpeedTarget { set; }
constexpr uintptr_t CharacterMotor_get_SpeedModifier = 0x1F47924;         // float CharacterMotor.SpeedModifier { get; }
constexpr uintptr_t CharacterMotor_get_Grounded = 0x1F477CC;              // bool CharacterMotor.Grounded { get; }
constexpr uintptr_t CharacterMotor_set_ColliderEnable = 0x1F3C3CC;        // void CharacterMotor.ColliderEnable { set; } (no clip bagian motor)
constexpr uintptr_t CharacterMotor_set_JumpDisallowed = 0x1F47864;         // void CharacterMotor.JumpDisallowed { set; }
constexpr uintptr_t CharacterMotor_set_AllowInput = 0x1F4751C;            // void CharacterMotor.AllowInput { set; }
constexpr uintptr_t CharacterMotor_set_IsActive = 0x1F47780;              // void CharacterMotor.IsActive { set; }
constexpr uintptr_t CharacterMotor_SwitchState = 0x1F479B4;               // void CharacterMotor.SwitchState(MotorStateKind state)

// --- Player: CharacterCollision ---
constexpr uintptr_t CharacterCollision_set_ColliderEnable = 0x1F44DA4;    // void CharacterCollision.ColliderEnable { set; }

// --- Player: CharacterMotorAbilities ---
constexpr uintptr_t CharacterMotorAbilities_get_JumpLimit = 0x1F49A80;    // int CharacterMotorAbilities.JumpLimit { get; }
constexpr uintptr_t CharacterMotorAbilities_set_SpeedMultiplier = 0x1F4CF04; // private void CharacterMotorAbilities.set_SpeedMultiplier(float)

// --- Player: CharacterInfo (akses komponen aktif) ---
constexpr uintptr_t CharacterInfo_get_Motor = 0x1F72638;                  // CharacterMotor CharacterInfo.Motor { get; }
constexpr uintptr_t CharacterInfo_get_Stumble = 0x1F72640;                // CharacterStumble CharacterInfo.Stumble { get; }
constexpr uintptr_t CharacterInfo_get_Graphics = 0x1F72648;               // CharacterGraphicsController CharacterInfo.Graphics { get; }
constexpr uintptr_t CharacterInfo_get_JumpMagnet = 0x1F72650;             // Magnetizer CharacterInfo.JumpMagnet { get; }
constexpr uintptr_t CharacterInfo_get_Power = 0x1F72628;                  // CharacterPower CharacterInfo.Power { get; }
constexpr uintptr_t CharacterInfo_PreRunSetup = 0x1F72678;                // void CharacterInfo.PreRunSetup()
constexpr uintptr_t CharacterInfo_PostRunSetup = 0x1F726A4;               // void CharacterInfo.PostRunSetup()

// --- Hoverboard / Power ---
constexpr uintptr_t CharacterPower_ActivateOrAddPower = 0x1F74CCC;        // Power CharacterPower.ActivateOrAddPower(PowerType powerType, int level = 0, int activatingCharacter = 0)
constexpr uintptr_t CharacterPower_ActivatePower = 0x1F7516C;             // bool CharacterPower.ActivatePower(PowerType powerType)
constexpr uintptr_t CharacterPower_AddPower = 0x1F74E04;                  // Power CharacterPower.AddPower(PowerConfig powerConfig, int level = 0, int activatingCharacter = 0)
constexpr uintptr_t Power_get_PowerType = 0x1F363A4;                      // PowerType Power.PowerType { get; }
constexpr uintptr_t Power_Activate = 0x1F34768;                           // void Power.Activate()
constexpr uintptr_t Power_UpdatePower = 0x1F3526C;                        // void Power.UpdatePower()
constexpr uintptr_t Power_AdjustDuration = 0x1F35594;                     // void Power.AdjustDuration(float duration)
constexpr uintptr_t Power_GetDuration = 0x1F355BC;                        // float Power.GetDuration()
constexpr uintptr_t Power_ResetDuration = 0x1F355C4;                      // void Power.ResetDuration()
constexpr uintptr_t CharacterGraphicsController_get_HoverboardActive = 0x1F6CECC; // bool CharacterGraphicsController.HoverboardActive { get; }

// --- Economy: WalletModel (ProfileData) ---
constexpr uintptr_t WalletModel_AddCurrency = 0x3DF985C;                  // void WalletModel.AddCurrency(CurrencyType type, int amount, RewardOrigin origin = 0, long expiration = 0)
constexpr uintptr_t WalletModel_GetCurrency = 0x3DF9CAC;                  // int WalletModel.GetCurrency(CurrencyType type)
constexpr uintptr_t WalletModel_SetCurrency = 0x3DFA2D4;                  // void WalletModel.SetCurrency(CurrencyType type, int value, long expirationValue = 0)
constexpr uintptr_t WalletModel_SetCurrencySilently = 0x3DFA1AC;          // void WalletModel.SetCurrencySilently(CurrencyType type, int value, long expirationValue = 0)
constexpr uintptr_t WalletModel_RemoveCurrency_typeAmount = 0x3DF9D84;    // void WalletModel.RemoveCurrency(CurrencyType type, int amount)
constexpr uintptr_t WalletModel_RemoveCurrency_typeAmountOrigin = 0x3DF9F2C; // void WalletModel.RemoveCurrency(CurrencyType type, int amount, RewardOrigin origin)

// --- Economy: unlock ---
constexpr uintptr_t CharactersManager_IsLocked = 0x23B60E8;              // bool CharactersManager.IsLocked(CharacterOutfitIdentifier characterOutfitId)
constexpr uintptr_t CharactersManager_IsAvailable = 0x23B6518;           // bool CharactersManager.IsAvailable(string characterId, string skinId)
constexpr uintptr_t CharactersManager_AddCharacter = 0x23B671C;          // void CharactersManager.AddCharacter(CharacterOutfitIdentifier characterOutfitId, RewardOrigin origin)
constexpr uintptr_t CharactersManager_GetAvailableCharacters = 0x23B5E98; // IReadOnlyList<AvailableCharacter> CharactersManager.GetAvailableCharacters()
constexpr uintptr_t CharactersManager_SelectCharacter = 0x23B64A4;       // void CharactersManager.SelectCharacter(string character, string outfit)
constexpr uintptr_t BoardsManager_IsAvailable = 0x2396040;               // bool BoardsManager.IsAvailable(string boardId, string upgrade)
constexpr uintptr_t BoardsManager_AddBoardOrUpgrade = 0x2396408;         // void BoardsManager.AddBoardOrUpgrade(BoardUpgradeIdentifier identifier, RewardOrigin origin = 0)
constexpr uintptr_t CollectionsManager_TryUnlockUpgrade = 0x23CCF64;     // private bool CollectionsManager.TryUnlockUpgrade(CollectionInstanceModel collectionInstance, int upgradeLevel)

// --- Economy: score multiplier ---
constexpr uintptr_t ScoreMultiplierManager_get_BaseMultiplierSum = 0x25A6D78;          // int ScoreMultiplierManager.BaseMultiplierSum { get; }
constexpr uintptr_t ScoreMultiplierManager_get_PermanentBaseMultiplier = 0x25A63C4;    // int ScoreMultiplierManager.PermanentBaseMultiplier { get; }
constexpr uintptr_t ScoreMultiplierManager_get_TemporaryBaseMultipliers = 0x25A6D24;   // int ScoreMultiplierManager.TemporaryBaseMultipliers { get; }
constexpr uintptr_t SafeInt_get_Value = 0x3EA9740;                        // int SafeInt.Value { get; }   (struct: _offset+0x0, _value+0x4)
constexpr uintptr_t SafeInt_set_Value = 0x3EAB2E0;                        // void SafeInt.Value { set; }

// --- Run session ---
constexpr uintptr_t RunSessionData_AddCoins = 0x1FBD97C;                 // void RunSessionData.AddCoins(int coins)
constexpr uintptr_t RunSessionData_AddKeys = 0x1FBD9A4;                  // void RunSessionData.AddKeys(int keys)
constexpr uintptr_t RunSessionData_SetHoverboardActive = 0x1FBDA34;      // void RunSessionData.SetHoverboardActive(bool active)

// --- World / restart ---
constexpr uintptr_t CoreRunnerManager_StartRun = 0x255A50C;              // void CoreRunnerManager.StartRun()

// --- Anchor: ManagerLocator ---
constexpr uintptr_t ManagerLocator_RegisterManager = 0x240B480;          // static void ManagerLocator.RegisterManager(IManager manager)
constexpr uintptr_t ManagerLocator_get_AreManagersReady = 0x240B428;     // static bool ManagerLocator.AreManagersReady { get; }

// --- Obstacle (alternatif: hide, bukan disable spawn) ---
// HurdleDefault punya Update() 0x1F32F7C; tidak dipakai langsung —
// fitur Disable Obstacle Spawn memakai FindObjectsOfType + field _hurdleRoot.
} // namespace Game

// ---------------------------------------------------------------------------
// SYBO.Subway.Core.ProfileData / manager profile
// ---------------------------------------------------------------------------
namespace Profile {
constexpr uintptr_t ProfileManager_AreManagersReady_alias = 0x240B428;  // sama dengan Game::ManagerLocator_get_AreManagersReady
} // namespace Profile

// ---------------------------------------------------------------------------
// Field offset (bukan RVA): layout objek per dump.cs, tulis langsung di
// instance + offset. Static field pakai il2cpp_field_static_set_value.
// ---------------------------------------------------------------------------
namespace Fields {
// CharacterMotor
constexpr uintptr_t CharacterMotor_config = 0xA8;           // private CharacterMotorConfig _config
constexpr uintptr_t CharacterMotor_Velocity = 0x1D4;        // public Vector3 Velocity (12 byte)
// CharacterMotorConfig (ScriptableObject, via _config)
constexpr uintptr_t CharacterMotorConfig_Gravity = 0x18;    // public float Gravity
constexpr uintptr_t CharacterMotorConfig_JumpHeight = 0x4C; // public float JumpHeight
constexpr uintptr_t CharacterMotorConfig_AirJumpHeight = 0x50; // public float AirJumpHeight
// CharacterMotorAbilities
constexpr uintptr_t CharacterMotorAbilities_MinSpeed = 0x70;      // private float <MinSpeed>k__BackingField
constexpr uintptr_t CharacterMotorAbilities_MaxSpeed = 0x74;     // private float <MaxSpeed>k__BackingField
constexpr uintptr_t CharacterMotorAbilities_SpeedMultiplier = 0x78; // private float <SpeedMultiplier>k__BackingField
constexpr uintptr_t CharacterMotorAbilities_Gravity = 0x7C;       // private float <Gravity>k__BackingField
constexpr uintptr_t CharacterMotorAbilities_jumpAbilities = 0x50; // private List<IJumpAbility> _jumpAbilities
// JumpAbilityInstance (runtime IJumpAbility)
constexpr uintptr_t JumpAbilityInstance_JumpLimit = 0x28;     // private int <JumpLimit>k__BackingField
constexpr uintptr_t JumpAbilityInstance_JumpLimitOn = 0x2C;   // private bool <JumpLimitOn>k__BackingField
// CharacterPower
constexpr uintptr_t CharacterPower_activePowers = 0x30;     // private List<Power> _activePowers
// Power
constexpr uintptr_t Power_elapsedTime = 0x38;               // private float _elapsedTime
constexpr uintptr_t Power_currentPowerDuration = 0x3C;      // private float _currentPowerDuration
// Magnetizer
constexpr uintptr_t Magnetizer_collider = 0x20;             // private Collider _collider
constexpr uintptr_t Magnetizer_speed = 0x30;                // private float _speed
// ScoreMultiplierManager
constexpr uintptr_t ScoreMultiplierManager_gameMultiplier = 0x60;  // private SafeInt _gameMultiplier (8 byte SafeInt)
// RunSessionData
constexpr uintptr_t RunSessionData_Coins = 0x58;            // public RunVariableGroup Coins
// Profile
constexpr uintptr_t ProfileManager_Current = 0x98;          // public ProfileModel Current
constexpr uintptr_t ProfileModel_Wallet = 0x18;             // public WalletModel Wallet
constexpr uintptr_t WalletModel_Currencies = 0x58;          // public Dictionary<CurrencyType, ExpirableValue<SafeInt>> Currencies
// HurdleDefault (alternatif hide obstacle)
constexpr uintptr_t HurdleDefault_hurdleRoot = 0x20;        // private GameObject _hurdleRoot
// SubwayTime (static field di static storage, bukan objek)
constexpr uintptr_t SubwayTime_timeScale = 0x14;            // public static float timeScale (TypeDefIndex 744) -> il2cpp_field_static_set_value
} // namespace Fields

// ---------------------------------------------------------------------------
// Konstanta enum dari dump.cs — jangan hardcode angka di tempat lain.
// ---------------------------------------------------------------------------
namespace Const {
// PowerType (TypeDefIndex 95)
constexpr int PowerType_DefaultBoard = 1;      // hoverboard
constexpr int PowerType_Jetpack = 101;
constexpr int PowerType_Magnet = 102;
constexpr int PowerType_DoubleScore = 104;
constexpr int PowerType_Shield = 303;
// CurrencyType (TypeDefIndex 16861)
constexpr int CurrencyType_Coins = 1;
constexpr int CurrencyType_Keys = 2;
constexpr int CurrencyType_Hoverboards = 3;
// RewardOrigin (TypeDefIndex 16910)
constexpr int RewardOrigin_FreeUnlock = 20;
// MotorStateKind (TypeDefIndex 234)
constexpr int MotorState_Death = 1;
constexpr int MotorState_Falling = 4;
constexpr int MotorState_Jumping = 7;
constexpr int MotorState_Running = 9;
} // namespace Const

} // namespace Offsets
