"""FRAG foundation checks; these do not validate behavior on a device."""
import pathlib
import re
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]


class FoundationTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.native = (ROOT / 'app/src/main/jni/native_imgui.cpp').read_text(encoding='utf-8')
        cls.client = (ROOT / 'app/src/main/java/com/aide/imgui/LicenseClient.java').read_text(encoding='utf-8')

    def test_no_game_hooks_or_subway_controls(self):
        for forbidden in ('CHookFunction(', 'InstallValueHook(', 'MemoryPatch::create',
                          'PATCH_LIB(', 'HOOK_LIB(', 'getAbsoluteAddress(', 'hack_thread(',
                          'Jump No Limit', 'Free Purchase', 'SYBO.RunnerCore'):
            self.assertNotIn(forbidden, self.native)
        self.assertIn('Fitur FRAG belum tersedia.', self.native)

    def test_license_configuration_and_gate(self):
        self.assertIn('SLUG = "frag", VERSION = "1.0.0"', self.client)
        for value in ('"key"', '"tool_slug"', '"tool_version"', '"hardware_id"', '"nonce"',
                      'verifier.verify(signature)', 'new SecureRandom().nextBytes(random)',
                      'setInstanceFollowRedirects(false)'):
            self.assertIn(value, self.client)
        render = self.native[self.native.index('void RenderUI()'):]
        self.assertLess(render.index('if (!g_LicenseValid)'), render.index('static const char* const pages[]'))
        self.assertIn('android.permission.INTERNET', (ROOT / 'app/src/main/AndroidManifest.xml').read_text())

    def test_frag_dump_markers(self):
        text = (ROOT / 'dump.cs').read_text(encoding='utf-8')
        for marker in ('public class TargetLockingAbility : Ability', 'public class Weapon : MonoBehaviour',
                       'public class CheatsShortcuts : MonoBehaviour'):
            self.assertIn(marker, text)

    def test_ui_foundation(self):
        for value in ('style.WindowTitleAlign = ImVec2(0.5f, 0.5f);', 'style.ScrollbarSize = 8.0f;',
                      'ImGui::Begin("Void Mod", &g_MenuOpen, ImGuiWindowFlags_NoCollapse);',
                      'BeginChild("##navigation"', 'BeginChild("##page"', 'FPS: %.1f'):
            self.assertIn(value, self.native)
        for label in ('Player', 'Economy', 'Power-ups', 'Game Flow', 'Misc'):
            self.assertIn('"' + label + '"', self.native)

    def test_library_mapping_parser(self):
        start = self.native.index('int CheckLibraryMaps(FILE* maps)')
        end = self.native.index('\nint CurrentLibraryStatus()', start)
        parser = self.native[start:end]
        harness = r"""
#include <cstdio>
#include <cstring>
#include <cassert>
""" + parser + r"""
int check(const char* content) {
    FILE* f = tmpfile(); assert(f); fputs(content, f); rewind(f);
    int result = CheckLibraryMaps(f); fclose(f); return result;
}
int main() {
    assert(CheckLibraryMaps(nullptr) == -1);
    assert(check("1000-2000 r-xp 0000 00:01 42 /data/app/lib/arm64/libil2cpp.so\n") == 1);
    assert(check("1000-2000 r-xp 0000 00:01 42 /data/app/base.apk!/lib/arm64-v8a/libil2cpp.so\n") == 1);
    assert(check("1000-2000 r-xp 0000 00:01 42 /data/libil2cpp.so (deleted)\n") == 1);
    assert(check("1000-2000 r-xp 0000 00:01 42 /data/libil2cpp.so.backup\n") == 0);
    assert(check("1000-2000 r-xp 0000 00:01 42 /data/libil2cpp.so/other\n") == 0);
    assert(check("1000-2000 rw-p 0000 00:00 0 [heap]\ninvalid\n") == 0);
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            source = pathlib.Path(tmp) / 'maps.cpp'
            executable = pathlib.Path(tmp) / 'maps-test'
            source.write_text(harness, encoding='utf-8')
            subprocess.run(['g++', '-std=c++17', '-Wall', '-Wextra', str(source), '-o', str(executable)], check=True)
            subprocess.run([str(executable)], check=True)
        self.assertIn('fopen("/proc/self/maps", "r")', self.native)
        self.assertIn('Identitas dan versi belum diverifikasi.', self.native)
        self.assertLess(self.native.index('if (!g_LicenseValid)', self.native.index('void RenderUI()')),
                        self.native.index('CurrentLibraryStatus()', self.native.index('void RenderUI()')))

    def test_custom_widgets_headless(self):
        start = self.native.index('bool ToggleRow(')
        end = self.native.index('\n// Navigation is deliberately', start)
        toggle = self.native[start:end]
        start = self.native.index('bool NavigationItem(')
        end = self.native.index('\n\nvoid DestroyImGuiLocked()', start)
        navigation = self.native[start:end]
        start = self.native.index('void RenderMenuBubble()')
        end = self.native.index('\nvoid RenderUI()', start)
        bubble = self.native[start:end]
        harness = r"""
