#include <jni.h>
#include <dlfcn.h>
#include <errno.h>
#include <float.h>
#include <limits.h>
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

bool g_LicenseValid = false;
char g_LicenseInput[129] = {};
std::string g_LicenseMessage;
int g_LicenseAction = 0;
int g_SelectedPage = 0;
bool g_MenuOpen = true;
bool g_BubbleDragging = false;
ImVec2 g_BubblePos(-1.0f, -1.0f);
int64_t g_LicenseExpiryMs = 0;
double g_LicenseDeadline = 0;

ImVec4 g_ClearColor = ImVec4(0.15f, 0.17f, 0.18f, 1.00f);

// A full-width, touch-sized control. The native ImGui item owns interaction;
// the switch and row are drawn separately so state and disabled alpha remain clear.
bool ToggleRow(const char* label, bool* value) {
    ImGui::PushID(label);
    const float width = ImMax(1.0f, ImGui::GetContentRegionAvail().x);
    const float labelWidth = ImMax(1.0f, width - 54.0f * g_Scale);
    const ImVec2 labelSize = ImGui::CalcTextSize(label, nullptr, false, labelWidth);
    const float h = ImMax(34.0f * g_Scale, labelSize.y + 14.0f * g_Scale);
    ImVec2 pos = ImGui::GetCursorScreenPos();
    bool clicked = ImGui::InvisibleButton("##toggle", ImVec2(width, h), ImGuiButtonFlags_EnableNav);
    if (clicked) *value = !*value;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImU32 row = ImGui::GetColorU32(ImGui::IsItemHovered() ? ImVec4(0.31f, 0.34f, 0.35f, 1) : ImVec4(0.25f, 0.28f, 0.29f, 1));
    draw->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + h), row, 6.0f * g_Scale);
    const float trackW = 30.0f * g_Scale, trackH = 17.0f * g_Scale;
    const float right = pos.x + width - 9.0f * g_Scale;
    const float top = pos.y + (h - trackH) * 0.5f;
    draw->AddRectFilled(ImVec2(right - trackW, top), ImVec2(right, top + trackH),
                        ImGui::GetColorU32(*value ? ImVec4(0.36f, 0.69f, 0.57f, 1) : ImVec4(0.42f, 0.46f, 0.46f, 1)), trackH * 0.5f);
    const float knob = trackH * 0.35f;
    draw->AddCircleFilled(ImVec2(*value ? right - trackH * 0.5f : right - trackW + trackH * 0.5f,
                                  top + trackH * 0.5f), knob, ImGui::GetColorU32(ImVec4(1, 1, 1, 1)));
    const ImVec4 clip(pos.x + 9.0f * g_Scale, pos.y, right - trackW - 6.0f * g_Scale, pos.y + h);
    draw->AddText(ImGui::GetFont(), ImGui::GetFontSize(),
                  ImVec2(pos.x + 9.0f * g_Scale, pos.y + (h - labelSize.y) * 0.5f),
                  ImGui::GetColorU32(ImGuiCol_Text), label, nullptr, labelWidth, &clip);
    ImGui::PopID();
    return clicked;
}

// Navigation is deliberately drawn as a compact rail rather than a stack of
// open headers. Standard buttons preserve keyboard/controller navigation.
bool NavigationItem(const char* label, bool selected, float width) {
    ImGui::PushStyleColor(ImGuiCol_Button, selected ? ImVec4(0.26f, 0.38f, 0.35f, 1) : ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_Text, selected ? ImVec4(0.91f, 0.96f, 0.93f, 1) : ImVec4(0.73f, 0.78f, 0.77f, 1));
    ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.10f, 0.5f));
    bool clicked = ImGui::Button(label, ImVec2(width, 30.0f * g_Scale));
    if (selected) {
        ImVec2 p = ImGui::GetItemRectMin(), q = ImGui::GetItemRectMax();
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(p.x, p.y + 6.0f * g_Scale),
            ImVec2(p.x + 3.0f * g_Scale, q.y - 6.0f * g_Scale),
            ImGui::GetColorU32(ImVec4(0.54f, 0.78f, 0.66f, 1)), 2.0f * g_Scale);
    }
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(2);
    return clicked;
}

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




