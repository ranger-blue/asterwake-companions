import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

import staged
from staged import ROOT, translations
import actions


@unittest.skipUnless(shutil.which("cc"), "needs a C compiler")
class WrapperTest(unittest.TestCase):
    def run_test(self, source):
        with tempfile.TemporaryDirectory() as folder:
            languages = {"pt-BR": {"Map": "Mapa"}}
            table = translations.table(languages)
            (Path(folder) / "i18n_table.h").write_text(table, encoding="utf-8")
            (Path(folder) / "actions_table.h").write_text(actions.table({"map": ["go"]}))
            program = Path(folder) / "wrapper"
            native = ROOT / "third_party/banana-native/dm"
            includes = [folder, ROOT / "compat", ROOT / "font", ROOT / "third_party", native / "host/android"]
            subprocess.run(["cc", "-Wall", "-Werror", "-Wno-unused-function", "-Wno-unused-variable",
                            *(part for path in includes for part in ("-I", path)), ROOT / "tests" / source,
                            "-lm", "-o", program], check=True)
            done = subprocess.run([program], capture_output=True, text=True)
            self.assertEqual(done.returncode, 0, done.stderr)

    def test_a_visible_frame_writes_each_value_once(self):
        self.run_test("frame_test.c")

    def test_a_tick_of_the_reader_is_run_and_what_it_publishes_stays(self):
        self.run_test("wrapper_test.c")


if __name__ == "__main__":
    unittest.main()
