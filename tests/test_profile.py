"""Run from the repository root with python tests/test_profile.py."""
from dataclasses import replace
from pathlib import Path
import re
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
import desktop_font
import desktop_profile as profile
import desktop_report as report
import pixpet_table
import pixpet_economy


class ProfileTest(unittest.TestCase):
    def test_selection(self):
        self.assertEqual(profile.select("pet,  settings album"), ["pet", "settings", "album"])
        self.assertNotIn("counter", profile.select("all"))
        for invalid in ("", "pet", "missing, settings", "settings settings", "settings,all"):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                profile.select(invalid)

    def test_single_app_with_settings(self):
        for key, app in profile.APPS.items():
            with self.subTest(key=key):
                ids = profile.select(key + ",settings" if key != "settings" else key)
                src = profile.registry(ids)
                self.assertEqual(re.findall(r"inline \w+ app_(\w+);", src), ids)
                self.assertIn(f'desktop/apps/{app.header}.hpp', src)
                self.assertTrue((ROOT / "src/desktop/apps" / (app.header + ".hpp")).exists())
                flags = profile.features(ids)
                self.assertIn(f"#define DESK_PHONE {int(key in ('album', 'speed'))}\n", flags)
                self.assertEqual(flags.count(" 1\n"), len(ids) + int(key in ("album", "speed")))

    def test_layout_key_includes_order(self):
        def layout(ids):
            return re.search(r'layoutKey\[\] = "(\w+)"', profile.registry(profile.select(ids)))[1]
        self.assertEqual(layout("pet settings"), layout("pet,settings"))
        self.assertNotEqual(layout("pet settings"), layout("settings pet"))
        self.assertNotEqual(layout("pet settings"), layout("settings"))

    def test_buffers(self):
        ids = ["album", "pet", "speed", "settings"]
        self.assertEqual(sum(report.budget(ids, 300).values()), 5599064)
        self.assertEqual(report.budget(ids, 0)["桌面缓存"], profile.FRAME)
        combined = report.budget(ids + ["clips"], 0)
        self.assertEqual(combined["桌面缓存"], 2 * profile.FRAME)
        self.assertEqual(combined["前台峰值预算"], 3 * 1024**2 + 2 * profile.FRAME)
        self.assertEqual(report.budget(profile.select("all"), 0)["桌面缓存"], 3 * profile.FRAME)
        self.assertEqual(report.partition(ROOT / "partitions.csv"), (0x810000, 0x1f0000))

    def test_guards(self):
        for change in (dict(title="标题超过四字"), dict(resident=-1), dict(foreground=-1)):
            with patch.dict(profile.APPS, pet=replace(profile.APPS["pet"], **change)):
                with self.assertRaises(ValueError):
                    profile.select("pet,settings")
        with patch.dict(profile.APPS, pet=replace(profile.APPS["pet"], resident=report.PSRAM)):
            with self.assertRaisesRegex(ValueError, "PSRAM"):
                report.install(None, ROOT, None, profile.select("pet,settings"), 0)

    def test_glyph_selection(self):
        minimal = profile.font_source(ROOT, ["settings"])
        self.assertNotIn("养心殿", minimal)
        self.assertNotIn("我的农场", minimal)
        for value in ("album,pet,speed,settings", "all"):
            with tempfile.TemporaryDirectory() as folder:
                source = profile.font_source(ROOT, profile.select(value)) + pixpet_table.generate(Path(folder))
            self.assertIn("养心殿", source)
            chars = set(re.findall(r"[\u3400-\u9fff]", source))
            self.assertTrue(desktop_font.unifont_subset(ROOT, chars))

    def test_battle_tables(self):
        with tempfile.TemporaryDirectory() as folder:
            out = Path(folder)
            for name in ("skills", "dialogue", "ratings", "maps", "gyms", "experience"):
                file = name + ".csv"
                (out / file).write_bytes((ROOT / "docs/ai" / file).read_bytes())
            for table, make in (("skills", pixpet_table.gameplay), ("ratings", pixpet_table.gameplay),
                                ("dialogue", pixpet_table.gameplay), ("maps", pixpet_table.encounters),
                                ("experience", pixpet_table.encounters), ("gyms", pixpet_table.encounters)):
                path = out / (table + ".csv")
                lines = path.read_text(encoding="utf-8-sig").splitlines()
                path.write_text("\n".join(lines[:1]+lines[2:]), encoding="utf8")
                with self.assertRaises(ValueError):
                    make(out)
                path.write_text("\n".join(lines), encoding="utf8")

    def test_skill_effects(self):
        with tempfile.TemporaryDirectory() as folder:
            out = Path(folder)
            for table in ("skills.csv", "ratings.csv", "dialogue.csv"):
                (out / table).write_bytes((ROOT / "docs/ai" / table).read_bytes())
            source = (out / "skills.csv").read_text(encoding="utf-8-sig")
            self.assertTrue(pixpet_table.gameplay(out))
            for good, bad in (("吸血,25,0", "吸血,25,1"), ("振奋,50,3", "振奋,0,3"),
                              ("中毒,8,3", "中毒,8,0"), ("中毒,8,3", "未知,8,3"),
                              ("迟缓,30,2", "迟缓,100,2"), ("振奋,50,3", "无,0,0")):
                self.assertIn(good, source)
                (out / "skills.csv").write_text(source.replace(good, bad), encoding="utf8")
                with self.subTest(bad=bad), self.assertRaises(ValueError):
                    pixpet_table.gameplay(out)

    def test_economy_inputs(self):
        with tempfile.TemporaryDirectory() as folder:
            out = Path(folder)
            for name in ("BALANCE.md", "festivals.csv", "lunar.csv"):
                (out/name).write_bytes((ROOT/"docs/ai"/name).read_bytes())
            source = out/"BALANCE.md"
            original = source.read_text(encoding="utf8")
            compiled = pixpet_economy.generate(out)
            self.assertIn('        {480,60,20,0},', compiled)
            source.write_text(original.replace('1000,白米饭,20,', '750,米饭,25,')
                              .replace(',900,7,14,', ',600,7,14,'), encoding="utf8")
            edited = '\n'.join(pixpet_economy.generate(out))
            for value in ('knockStep=750', 'hungerSeconds=600', '"米饭",0,0,0,25,0,'):
                self.assertIn(value, edited)
            source.write_text(original.replace(",1,20,60,", ",1,22,60,"), encoding="utf8")
            self.assertIn('        {480,60,22,0},', pixpet_economy.generate(out))
            source.write_text(original.replace(",1.5,0.28,", ",1.2,0.28,"), encoding="utf8")
            self.assertNotEqual(compiled, pixpet_economy.generate(out))
            for before, after in ((",1.5,0.28,", ",0,0.28,"), (",1,20,60,", ",0,20,60,"),
                                  (",70,25,5,", ",70,30,5,"), (",7,14,888,", ",14,14,888,"),
                                  ("1000,白米饭", "0,白米饭"), (",50,80,90,", ",50,80,80,")):
                source.write_text(original.replace(before, after), encoding="utf8")
                with self.assertRaises(ValueError):
                    pixpet_economy.generate(out)

    def test_species_table(self):
        with tempfile.TemporaryDirectory() as folder:
            out = Path(folder)
            content = pixpet_table.generate(out)
            self.assertEqual(content.split("};", 1)[0].count('    {"'), 62)
            source = (ROOT / "docs/ai/pets.csv").read_text(encoding="utf8")
            for bad in (source.replace("\n0,", "\n1,"), source.replace("常驻", "圣诞"),
                        re.sub(r"(\n0,[^,]+,[^,]+,)\d+", r"\g<1>300", source)):
                invalid = out / "bad.csv"
                invalid.write_text(bad, encoding="utf8")
                with self.assertRaises(ValueError):
                    pixpet_table.generate(out, invalid)


if __name__ == "__main__":
    unittest.main()