// Inspect only this process's mapping names; never dereference game memory.
// A name match does not authenticate the game or its binary.
int CheckLibraryMaps(FILE* maps) {
    if (!maps) return -1;
    char line[4096];
    while (fgets(line, sizeof(line), maps)) {
        int pathStart = 0;
        sscanf(line, "%*s %*s %*s %*s %*s %n", &pathStart);
        if (pathStart <= 0) continue;
        char* path = line + pathStart;
        path[strcspn(path, "\r\n")] = '\0';
        size_t length = strlen(path);
        const char suffix[] = " (deleted)";
        if (length >= sizeof(suffix) - 1 &&
            strcmp(path + length - (sizeof(suffix) - 1), suffix) == 0)
            path[length - (sizeof(suffix) - 1)] = '\0';
        const char* name = strrchr(path, '/');
        if (name && strcmp(name + 1, "libil2cpp.so") == 0) return 1;
    }
    return ferror(maps) ? -1 : 0;
}

int CurrentLibraryStatus() {
    static double lastCheck = -1.0;
    static int status = -1;
    const double now = GetMonotonicTimeSeconds();
    if (lastCheck < 0.0 || now < lastCheck || now - lastCheck >= 1.0) {
        FILE* maps = fopen("/proc/self/maps", "r");
        status = CheckLibraryMaps(maps);
        if (maps) fclose(maps);
        lastCheck = now;
    }
    return status;
}

// Compact, draggable launcher. The split-V emblem is drawn as vectors so it
// remains crisp at every density without loading an external image asset.
void RenderMenuBubble() {
    const float screenW = ImMax(1.0f, static_cast<float>(g_Width));
    const float screenH = ImMax(1.0f, static_cast<float>(g_Height));
    const float size = ImMax(1.0f, ImMin(52.0f * g_Scale, ImMin(screenW, screenH)));
    if (g_BubblePos.x < 0.0f || g_BubblePos.y < 0.0f)
        g_BubblePos = ImVec2(screenW - size - 12.0f * g_Scale, screenH * 0.4f);
    g_BubblePos.x = ImClamp(g_BubblePos.x, 0.0f, ImMax(0.0f, screenW - size));
    g_BubblePos.y = ImClamp(g_BubblePos.y, 0.0f, ImMax(0.0f, screenH - size));

    ImGui::SetNextWindowPos(g_BubblePos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(size, size), ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1, 1));
    ImGui::Begin("##void-bubble", nullptr, ImGuiWindowFlags_NoDecoration |
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                 ImGuiWindowFlags_NoBackground);
    ImVec2 p = ImGui::GetCursorScreenPos();
    bool clicked = ImGui::InvisibleButton("##open-menu", ImVec2(size, size), ImGuiButtonFlags_EnableNav);
    if (ImGui::IsItemActivated()) g_BubbleDragging = false;
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 4.0f * g_Scale)) {
        g_BubbleDragging = true;
        const ImVec2 delta = ImGui::GetIO().MouseDelta;
        g_BubblePos.x = ImClamp(g_BubblePos.x + delta.x, 0.0f, ImMax(0.0f, screenW - size));
        g_BubblePos.y = ImClamp(g_BubblePos.y + delta.y, 0.0f, ImMax(0.0f, screenH - size));
    }
    if (clicked && !g_BubbleDragging) g_MenuOpen = true;
    if (ImGui::IsItemDeactivated()) g_BubbleDragging = false;

    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 c(p.x + size * 0.5f, p.y + size * 0.5f);
    const float r = size * 0.46f;
    const ImU32 base = ImGui::GetColorU32(ImVec4(0.07f, 0.16f, 0.16f, 1.0f));
    const ImU32 edge = ImGui::GetColorU32(ImVec4(0.42f, 0.71f, 0.63f, 1.0f));
    const ImU32 mark = ImGui::GetColorU32(ImVec4(0.91f, 0.96f, 0.91f, 1.0f));
    draw->AddCircleFilled(c, r, base, 40);
    draw->AddCircle(c, r - size * 0.035f, edge, 40, ImMax(1.0f, size * 0.025f));
    // Two offset strokes form a V with a narrow break through its lower point.
    draw->AddQuadFilled(ImVec2(c.x - size * 0.25f, c.y - size * 0.20f),
                        ImVec2(c.x - size * 0.13f, c.y - size * 0.20f),
                        ImVec2(c.x + size * 0.025f, c.y + size * 0.16f),
                        ImVec2(c.x - size * 0.04f, c.y + size * 0.24f), mark);
    draw->AddQuadFilled(ImVec2(c.x + size * 0.15f, c.y - size * 0.20f),
                        ImVec2(c.x + size * 0.26f, c.y - size * 0.20f),
                        ImVec2(c.x + size * 0.025f, c.y + size * 0.24f),
                        ImVec2(c.x - size * 0.025f, c.y + size * 0.13f), edge);
    ImGui::End();
    ImGui::PopStyleVar(3);
}

