import json
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import translations

TITLE = "040074A01BF12000"
UPSTREAM = ROOT / "upstream/companions/packages" / TITLE
# The statements through which the reader writes something a player reads
SHOWN = re.compile(r'text\(h,|strcpy\((where|note|p\.name)|snprintf\((note|out),|shows\[\]=|\.name="|rename_site\(')


def shown_texts():
    """Every English text in those statements, with "{}" for each value."""
    found = set()
    for source in ("trail.c", "stage.h"):
        for line in (UPSTREAM / source).read_text().split("\n"):
            if not SHOWN.search(line) or line.startswith("static"):
                continue
            line = re.sub(r'(strstr|strncmp)\([^()]*?"[^"]*"[^()]*\)', "", line)
            line = re.sub(r'snprintf\(key,[^;]*;', "", line)
            line = re.sub(r'text\(h,("[^"]*"|key),', "text(", line)
            for literal in re.findall(r'"((?:[^"\\]|\\.)*)"', line):
                value = re.sub(r"%(\.(\d+|\*))?(llu|[dsuf])", "{}", literal)
                if value.startswith("module:") or value in ("above", "below", "  x3", "Bananza map"):
                    continue
                if re.search("[A-Za-z]", value.replace("{}", "")):
                    found.update([value.replace("{} {} you", f"{{}} {way} you") for way in ("above", "below")])
    return found


class TranslationTest(unittest.TestCase):
    def setUp(self):
        self.game = ROOT / "games" / TITLE
        self.languages = translations.load(self.game)

    def test_every_text_of_the_reader_is_translated(self):
        texts = shown_texts()
        self.assertGreater(len(texts), 40)
        for name, phrases in self.languages.items():
            # "{}Surface view" also covers "Surface view", with nothing before it
            missing = [text for text in texts if text not in phrases and "{}" + text not in phrases]
            self.assertEqual(sorted(missing), [], name)

    def test_a_fixed_text_of_the_layout_is_bound(self):
        widget = dict(type="label", text="Pin this spot")
        translations.bind(dict(pages=[dict(widgets=[widget])]), self.languages)
        self.assertEqual((widget["text"], widget["bind_text"]), ("", "tr_pin_this_spot"))

    def test_a_fixed_text_without_translation_stops_the_build(self):
        manifest = dict(pages=[dict(widgets=[dict(type="label", text="Brand new")])])
        with self.assertRaises(ValueError):
            translations.bind(manifest, self.languages)

    @unittest.skipUnless(shutil.which("cc"), "needs a C compiler")
    def test_the_module_translates(self):
        messages = json.loads((self.game / "game.json").read_text())["languages"]
        cases = {
            "Surface view": "Vista da superfície",
            "SL 10   Surface view": "Subcamada 10   Vista da superfície",
            "Area 2 of 3   Browsing": "Área 2 de 3   Explorando",
            "Show: Chips + chests": "Ver: Rodelas e baús",
            "12 left   1 / 2": "Faltam 12   1 / 2",
            "3 / 8 fossils": "3 / 8 fósseis",
            "18 above you": "18 acima de você",
            "Colina Cascuda": "Colina Cascuda",
            "module:land-3": "module:land-3",
        }
        with tempfile.TemporaryDirectory() as tmp:
            (Path(tmp) / "i18n_table.h").write_text(translations.table(self.languages, messages), encoding="utf-8")
            program = Path(tmp) / "translate"
            subprocess.run(["cc", "-Wall", "-Werror", "-Wno-unused-function", "-I", tmp, "-I", ROOT / "compat",
                            "-I", ROOT / "third_party/banana-native/dm/host/android", ROOT / "tests/i18n_test.c",
                            "-o", program], check=True)

            def run(code):
                return subprocess.run([program, code], input="\n".join(cases), capture_output=True, text=True,
                                      check=True).stdout.splitlines()

            self.assertEqual(run("pt-BR"), list(cases.values()))
            self.assertEqual(run("fr"), list(cases))


if __name__ == "__main__":
    unittest.main()
