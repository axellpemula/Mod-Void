#include <jni.h>
#include <dlfcn.h>
#include <errno.h>
#include <float.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <deque>
#include <string>
#include <vector>

#include <android/keycodes.h>
#include <android/log.h>
#include <GLES3/gl3.h>

#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_opengl3.h"

#include "Includes/InputBridge.h"
#include "Includes/Macros.h"
#include "KittyMemory/KittyMemory.h"
#include "KittyMemory/MemoryPatch.h"
#include "Includes/Il2CppBridge.h"
#include "config/config.h"
#include "features/ModState.h"
#include "features/apply.h"
#include "ui/UiState.h"
#include "ui/menu.h"

namespace {

using namespace input_bridge;

pthread_mutex_t g_ContextMutex = PTHREAD_MUTEX_INITIALIZER;
jlong g_ActiveViewId = 0;
bool g_ContextCreated = false;
bool g_RendererInitialized = false;
bool g_TransparentOverlay = false;
bool g_TransparentSurface = false;
bool g_ClampWindowNextFrame = false;
int g_Width = 0;
int g_Height = 0;
float g_Scale = 2.0f;
double g_Time = 0.0;
char g_IniPath[512] = {0};

std::atomic<bool> g_StopHackThread(false);

// Sample UI state
bool g_ShowDemoWindow = false;
ImVec4 g_ClearColor = ImVec4(0.10f, 0.12f, 0.16f, 1.00f);

/*    
// Offset (RVA): 0xCB77D8 | Absolute: 0x737c1067d8
// Mangled:     _ZN12UserSettings21getSoftCurrencyAmountEv
UserSettings::getSoftCurrencyAmount();


bool IsSoftCurrencyAmount = false;
int setCustomAmount =9999;
int (*org_soft)(void *instance);
int softC(void *instance) {
    if (instance != NULL && IsSoftCurrencyAmount) {
        return setCustomAmount;
    }
    return org_soft(instance);
}
*/


void DestroyImGuiLocked() {
    input_bridge::ResetAll();

    if (g_RendererInitialized) {
        ImGui_ImplOpenGL3_Shutdown();
        g_RendererInitialized = false;
    }
    if (g_ContextCreated) {
        ImGui::DestroyContext();
        g_ContextCreated = false;
    }
    g_ActiveViewId = 0;
}

double GetMonotonicTimeSeconds() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}




void RenderUI() {
    // Toggle menu: keybind fisik saja (touch hanya untuk widget di dalam
    // menu — overlay tidak menangkap touch untuk buka/tutup).
    int menuKey = ImGuiKey_M;
    auto it = g_Ui.keybinds.find("menu");
    if (it != g_Ui.keybinds.end() && it->second != 0) menuKey = it->second;
    if (ImGui::IsKeyPressed((ImGuiKey)menuKey, false)) {
        g_Ui.open = !g_Ui.open;
    }

    // Auto-load sekali + autosave + konsumsi wantSave/wantLoad/wantReset.
    Config::Tick(g_Ui, g_Mod);

    // Menu utama (header/tab/search/konten/footer/toast/watermark).
    Ui::DrawMenu(g_Ui);

    if (g_ShowDemoWindow) {
        ImGui::ShowDemoWindow(&g_ShowDemoWindow);
    }
}


} // namespace