void RenderUI() {
    ImGuiIO& io = ImGui::GetIO();
    if (!g_MenuOpen) {
        RenderMenuBubble();
        return;
    }

    float maxWinW = (g_Width > 0) ? ImMax(160.0f, (float)g_Width - 32.0f) : 320.0f * g_Scale;
    float maxWinH = (g_Height > 0) ? ImMax(140.0f, (float)g_Height - 48.0f) : 260.0f * g_Scale;
    ImVec2 defaultPos(16.0f * g_Scale, 32.0f * g_Scale);
    if (g_Width > 0 && defaultPos.x > (float)g_Width - 160.0f) {
        defaultPos.x = 16.0f;
    }
    if (g_Height > 0 && defaultPos.y > (float)g_Height - 140.0f) {
        defaultPos.y = 24.0f;
    }
    ImGui::SetNextWindowPos(defaultPos, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(
            ImVec2(ImMin(380.0f * g_Scale, maxWinW), ImMin(420.0f * g_Scale, maxWinH)),
            ImGuiCond_FirstUseEver);

    // Ignore an old saved collapsed title bar; the close button now uses the bubble.
    ImGui::SetNextWindowCollapsed(false, ImGuiCond_Always);
    ImGui::Begin("Void Mod", &g_MenuOpen, ImGuiWindowFlags_NoCollapse);
    if (!g_MenuOpen) {
        ImGui::End();
        RenderMenuBubble();
        return;
    }

    if (g_ClampWindowNextFrame && g_Width > 0 && g_Height > 0) {
        g_ClampWindowNextFrame = false;
        ImVec2 pos = ImGui::GetWindowPos();
        ImVec2 size = ImGui::GetWindowSize();
        float clampedW = ImMin(size.x, ImMax(160.0f, (float)g_Width - 16.0f));
        float clampedH = ImMin(size.y, ImMax(140.0f, (float)g_Height - 16.0f));
        if (clampedW != size.x || clampedH != size.y) {
            ImGui::SetWindowSize(ImVec2(clampedW, clampedH));
            size = ImVec2(clampedW, clampedH);
        }
        float minVisible = ImMin(48.0f * g_Scale, ImMin(size.x, size.y));
        float clampedX = ImClamp(pos.x, -size.x + minVisible, (float)g_Width - minVisible);
        float clampedY = ImClamp(pos.y, 0.0f, (float)g_Height - minVisible);
        if (clampedX != pos.x || clampedY != pos.y) {
            ImGui::SetWindowPos(ImVec2(clampedX, clampedY));
        }
    }

    if (!g_LicenseValid) {
        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.60f, 0.83f, 0.72f, 1.0f), "AKSES LISENSI");
        ImGui::TextWrapped("Masuk untuk membuka kontrol Void Mod.");
        ImGui::Spacing();
        ImGui::TextUnformatted("Masukan Key:");
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputText("##licensekey", g_LicenseInput, sizeof(g_LicenseInput),
                         ImGuiInputTextFlags_CharsUppercase | ImGuiInputTextFlags_Password);
        const float loginButtonWidth = ImMax(1.0f, (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f);
        if (ImGui::Button("Paste", ImVec2(loginButtonWidth, 32.0f * g_Scale))) g_LicenseAction = 1;
        ImGui::SameLine();
        if (ImGui::Button("Login", ImVec2(loginButtonWidth, 32.0f * g_Scale))) { g_LicenseAction = 2; g_LicenseMessage = "Memvalidasi..."; }
        if (!g_LicenseMessage.empty()) ImGui::TextWrapped("%s", g_LicenseMessage.c_str());
        ImGui::End();
        return;
    }
    ImGui::Text("FPS: %.1f", io.Framerate);
    if (g_LicenseExpiryMs == 0) ImGui::TextUnformatted("Exp: Lifetime");
    else {
        double left = std::max(0.0, g_LicenseDeadline - GetMonotonicTimeSeconds());
        if (left >= 86400.0) {
            time_t expiration = static_cast<time_t>(g_LicenseExpiryMs / 1000);
            struct tm local = {};
            localtime_r(&expiration, &local);
            ImGui::Text("Exp: %02d-%02d-%04d", local.tm_mday, local.tm_mon + 1, local.tm_year + 1900);
        } else {
            int seconds = static_cast<int>(left);
            ImGui::Text("Exp: %02d:%02d:%02d", seconds / 3600, (seconds / 60) % 60, seconds % 60);
        }
    }
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    static const char* const pages[] = {"Player", "Economy", "Power-ups", "Game Flow", "Misc"};
    static const char* const details[] = {"Kontrol pemain", "Koleksi dan item", "Kemampuan", "Alur permainan", "Pengaturan lainnya"};
    const float availableWidth = ImGui::GetContentRegionAvail().x;
    const bool compact = availableWidth < 265.0f * g_Scale;
    const float railWidth = 87.0f * g_Scale;
    if (compact) {
        const float gap = ImGui::GetStyle().ItemSpacing.x;
        const int columns = availableWidth < 235.0f * g_Scale ? 2 : 3;
        const float itemWidth = ImMax(1.0f, (availableWidth - (columns - 1) * gap) / columns);
        for (int i = 0; i < 5; ++i) {
            if (i % columns != 0) ImGui::SameLine();
            if (NavigationItem(pages[i], g_SelectedPage == i, itemWidth)) g_SelectedPage = i;
        }
        ImGui::Spacing();
    } else {
        ImGui::BeginChild("##navigation", ImVec2(railWidth, 0));
        for (int i = 0; i < 5; ++i)
            if (NavigationItem(pages[i], g_SelectedPage == i, -1.0f)) g_SelectedPage = i;
        ImGui::EndChild();
        ImGui::SameLine();
    }
    ImGui::PushID(g_SelectedPage); // Keep scroll positions separate for each page.
    ImGui::BeginChild("##page", ImVec2(0, 0));
    ImGui::TextColored(ImVec4(0.60f, 0.83f, 0.72f, 1.0f), "%s", pages[g_SelectedPage]);
    ImGui::TextDisabled("%s", details[g_SelectedPage]);
    ImGui::Spacing();
    if (g_SelectedPage == 4) {
        const int status = CurrentLibraryStatus();
        ImGui::TextUnformatted("Status game");
        if (status > 0) ImGui::TextWrapped("Library game terdeteksi pada proses ini.");
        else if (status == 0) ImGui::TextWrapped("Library game belum terdeteksi pada proses ini.");
        else ImGui::TextWrapped("Status library tidak dapat dibaca.");
        ImGui::TextDisabled("Identitas dan versi belum diverifikasi.");
    } else {
        ImGui::TextWrapped("Fitur FRAG belum tersedia.");
    }
    ImGui::EndChild();
    ImGui::PopID();
    ImGui::End();
}


} // namespace

