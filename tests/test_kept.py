import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(shutil.which("cc"), "needs a C compiler")
class KeptTest(unittest.TestCase):
    def test_values_stay_on_the_frames_the_reader_publishes_nothing(self):
        with tempfile.TemporaryDirectory() as tmp:
            program = Path(tmp) / "kept"
            subprocess.run(["cc", "-Wall", "-Werror", "-I", ROOT / "compat",
                            "-I", ROOT / "third_party/banana-native/dm/host/android", ROOT / "tests/kept_test.c",
                            "-o", program], check=True)
            subprocess.run([program], check=True, capture_output=True)


if __name__ == "__main__":
    unittest.main()
