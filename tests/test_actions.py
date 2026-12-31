import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import actions


def manifest():
    button = dict(type="label", rect=[0, 0, 10, 10], text="", on_tap="center")
    home = dict(type="label", rect=[0, 0, 10, 10], text="", on_tap="home", need_bind="away")
    board = dict(type="map", id="mine", area="mine", rect=[0, 0, 100, 100], map_payload=True, on_tap="target")
    page = dict(widgets=[board, button, home])
    return dict(pages=[page], actions=dict(
        target=dict(kind="module", action="target"),
        center=dict(kind="module", action="center", view_reset=True),
        home=dict(kind="module", action="home", view_reset=True, show_page="map")))


class ActionsTest(unittest.TestCase):
    def test_a_moved_map_is_brought_home_by_a_twin_of_the_button(self):
        result = actions.apply(manifest())
        _, _, button, twin, home = result["pages"][0]["widgets"]
        self.assertEqual((button["on_tap"], button["hide_bind"]), ("center", "aw_moved"))
        self.assertEqual((twin["on_tap"], twin["need_bind"]), ("center_view", "aw_moved"))
        self.assertEqual(result["actions"]["center_view"], dict(kind="view_reset", view="mine"))
        # A button with a condition of its own keeps it, and gets no twin
        self.assertEqual(home["need_bind"], "away")

    def test_a_reset_button_needs_the_map_the_module_reads(self):
        source = manifest()
        source["pages"][0]["widgets"][0] = dict(type="map", id="other", rect=[0, 0, 100, 100])
        with self.assertRaises(ValueError):
            actions.apply(source)

    def test_show_page_becomes_a_page_bind(self):
        result = actions.apply(manifest())
        self.assertEqual(result["page_binds"], [dict(point="aw_show_map", equals=1, when_equal=dict(page="map"))])
        self.assertIn('page_keys[]={"aw_show_map"}', actions.table({"map": ["home"]}))

    def test_the_pages_and_the_tapped_map_come_from_the_layout(self):
        self.assertEqual((actions.show_page(manifest()), actions.tap_map(manifest())), ({"map": ["home"]}, "mine"))
        source = manifest()
        source["pages"][0]["widgets"].append(dict(type="map", id="other", area="other", rect=[0, 0, 1, 1],
                                                  map_payload=True, on_tap="target"))
        with self.assertRaises(ValueError):
            actions.tap_map(source)

    def test_an_action_on_a_row_asks_for_the_row(self):
        source = manifest()
        source["pages"][0]["widgets"].append(dict(type="label", rect=[0, 0, 1, 1], text="", on_tap="row", payload=3))
        source["actions"]["row"] = dict(kind="module", action="row")
        result = actions.apply(source)
        self.assertEqual(result["actions"]["row"]["argument"], "$payload")
        self.assertNotIn("argument", result["actions"]["center"])

    def test_a_tappable_map_gets_a_tap_area_only_asterwake_shows(self):
        source = manifest()
        board = dict(source["pages"][0]["widgets"][0])
        result = actions.apply(source)
        kept, area = result["pages"][0]["widgets"][:2]
        self.assertEqual(kept, board)
        self.assertEqual((area["on_tap"], area["payload"], area["need_bind"]),
                         ("aw_target", "$tap", "@map_view_w:mine"))
        self.assertEqual(result["actions"]["aw_target"]["argument"], "$payload")

    @unittest.skipUnless(shutil.which("cc"), "needs a C compiler")
    def test_a_tap_on_the_map_becomes_the_point_of_the_map_picture(self):
        with tempfile.TemporaryDirectory() as tmp:
            (Path(tmp) / "actions_table.h").write_text(actions.table({"map": []}, "mine"))
            program = Path(tmp) / "maptap"
            subprocess.run(["cc", "-Wall", "-Werror", "-Wno-unused-variable", "-Wno-unused-function", "-I", tmp, "-I", ROOT / "compat",
                            "-I", ROOT / "third_party/banana-native/dm/host/android", ROOT / "tests/maptap_test.c",
                            "-lm", "-o", program], check=True)
            seen = [subprocess.run([program, x, y], capture_output=True, text=True, check=True).stdout.split()
                    for x, y in (("400", "300"), ("600", "100"), ("-2000", "300"))]
            # The view's centre is (100, 50) of 1000 world units, at 2 canvas units each; +y is up
            self.assertEqual(seen, [["39321", "29491"], ["45875", "22937"], ["none"]])

    @unittest.skipUnless(shutil.which("cc"), "needs a C compiler")
    def test_the_module_raises_one_pulse_for_each_tap_that_leads_to_a_page(self):
        with tempfile.TemporaryDirectory() as tmp:
            (Path(tmp) / "actions_table.h").write_text(actions.table({"map": ["row", "layer", "home"]}))
            program = Path(tmp) / "pages"
            subprocess.run(["cc", "-Wall", "-Werror", "-I", tmp, "-I", ROOT / "compat",
                            "-I", ROOT / "third_party/banana-native/dm/host/android", ROOT / "tests/pages_test.c",
                            "-o", program], check=True)
            for name, pulse in (("row", "110"), ("layer", "110"), ("home", "110"), ("show", "000")):
                seen = subprocess.run([program, name], capture_output=True, text=True, check=True).stdout.split()
                self.assertEqual(seen, [f"aw_show_map={value}" for value in pulse], name)


if __name__ == "__main__":
    unittest.main()
