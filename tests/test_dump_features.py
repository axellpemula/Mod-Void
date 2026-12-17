"""Validate that added native targets still match this dump, not the game binary."""
import pathlib
import re
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]


class DumpTargetsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.lines = (ROOT / 'dump.cs').read_text(encoding='utf-8').splitlines()
        cls.native = (ROOT / 'app/src/main/jni/native_imgui.cpp').read_text(encoding='utf-8')

    def test_targets(self):
        targets = [
            ('PowerConfig', 'public float GetDuration(int level)', '1F346BC'),
            ('JetpackPowerEffect', 'private float get_FlightSpeed()', '1F4D418'),
            ('CharactersManager', 'public bool IsAvailable(string characterId, string skinId)', '23B6518'),
            ('BoardsManager', 'public bool IsAvailable(string boardId, string upgrade)', '2396040'),
            ('FeatureUnlockManager', 'public bool IsFeatureUnlocked(FeatureKind featureKind)', '235010C'),
            ('AdPlacementsManager', 'public bool ShouldShowInterstitial(string placementId)', '23814E4'),
            ('MainReviveSystem', 'public int GetReviveCost(float runTime)', '22C0840'),
            ('MissionsManager', 'private void HandleObjectiveProgress(Objective objective, ChangeMode mode, int value)', '246D408'),
            ('TimeScaleController', 'public static float GetTimeScale(TimeScaleKey key)', '22D8628'),
            ('TimeScaleController', 'public static void ChangeTimeScale(TimeScaleKey key, float target, float duration = 0)', '22D82B4'),
            ('TimeScaleController', 'public static void Update(float unscaledDeltaTime)', '22D86A8'),
        ]
        classes = []
        current = ''
        for line in self.lines:
            match = re.search(r'\b(?:class|struct|interface|enum)\s+(\w+)', line)
            if match and 'TypeDefIndex:' in line:
                current = match.group(1)
            classes.append(current)
        for cls, signature, rva in targets:
            with self.subTest(signature=signature):
                matches = [i for i, line in enumerate(self.lines)
                           if signature in line and i > 0 and f'RVA: 0x{rva} ' in self.lines[i - 1]]
                self.assertEqual(len(matches), 1)
                self.assertEqual(classes[matches[0]], cls)
                self.assertIn(f'0x{rva}', self.native)

    def test_progress_and_time_enums(self):
        text = '\n'.join(self.lines)
        self.assertRegex(text, r'public enum ChangeMode // TypeDefIndex: 5369[\s\S]{0,220}public const ChangeMode Change = 0;')
        self.assertRegex(text, r'public enum TimeScaleKey // TypeDefIndex: 4195[\s\S]{0,400}public const TimeScaleKey Debug = 4;')

    def test_power_config_routing(self):
        text = '\n'.join(self.lines)
        for name in ('PowerConfigMagnet', 'PowerConfigJetpack', 'PowerConfigSuperSneaker',
                     'PowerConfigDefaultBoard', 'PowerConfigScoreBooster', 'PowerConfigDoubleScore'):
            with self.subTest(config=name):
                self.assertRegex(text, r'public class ' + name + r' : PowerConfig\b')
                self.assertIn('"' + name + '"', self.native)
        self.assertIn('"SYBO.RunnerCore.Powers"', self.native)

    def test_requested_menu_text(self):
        for removed in ('RVA hanya untuk build', 'Viewport:', 'Override getter saat run'):
            self.assertNotIn(removed, self.native)
        self.assertIn('Jump No Limit', self.native)
        self.assertLess(self.native.index('FPS: %.1f'), self.native.index('CollapsingHeader("Player"'))


if __name__ == '__main__':
    unittest.main()
