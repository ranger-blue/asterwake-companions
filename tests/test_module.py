import os
import shutil
import subprocess
import tempfile
import unittest

import staged

BANANZA = "040074A01BF12000"


@unittest.skipUnless(shutil.which("cc"), "needs a C compiler")
class ModuleTest(unittest.TestCase):
    def run_test(self, source, **env):
        with tempfile.TemporaryDirectory() as folder:
            program = staged.compile_test(folder, BANANZA, source)
            done = subprocess.run([program], env=dict(os.environ, **env), capture_output=True, text=True)
            self.assertEqual(done.returncode, 0, done.stderr)

    def test_the_whole_module_in_a_host_like_asterwake(self):
        self.run_test("module_test.c", DM_LANG="pt-BR")

    def test_names_with_accents_and_the_first_string_of_a_file(self):
        self.run_test("files_test.c")


if __name__ == "__main__":
    unittest.main()
