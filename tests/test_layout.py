import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import layout


class PlaceTest(unittest.TestCase):
    def test_centred_text_is_anchored_in_the_middle_of_its_box(self):
        box, text = layout.place(dict(type="label", rect=[10, 20, 100, 40], text="Map", on_tap="map", text_scale=3.9))
        self.assertEqual((box["rect"], box["text"], box["on_tap"]), ([10, 20, 100, 40], "", "map"))
        self.assertEqual((text["rect"], text["align"], text["text_center_h"]), ([60, 20, 0, 40], "center", 40))
        self.assertEqual(text["text_scale"], 4)
        self.assertNotIn("fit_text", text)
        self.assertNotIn("on_tap", text)

    def test_text_without_a_box_of_its_own_stays_one_widget(self):
        [text] = layout.place(dict(type="label", rect=[10, 20, 100, 40], bind_text="range"))
        self.assertEqual(text["rect"], [60, 20, 0, 40])

    def test_left_text_is_only_centred_vertically(self):
        [text] = layout.place(dict(type="label", rect=[10, 20, 100, 40], text="SL", align="left"))
        self.assertEqual((text["rect"], text["text_center_h"]), ([10, 20, 100, 40], 40))

    def test_text_that_changes_or_is_no_button_shrinks_to_its_box(self):
        changing = layout.place(dict(type="label", rect=[0, 0, 100, 40], bind_text="show", on_tap="show"))[-1]
        title = layout.place(dict(type="label", rect=[0, 0, 540, 86], bind_text="title", align="left"))[-1]
        self.assertEqual((changing["fit_text"], changing["wrap_width"]), (True, 100))
        self.assertEqual((title["fit_text"], title["wrap_width"]), (True, 540))

    def test_a_box_without_text_is_kept(self):
        widget = dict(type="label", rect=[0, 0, 5, 5], text="", bg="#000000")
        self.assertEqual(layout.place(widget), [widget])


if __name__ == "__main__":
    unittest.main()
