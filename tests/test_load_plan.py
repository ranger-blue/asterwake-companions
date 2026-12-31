import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import load_plan

TITLE = "0400C3F00006E000"


class LoadPlanTest(unittest.TestCase):
    def test_the_patch_branches_to_the_code_and_the_code_goes_back_after_it(self):
        settings = json.loads((ROOT / "games" / TITLE / load_plan.NAME).read_text())
        plan = load_plan.plan(TITLE, settings, bytes(8), dict(mailbox_page=0, mailbox_low=4, back=4))
        [patch] = plan["patches"]
        self.assertEqual((patch["offset"], patch["expected"]), (settings["site"], settings["expected"]))
        self.assertEqual(patch["relocations"][0]["target"], "code")
        back = plan["guest_code"]["relocations"][-1]
        self.assertEqual((back["target"], back["addend"]), ("main", settings["site"] + 4))
        self.assertEqual(plan["mailbox_size"] % 4096, 0)
        self.assertGreaterEqual(plan["mailbox_size"], 8 + 8 * 4096)
        self.assertLess(settings["site"], settings["layout"]["segments"][0]["size"])

    def test_an_instruction_the_runtime_refuses_stops_the_build(self):
        settings = json.loads((ROOT / "games" / TITLE / load_plan.NAME).read_text())
        labels = dict(mailbox_page=0, mailbox_low=4, back=4)
        for word in ("bf3a03d5", "010000d4"):
            with self.assertRaises(ValueError):
                load_plan.plan(TITLE, settings, bytes(4) + bytes.fromhex(word), labels)

    def test_a_game_without_a_plan_has_none(self):
        self.assertIsNone(load_plan.make(ROOT / "games/040074A01BF12000", "040074A01BF12000", "no ndk needed"))

    @unittest.skipUnless(shutil.which("cc"), "needs a C compiler")
    def test_the_panes_are_handed_out_as_banana_native_does(self):
        with tempfile.TemporaryDirectory() as tmp:
            program = Path(tmp) / "panes"
            subprocess.run(["cc", "-Wall", "-Werror", "-I", ROOT / "compat",
                            "-I", ROOT / "third_party/banana-native/dm/host/android", ROOT / "tests/pane_feed_test.c",
                            "-o", program], check=True)
            subprocess.run([program], check=True)


if __name__ == "__main__":
    unittest.main()
