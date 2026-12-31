import os
import shutil
import subprocess
import tempfile
import unittest

import staged

BANANZA = "040074A01BF12000"
KART = "0400C3F00006E000"
RAIDERS = "0400380020056000"


@unittest.skipUnless(shutil.which("cc"), "needs a C compiler")
class ModuleTest(unittest.TestCase):
    def run_test(self, source, title=BANANZA, stubs=None, defines=(), **env):
        with tempfile.TemporaryDirectory() as folder:
            program = staged.compile_test(folder, title, source, stubs, defines)
            done = subprocess.run([program], env=dict(os.environ, **env), capture_output=True, text=True)
            self.assertEqual(done.returncode, 0, done.stderr)

    def test_every_game_keeps_its_texts_on_screen(self):
        for path in sorted(staged.ROOT.glob("games/*/game.json")):
            title = path.parent.name
            reader = staged.build.reader_name(staged.ROOT / "upstream/companions/packages" / title)
            translated = [language.stem for language in sorted((path.parent / "lang").glob("*.tsv"))]
            for language in translated or ["en-US"]:
                with self.subTest(title=title, language=language):
                    defines = (f'READER="{reader}"', *(("TRANSLATED",) if translated else ()))
                    self.run_test("smoke_test.c", title=title, stubs={"common/astc.h": "astc_stub.h"},
                                  defines=defines, DM_LANG=language)

    def test_the_whole_module_in_a_host_like_asterwake(self):
        self.run_test("module_test.c", DM_LANG="pt-BR")

    def test_a_race_in_a_host_like_asterwake(self):
        self.run_test("race_test.c", title=KART, stubs={"common/astc.h": "astc_stub.h"}, DM_LANG="pt-BR")

    def test_the_raid_report_in_a_host_like_asterwake(self):
        self.run_test("raids_test.c", title=RAIDERS, stubs={"common/astc.h": "astc_stub.h"}, DM_LANG="pt-BR")

    def test_names_with_accents_and_the_first_string_of_a_file(self):
        self.run_test("files_test.c")


if __name__ == "__main__":
    unittest.main()
