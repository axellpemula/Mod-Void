#pragma once

// Jembatan IL2CPP yang aman untuk mod ini.
// Tiga penjamin sesuai spesifikasi:
//   1. guard isInitialized — Init() wajib sukses dulu (libil2cpp sudah termuat
//      dan API il2cpp ter-resolve) sebelum ada panggilan apa pun;
//   2. SafeCall — tolak fn == nullptr, tolak argumen pointer pertama (this /
//      string / objek) == nullptr, kembalikan nilai default saat gagal;
//   3. semua alamat = base libil2cpp.so + RVA dari Offsets.hpp; base 0
//      menghasilkan nullptr, bukan alamat liar.
//
// Pemakaian:
//   if (!Il2Cpp::Init()) return;                  // sekali di hack_thread
//   using Fn = void (*)(void*, int);
//   Il2Cpp::SafeCall(Il2Cpp::Addr<Fn>(Offsets::Game::X_Y), instance, 1);

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <utility>

#include "Macros.h" // obfuscate.h + Utils.h (Logger, KittyMemory) + hook()
#include "Offsets.hpp"

namespace Il2Cpp {

// ---------------------------------------------------------------------------
// API il2cpp — hanya simbol yang benar-benar dipakai proyek ini.
// ---------------------------------------------------------------------------
namespace api {
inline void *(*domain_get)() = nullptr;
inline void **(*domain_get_assemblies)(void *domain, size_t *count) = nullptr;
inline void *(*assembly_get_image)(void *assembly) = nullptr;
inline void *(*class_from_name)(void *image, const char *nameSpace, const char *name) = nullptr;
inline void *(*class_get_method_from_name)(void *klass, const char *name, int argsCount) = nullptr;
inline void *(*object_new)(void *klass) = nullptr;
inline void *(*class_get_type)(void *klass) = nullptr;
inline void *(*type_get_object)(void *type) = nullptr;
inline void *(*class_get_field_from_name)(void *klass, const char *name) = nullptr;
inline void (*field_static_set_value)(void *field, void *value) = nullptr;
inline void *(*object_get_class)(void *object) = nullptr;
inline const char *(*class_get_name)(void *klass) = nullptr;
inline void *(*string_new)(const char *str) = nullptr;
} // namespace api

inline std::atomic<bool> isInitialized{false};

// ---------------------------------------------------------------------------
// base + cache alamat
// ---------------------------------------------------------------------------
inline uintptr_t Base() {
    static std::atomic<uintptr_t> cached{0};
    uintptr_t base = cached.load(std::memory_order_relaxed);
    if (base == 0) {
        base = (uintptr_t)KittyMemory::getAbsoluteAddress("libil2cpp.so", 0);
        if (base != 0) cached.store(base, std::memory_order_relaxed);
    }
    return base;
}

// base 0 -> nullptr -> SafeCall menolak. Jangan pernah memanggil fungsi
// hasil Addr sebelum Init() sukses.
template <class Fn>
inline Fn Addr(uintptr_t rva) {
    uintptr_t base = Base();
    if (base == 0 || rva == 0) return nullptr;
    // Guard: rva di luar .text build ini (dump beda sumber) -> nullptr,
    // SafeCall menolak dan fitur dilewati tanpa crash.
    if (!ExecutableTarget(reinterpret_cast<const void *>(base + rva)))
        return nullptr;
    return reinterpret_cast<Fn>(base + rva);
}

// ---------------------------------------------------------------------------
// SafeCall
// ---------------------------------------------------------------------------
template <class R>
inline R DefaultResult() {
    if constexpr (std::is_void_v<R>) {
        return;
    } else {
        return R{};
    }
}

template <class R, class... Args>
inline R SafeCall(R (*fn)(Args...), Args... args) {
    if (!isInitialized.load(std::memory_order_acquire) || fn == nullptr) {
        return DefaultResult<R>();
    }
    if constexpr (sizeof...(Args) > 0) {
        using First = std::tuple_element_t<0, std::tuple<Args...>>;
        if constexpr (std::is_pointer_v<First>) {
            auto head = std::make_tuple(args...); // copy: jangan forward dua kali
            if (std::get<0>(head) == nullptr) {
                return DefaultResult<R>();
            }
        }
    }
    return fn(std::forward<Args>(args)...);
}

// ---------------------------------------------------------------------------
// Resolve API. Retry-able: dipanggil lagi bila libil2cpp belum termuat.
// ---------------------------------------------------------------------------
inline bool Init() {
    if (isInitialized.load(std::memory_order_acquire)) return true;

    static std::mutex initMutex;
    std::lock_guard<std::mutex> lock(initMutex);
    if (isInitialized.load(std::memory_order_relaxed)) return true;

    void *handle = dlopen("libil2cpp.so", RTLD_NOLOAD);
    if (handle == nullptr) return false;

#define IL2CPP_RESOLVE(field, symbol) \
    api::field = reinterpret_cast<decltype(api::field)>(dlsym(handle, symbol))
    IL2CPP_RESOLVE(domain_get, "il2cpp_domain_get");
    IL2CPP_RESOLVE(domain_get_assemblies, "il2cpp_domain_get_assemblies");
    IL2CPP_RESOLVE(assembly_get_image, "il2cpp_assembly_get_image");
    IL2CPP_RESOLVE(class_from_name, "il2cpp_class_from_name");
    IL2CPP_RESOLVE(class_get_method_from_name, "il2cpp_class_get_method_from_name");
    IL2CPP_RESOLVE(object_new, "il2cpp_object_new");
    IL2CPP_RESOLVE(class_get_type, "il2cpp_class_get_type");
    IL2CPP_RESOLVE(type_get_object, "il2cpp_type_get_object");
    IL2CPP_RESOLVE(class_get_field_from_name, "il2cpp_class_get_field_from_name");
    IL2CPP_RESOLVE(field_static_set_value, "il2cpp_field_static_set_value");
    IL2CPP_RESOLVE(object_get_class, "il2cpp_object_get_class");
    IL2CPP_RESOLVE(class_get_name, "il2cpp_class_get_name");
    IL2CPP_RESOLVE(string_new, "il2cpp_string_new");
#undef IL2CPP_RESOLVE
    dlclose(handle);

    const bool ok = api::domain_get && api::domain_get_assemblies && api::assembly_get_image &&
                    api::class_from_name && api::class_get_method_from_name && api::object_new &&
                    api::class_get_type && api::type_get_object && api::class_get_field_from_name &&
                    api::field_static_set_value && api::object_get_class && api::class_get_name &&
                    api::string_new;
    if (!ok) {
        LOGE("Il2Cpp::Init: simbol il2cpp gagal resolve");
        return false;
    }
    isInitialized.store(true, std::memory_order_release);
    LOGI("Il2Cpp::Init OK (base=0x%llX)", (unsigned long long)Base());
    return true;
}

// ---------------------------------------------------------------------------
// Resolusi kelas/metode dengan cache (nama dari dump.cs, tanpa mengarang).
// ---------------------------------------------------------------------------
inline void *GetClass(const char *nameSpace, const char *name) {
    if (!Init() || name == nullptr) return nullptr;
    static std::mutex cacheMutex;
    static std::unordered_map<std::string, void *> cache;
    const std::string key = std::string(nameSpace ? nameSpace : "") + "." + name;
    {
        std::lock_guard<std::mutex> lock(cacheMutex);
        auto it = cache.find(key);
        if (it != cache.end()) return it->second;
    }

    void *result = nullptr;
    size_t count = 0;
    void **assemblies = api::domain_get_assemblies(api::domain_get(), &count);
    for (size_t i = 0; assemblies != nullptr && i < count && result == nullptr; ++i) {
        void *image = api::assembly_get_image(assemblies[i]);
        if (image != nullptr) result = api::class_from_name(image, nameSpace ? nameSpace : "", name);
    }
    {
        std::lock_guard<std::mutex> lock(cacheMutex);
        cache[key] = result; // nullptr juga di-cache supaya tidak scan berulang
    }
    return result;
}

// MethodInfo.methodPointer ada di offset 0x0 layout Il2CppMethodInfo il2cpp.
inline void *GetMethodPtr(const char *nameSpace, const char *name, const char *method, int argc) {
    if (!Init()) return nullptr;
    static std::mutex cacheMutex;
    static std::unordered_map<std::string, void *> cache;
    const std::string key = std::string(nameSpace ? nameSpace : "") + "." + name + "::" + method +
                            "#" + std::to_string(argc);
    {
        std::lock_guard<std::mutex> lock(cacheMutex);
        auto it = cache.find(key);
        if (it != cache.end()) return it->second;
    }
    void *fn = nullptr;
    void *klass = GetClass(nameSpace, name);
    if (klass != nullptr && method != nullptr) {
        void *methodInfo = api::class_get_method_from_name(klass, method, argc);
        if (methodInfo != nullptr) fn = *reinterpret_cast<void **>(methodInfo);
    }
    {
        std::lock_guard<std::mutex> lock(cacheMutex);
        cache[key] = fn;
    }
    return fn;
}

// ---------------------------------------------------------------------------
// Static field (SubwayTime.timeScale dsb.) — static offset tidak dipakai
// langsung, serahkan ke runtime il2cpp.
// ---------------------------------------------------------------------------
inline bool SetStaticField(const char *nameSpace, const char *name, const char *field,
                           const void *value) {
    if (!Init() || value == nullptr) return false;
    void *klass = GetClass(nameSpace, name);
    if (klass == nullptr) return false;
    void *fieldInfo = api::class_get_field_from_name(klass, field);
    if (fieldInfo == nullptr) return false;
    api::field_static_set_value(fieldInfo, const_cast<void *>(value));
    return true;
}

// ---------------------------------------------------------------------------
// Pencarian instance
// ---------------------------------------------------------------------------
inline void *FindObjectOfType(const char *nameSpace, const char *name) {
    if (!Init()) return nullptr;
    void *klass = GetClass(nameSpace, name);
    if (klass == nullptr) return nullptr;
    void *typeObj = api::type_get_object(api::class_get_type(klass));
    if (typeObj == nullptr) return nullptr;
    using Fn = void *(*)(void *);
    return SafeCall(Addr<Fn>(Offsets::Unity::Object_FindObjectOfType), typeObj);
}

// Versi jamak: menghasilkan array objek Il2CPP (lihat ArrayLen/ArrayGet).
inline void *FindObjectsOfType(const char *nameSpace, const char *name) {
    if (!Init()) return nullptr;
    void *klass = GetClass(nameSpace, name);
    if (klass == nullptr) return nullptr;
    void *typeObj = api::type_get_object(api::class_get_type(klass));
    if (typeObj == nullptr) return nullptr;
    using Fn = void *(*)(void *);
    return SafeCall(Addr<Fn>(Offsets::Unity::Object_FindObjectsOfType), typeObj);
}

// ABI array Il2CPP (runtime, bukan simbol dump.cs): header objek 0x10,
// bounds 0x10, max_length 0x18, elemen pertama 0x20 (8 byte per referensi).
inline int ArrayLen(void *arr) {
    if (arr == nullptr) return 0;
    int n = *reinterpret_cast<int *>(reinterpret_cast<char *>(arr) + 0x18);
    return n > 0 ? n : 0;
}

inline void *ArrayGet(void *arr, int i) {
    if (arr == nullptr || i < 0 || i >= ArrayLen(arr)) return nullptr;
    return *reinterpret_cast<void **>(reinterpret_cast<char *>(arr) + 0x20 +
                                      static_cast<size_t>(i) * 8);
}

inline void *FindGameObject(const char *name) {
    if (!Init() || name == nullptr) return nullptr;
    void *str = api::string_new(name);
    if (str == nullptr) return nullptr;
    using Fn = void *(*)(void *);
    return SafeCall(Addr<Fn>(Offsets::Unity::GameObject_Find), str);
}

// ---------------------------------------------------------------------------
// Rekaman instance manager lewat hook ManagerLocator.RegisterManager.
// Dipasang sekali dari hack_thread setelah Init(); semua manager yang
// didaftarkan bootstrap (CoreRunnerManager, ProfileManager, ScoreMultiplierManager,
// CharactersManager, BoardsManager, ...) ikut terekam.
// ---------------------------------------------------------------------------
inline std::unordered_map<std::string, void *> &Managers() {
    static std::unordered_map<std::string, void *> managers;
    return managers;
}
inline std::mutex &ManagersMutex() {
    static std::mutex m;
    return m;
}

inline void (*g_OrigRegisterManager)(void *manager) = nullptr;

inline void Hk_RegisterManager(void *manager) {
    if (manager != nullptr && api::object_get_class != nullptr && api::class_get_name != nullptr) {
        void *klass = api::object_get_class(manager);
        const char *name = (klass != nullptr) ? api::class_get_name(klass) : nullptr;
        if (name != nullptr) {
            std::lock_guard<std::mutex> lock(ManagersMutex());
            Managers()[name] = manager;
        }
    }
    if (g_OrigRegisterManager != nullptr) g_OrigRegisterManager(manager);
}

inline void *GetManager(const char *className) {
    if (className == nullptr) return nullptr;
    std::lock_guard<std::mutex> lock(ManagersMutex());
    auto it = Managers().find(className);
    return (it != Managers().end()) ? it->second : nullptr;
}

inline bool InstallManagerCapture() {
    if (!Init()) return false;
    static std::once_flag once;
    static bool ok = false;
    std::call_once(once, [] {
        uintptr_t target = Base() + Offsets::Game::ManagerLocator_RegisterManager;
        int r = hook(reinterpret_cast<void *>(target),
                     reinterpret_cast<void *>(&Hk_RegisterManager),
                     reinterpret_cast<void **>(&g_OrigRegisterManager));
        ok = (r == CHOOK_OK || r == CHOOK_ERR_ALREADY);
        if (!ok) LOGE("InstallManagerCapture gagal: %d", r);
    });
    return ok;
}

} // namespace Il2Cpp