extern "C" {

JNIEXPORT jint JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeLicenseAction(JNIEnv*, jclass, jlong viewId) {
    pthread_mutex_lock(&g_ContextMutex);
    int action = g_ActiveViewId == viewId ? g_LicenseAction : 0;
    if (action) g_LicenseAction = 0;
    pthread_mutex_unlock(&g_ContextMutex);
    return action;
}
JNIEXPORT jstring JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeLicenseKey(JNIEnv* env, jclass, jlong viewId) {
    pthread_mutex_lock(&g_ContextMutex);
    jstring key = env->NewStringUTF(g_ActiveViewId == viewId ? g_LicenseInput : "");
    pthread_mutex_unlock(&g_ContextMutex);
    return key;
}
JNIEXPORT void JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeLicensePaste(JNIEnv* env, jclass, jlong viewId, jstring text) {
    if (!text) return;
    const char* value = env->GetStringUTFChars(text, nullptr);
    if (!value) return;
    pthread_mutex_lock(&g_ContextMutex);
    if (g_ActiveViewId == viewId && !g_LicenseValid) {
        if (strlen(value) >= sizeof(g_LicenseInput)) g_LicenseMessage = "Key terlalu panjang";
        else snprintf(g_LicenseInput, sizeof(g_LicenseInput), "%s", value);
    }
    pthread_mutex_unlock(&g_ContextMutex);
    env->ReleaseStringUTFChars(text, value);
}
JNIEXPORT void JNICALL
Java_com_aide_imgui_ImGuiGLSurfaceView_nativeLicenseState(JNIEnv* env, jclass, jboolean valid,
                                                          jstring message, jlong expiry, jlong remaining) {
    const char* chars = message ? env->GetStringUTFChars(message, nullptr) : nullptr;
    pthread_mutex_lock(&g_ContextMutex);
    g_LicenseValid = valid == JNI_TRUE;
    g_LicenseMessage = chars ? chars : "";
    if (g_LicenseValid) {
        g_LicenseExpiryMs = expiry;
        g_LicenseDeadline = GetMonotonicTimeSeconds() + (double)remaining / 1000.0;
        memset(g_LicenseInput, 0, sizeof(g_LicenseInput));
    } else {
        g_LicenseExpiryMs = 0;
        g_LicenseDeadline = 0;
    }
    pthread_mutex_unlock(&g_ContextMutex);
    if (chars) env->ReleaseStringUTFChars(message, chars);
}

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
        ImGui::StyleColorsDark();
        style.WindowTitleAlign = ImVec2(0.5f, 0.5f);
        style.ScrollbarSize = 8.0f;
        style.WindowPadding = ImVec2(12.0f, 10.0f);
        style.ItemSpacing = ImVec2(6.0f, 6.0f);
        style.FramePadding = ImVec2(8.0f, 6.0f);
        // Soft charcoal surfaces with a muted sage accent, never pure black.
        style.Colors[ImGuiCol_Text] = ImVec4(0.94f, 0.95f, 0.93f, 1.0f);
        style.Colors[ImGuiCol_TextDisabled] = ImVec4(0.64f, 0.69f, 0.68f, 1.0f);
        style.Colors[ImGuiCol_WindowBg] = ImVec4(0.18f, 0.20f, 0.21f, 1.0f);
        style.Colors[ImGuiCol_ChildBg] = ImVec4(0.18f, 0.20f, 0.21f, 1.0f);
        style.Colors[ImGuiCol_PopupBg] = ImVec4(0.21f, 0.23f, 0.24f, 1.0f);
        style.Colors[ImGuiCol_Border] = ImVec4(0.36f, 0.40f, 0.40f, 0.65f);
        style.Colors[ImGuiCol_TitleBg] = ImVec4(0.22f, 0.26f, 0.26f, 1.0f);
        style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.25f, 0.30f, 0.29f, 1.0f);
        style.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.22f, 0.26f, 0.26f, 1.0f);
        style.Colors[ImGuiCol_FrameBg] = ImVec4(0.25f, 0.28f, 0.29f, 1.0f);
        style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.31f, 0.35f, 0.35f, 1.0f);
        style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.34f, 0.40f, 0.38f, 1.0f);
        style.Colors[ImGuiCol_Button] = ImVec4(0.31f, 0.37f, 0.35f, 1.0f);
        style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.39f, 0.47f, 0.44f, 1.0f);
        style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.44f, 0.55f, 0.49f, 1.0f);
        style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.54f, 0.78f, 0.66f, 1.0f);
        style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.68f, 0.87f, 0.74f, 1.0f);
        style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.18f, 0.20f, 0.21f, 0.0f);
        style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.40f, 0.45f, 0.44f, 1.0f);
        style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.52f, 0.59f, 0.56f, 1.0f);
        style.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.60f, 0.71f, 0.65f, 1.0f);
        style.Colors[ImGuiCol_Separator] = ImVec4(0.36f, 0.40f, 0.39f, 0.75f);
        style.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.34f, 0.56f, 0.47f, 0.70f);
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

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved) {
    (void)vm;
    (void)reserved;

    return JNI_VERSION_1_6;
}

} // extern "C"