extern "C" {

JNIEXPORT void JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeInit(
        JNIEnv* env, jclass clazz, jlong viewId, jfloat density, jstring iniPath,
        jboolean transparentOverlay, jboolean transparentSurface) {
    (void)clazz;

    pthread_mutex_lock(&g_ContextMutex);

    if (g_ActiveViewId != 0 && g_ActiveViewId != viewId) {
        DestroyImGuiLocked();
    }
    g_ActiveViewId = viewId;
    g_TransparentOverlay = (transparentOverlay == JNI_TRUE);
    g_TransparentSurface = g_TransparentOverlay || (transparentSurface == JNI_TRUE);
    if (!g_TransparentOverlay) {
        g_StopHackThread.store(true);
    }

    if (!g_ContextCreated) {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_IsTouchScreen;

        if (iniPath != nullptr) {
            const char* raw_path = env->GetStringUTFChars(iniPath, nullptr);
            if (raw_path != nullptr) {
                strncpy(g_IniPath, raw_path, sizeof(g_IniPath) - 1);
                g_IniPath[sizeof(g_IniPath) - 1] = '\0';
                env->ReleaseStringUTFChars(iniPath, raw_path);
                io.IniFilename = g_IniPath;
            }
        }

        g_Scale = (density >= 1.0f) ? (float)density : 1.0f;

        ImGuiStyle& style = ImGui::GetStyle();
        ImGui::StyleColorsLight();
        style.WindowTitleAlign = ImVec2(0.5f, 0.5f);
        style.FrameRounding = 6.0f;
        style.GrabRounding = 6.0f;
        style.WindowRounding = 6.0f;
        style.TouchExtraPadding = ImVec2(4.0f, 4.0f);
        style.ScaleAllSizes(g_Scale);
        style.FontScaleDpi = g_Scale;

        g_ContextCreated = true;
    }

    if (g_RendererInitialized) {
        ImGui_ImplOpenGL3_Shutdown();
        g_RendererInitialized = false;
    }

    if (!ImGui_ImplOpenGL3_Init("#version 300 es")) {
        LOGE("ImGui_ImplOpenGL3_Init failed");
        pthread_mutex_unlock(&g_ContextMutex);
        return;
    }

    g_RendererInitialized = true;
    g_Time = 0.0;
    LOGI("ImGui initialized (GL ES 3.0, scale=%.2f, overlay=%d)", g_Scale, g_TransparentOverlay ? 1 : 0);
    pthread_mutex_unlock(&g_ContextMutex);
}

JNIEXPORT void JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeResize(
        JNIEnv* env, jclass clazz, jlong viewId, jint width, jint height) {
    (void)env;
    (void)clazz;
    pthread_mutex_lock(&g_ContextMutex);
    if (g_ActiveViewId != viewId) {
        pthread_mutex_unlock(&g_ContextMutex);
        return;
    }
    g_Width = (width > 0) ? (int)width : 1;
    g_Height = (height > 0) ? (int)height : 1;
    g_ClampWindowNextFrame = true;
    glViewport(0, 0, g_Width, g_Height);
    pthread_mutex_unlock(&g_ContextMutex);
}

JNIEXPORT jboolean JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeRender(JNIEnv* env, jclass clazz, jlong viewId) {
    (void)env;
    (void)clazz;

    pthread_mutex_lock(&g_ContextMutex);
    if (g_ActiveViewId != viewId || !g_ContextCreated || !g_RendererInitialized || g_Width <= 0 || g_Height <= 0) {
        pthread_mutex_unlock(&g_ContextMutex);
        return JNI_FALSE;
    }

    input_bridge::ApplyPendingTextInput();

    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2((float)g_Width, (float)g_Height);

    const double now = GetMonotonicTimeSeconds();
    io.DeltaTime = (g_Time > 0.0) ? (float)(now - g_Time) : (1.0f / 60.0f);
    if (io.DeltaTime <= 0.0f) {
        io.DeltaTime = 1.0f / 60.0f;
    }
    g_Time = now;

    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();

    RenderUI();
    input_bridge::UpdateTextInputSnapshot();

    ImGui::Render();
    input_bridge::UpdateHitRects();

    glViewport(0, 0, g_Width, g_Height);
    if (g_TransparentSurface) {
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    } else {
        glClearColor(g_ClearColor.x, g_ClearColor.y, g_ClearColor.z, g_ClearColor.w);
    }
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    jboolean wantInput = io.WantTextInput ? JNI_TRUE : JNI_FALSE;
    pthread_mutex_unlock(&g_ContextMutex);
    return wantInput;
}

JNIEXPORT void JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeShutdown(JNIEnv* env, jclass clazz, jlong viewId) {
    (void)env;
    (void)clazz;

    pthread_mutex_lock(&g_ContextMutex);
    if (g_ActiveViewId != viewId) {
        pthread_mutex_unlock(&g_ContextMutex);
        return;
    }
    g_StopHackThread.store(true);
    DestroyImGuiLocked();
    pthread_mutex_unlock(&g_ContextMutex);
}

JNIEXPORT jboolean JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeIsPointOnMenu(
        JNIEnv* env, jclass clazz, jfloat x, jfloat y) {
    (void)env;
    (void)clazz;
    return input_bridge::IsPointOnMenu(x, y) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeOnTouch(
        JNIEnv* env, jclass clazz, jlong viewId, jint action, jfloat x, jfloat y, jint toolType) {
    (void)env;
    (void)clazz;

    pthread_mutex_lock(&g_ContextMutex);
    if (g_ActiveViewId != viewId || !g_ContextCreated) {
        pthread_mutex_unlock(&g_ContextMutex);
        return;
    }

    ImGuiIO& io = ImGui::GetIO();
    input_bridge::OnTouch(io, (int)action, x, y, (int)toolType);
    pthread_mutex_unlock(&g_ContextMutex);
}

JNIEXPORT void JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeOnGenericMotion(
        JNIEnv* env, jclass clazz, jlong viewId, jint action, jfloat x, jfloat y,
        jfloat hScroll, jfloat vScroll, jint buttonState, jint toolType) {
    (void)env;
    (void)clazz;

    pthread_mutex_lock(&g_ContextMutex);
    if (g_ActiveViewId != viewId || !g_ContextCreated) {
        pthread_mutex_unlock(&g_ContextMutex);
        return;
    }

    ImGuiIO& io = ImGui::GetIO();
    input_bridge::OnGenericMotion(io, (int)action, x, y, hScroll, vScroll,
                                  (int)buttonState, (int)toolType);
    pthread_mutex_unlock(&g_ContextMutex);
}

JNIEXPORT void JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeOnKey(
        JNIEnv* env, jclass clazz, jlong viewId, jint keyCode, jboolean down, jint metaFlags) {
    (void)env;
    (void)clazz;

    pthread_mutex_lock(&g_ContextMutex);
    if (g_ActiveViewId != viewId || !g_ContextCreated) {
        pthread_mutex_unlock(&g_ContextMutex);
        return;
    }

    ImGuiIO& io = ImGui::GetIO();
    input_bridge::OnKey(io, (int)keyCode, down == JNI_TRUE, (int)metaFlags);
    pthread_mutex_unlock(&g_ContextMutex);
}

JNIEXPORT void JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeOnChar(
        JNIEnv* env, jclass clazz, jlong viewId, jint codePoint) {
    (void)env;
    (void)clazz;

    pthread_mutex_lock(&g_ContextMutex);
    if (g_ActiveViewId != viewId || !g_ContextCreated || codePoint <= 0) {
        pthread_mutex_unlock(&g_ContextMutex);
        return;
    }

    input_bridge::OnChar((unsigned int)codePoint);
    pthread_mutex_unlock(&g_ContextMutex);
}

JNIEXPORT jstring JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeGetInputText(JNIEnv* env, jclass clazz) {
    (void)clazz;
    std::string text = input_bridge::GetInputText();
    return env->NewStringUTF(text.c_str());
}

JNIEXPORT jint JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeGetInputCursor(JNIEnv* env, jclass clazz) {
    (void)env;
    (void)clazz;
    return (jint)input_bridge::GetInputCursor();
}

JNIEXPORT jint JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeGetInputFlags(JNIEnv* env, jclass clazz) {
    (void)env;
    (void)clazz;
    return (jint)input_bridge::GetInputFlags();
}

JNIEXPORT jlong JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeGetAckInputSeq(JNIEnv* env, jclass clazz) {
    (void)env;
    (void)clazz;
    return (jlong)input_bridge::GetAckInputSeq();
}

JNIEXPORT void JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeQueueTextEdit(
        JNIEnv* env, jclass clazz, jlong seq, jint delStart, jint delLen, jstring insertText) {
    (void)clazz;

    std::string inserted;
    if (insertText != nullptr) {
        const char* utf = env->GetStringUTFChars(insertText, nullptr);
        if (utf != nullptr) {
            inserted = utf;
            env->ReleaseStringUTFChars(insertText, utf);
        }
    }

    input_bridge::QueueTextEdit((uint64_t)seq, (int)delStart, (int)delLen, inserted);
}

JNIEXPORT void JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeSetInputSelection(
        JNIEnv* env, jclass clazz, jint selStart, jint selEnd) {
    (void)env;
    (void)clazz;
    input_bridge::SetInputSelection((int)selStart, (int)selEnd);
}

JNIEXPORT void JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeCommitInputText(JNIEnv* env, jclass clazz) {
    (void)env;
    (void)clazz;
    input_bridge::CommitInputText();
}

JNIEXPORT void JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeCancelInputText(JNIEnv* env, jclass clazz) {
    (void)env;
    (void)clazz;
    input_bridge::CancelInputText();
}

void* hack_thread(void*) {
#if defined(__aarch64__)
    CHookSetLogger([](const char* message, void*) {
        if (message != nullptr) {
            LOGI("CustomHook: %s", message);
        }
    }, nullptr);

    while (!g_StopHackThread.load() && !isLibraryLoaded("libil2cpp.so")) {
        sleep(1);
    }
    if (g_StopHackThread.load()) {
        return nullptr;
    }
    //Hooks & Patches here
    // Init bridge + capture manager + freeze hook; lalu loop penerapan fitur.
    if (Il2Cpp::Init()) {
        Il2Cpp::InstallManagerCapture();
        Features::InstallFreezeHooks();
        while (!g_StopHackThread.load()) {
            Features::ApplyTick();
            usleep(100 * 1000); // 100ms
        }
    } else {
        LOGE("Il2Cpp::Init gagal - fitur tidak aktif");
    }

    LOGI("arm64");
#endif
    return nullptr;
}

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved) {
    (void)vm;
    (void)reserved;

    pthread_t gameThread = 0;
    if (pthread_create(&gameThread, nullptr, hack_thread, nullptr) == 0) {
        pthread_detach(gameThread);
    }

    return JNI_VERSION_1_6;
}

} // extern "C"