#include "imgui.h"
#include "imgui_internal.h"
#include <cassert>
float g_Scale = 1.0f;
int g_Width = 500, g_Height = 500;
bool g_MenuOpen = false, g_BubbleDragging = false;
ImVec2 g_BubblePos(-1.0f, -1.0f);
""" + toggle + '\n' + navigation + '\n' + bubble + r"""
int main() {
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(500, 500); io.DeltaTime = 1.0f/60.0f; io.IniFilename = nullptr;
    unsigned char* pixels; int w, h; io.Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);
    bool enabled = false, disabled = false, selected = false;
    ImVec2 togglePos, disabledPos, navigationPos;
    for (int frame = 0; frame < 13; ++frame) {
        if (frame == 1) io.AddMousePosEvent(togglePos.x, togglePos.y);
        if (frame == 2) io.AddMouseButtonEvent(0, true);
        if (frame == 3) io.AddMouseButtonEvent(0, false);
        if (frame == 5) io.AddMousePosEvent(disabledPos.x, disabledPos.y);
        if (frame == 6) io.AddMouseButtonEvent(0, true);
        if (frame == 7) io.AddMouseButtonEvent(0, false);
        if (frame == 9) io.AddMousePosEvent(navigationPos.x, navigationPos.y);
        if (frame == 10) io.AddMouseButtonEvent(0, true);
        if (frame == 11) io.AddMouseButtonEvent(0, false);
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(20,20)); ImGui::SetNextWindowSize(ImVec2(350,300));
        ImGui::Begin("test");
        ToggleRow("Jump No Limit", &enabled);
        if (!frame) { ImVec2 p=ImGui::GetItemRectMin(), q=ImGui::GetItemRectMax(); togglePos=ImVec2((p.x+q.x)/2,(p.y+q.y)/2); assert(q.y-p.y >= 34); }
        ImGui::BeginDisabled(); ToggleRow("Unavailable", &disabled); ImGui::EndDisabled();
        if (!frame) { ImVec2 p=ImGui::GetItemRectMin(), q=ImGui::GetItemRectMax(); disabledPos=ImVec2((p.x+q.x)/2,(p.y+q.y)/2); }
        if (NavigationItem("Economy", selected, 90)) selected = true;
        if (!frame) { ImVec2 p=ImGui::GetItemRectMin(), q=ImGui::GetItemRectMax(); navigationPos=ImVec2((p.x+q.x)/2,(p.y+q.y)/2); }
        ImGui::End(); ImGui::Render();
    }
    assert(enabled && !disabled && selected);
    ImGui::DestroyContext();

    ImGui::CreateContext();
    ImGuiIO& bubbleIo = ImGui::GetIO();
    bubbleIo.DisplaySize = ImVec2(500, 500); bubbleIo.DeltaTime = 1.0f/60.0f; bubbleIo.IniFilename = nullptr;
    bubbleIo.Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);
    ImVec2 point; float originalX = 0;
    for (int frame = 0; frame < 11; ++frame) {
        if (frame == 1) bubbleIo.AddMousePosEvent(point.x, point.y);
        if (frame == 2) bubbleIo.AddMouseButtonEvent(0, true);
        if (frame == 3) bubbleIo.AddMouseButtonEvent(0, false);
        if (frame == 4) { assert(g_MenuOpen); g_MenuOpen = false; originalX = g_BubblePos.x; }
        if (frame == 5) bubbleIo.AddMousePosEvent(point.x, point.y);
        if (frame == 6) bubbleIo.AddMouseButtonEvent(0, true);
        if (frame == 7) bubbleIo.AddMousePosEvent(point.x - 70, point.y + 30);
        if (frame == 8) bubbleIo.AddMouseButtonEvent(0, false);
        ImGui::NewFrame();
        RenderMenuBubble();
        if (frame == 0) point = ImVec2(g_BubblePos.x + 26, g_BubblePos.y + 26);
        ImGui::Render();
    }
    assert(!g_MenuOpen && g_BubblePos.x < originalX && g_BubblePos.x >= 0 && g_BubblePos.y >= 0);
    ImGui::DestroyContext();
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            source = pathlib.Path(tmp) / 'ui.cpp'
            executable = pathlib.Path(tmp) / 'ui-test'
            source.write_text(harness, encoding='utf-8')
            imgui = ROOT / 'app/src/main/jni/imgui'
            subprocess.run(['g++', '-std=c++17', '-I' + str(imgui), str(source),
                            *[str(imgui / name) for name in ('imgui.cpp', 'imgui_draw.cpp', 'imgui_tables.cpp', 'imgui_widgets.cpp')],
                            '-o', str(executable)], check=True)
            subprocess.run([str(executable)], check=True)


if __name__ == '__main__':
    unittest.main()
