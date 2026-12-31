import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import drawing
import layout


class DrawingTest(unittest.TestCase):
    def draw(self, *widgets):
        manifest = dict(map=dict(areas=dict(mine=dict(image_bind="terrain"))), pages=[dict(widgets=list(widgets))])
        return drawing.apply(manifest)["pages"][0]["widgets"]

    def test_the_map_widget_names_the_terrain_of_its_area(self):
        [widget] = self.draw(dict(type="map", area="mine"))
        self.assertEqual(widget["image_bind"], "terrain")

    def test_an_empty_label_with_a_background_becomes_a_rect_that_keeps_its_tap(self):
        [widget] = self.draw(dict(type="label", text="", bg="#112233", color="#fff8ea", on_tap="row", payload=2))
        self.assertEqual((widget["type"], widget["color"]), ("rect", drawing.CLEAR))
        self.assertEqual((widget["bg"], widget["on_tap"], widget["payload"]), ("#112233", "row", 2))

    def test_a_label_with_text_or_without_background_is_kept(self):
        texts = [dict(type="label", text="", bind_text="status", bg="#112233"),
                 dict(type="label", text="", on_tap="map"),
                 dict(type="label", bind="coins", bg="#112233")]
        self.assertEqual([w["type"] for w in self.draw(*texts)], ["label", "label", "label"])

    def test_a_rect_without_a_color_gets_no_frame(self):
        plain, framed = self.draw(dict(type="rect", bg="#112233"), dict(type="rect", bg="#112233", color="#ffffff"))
        self.assertEqual((plain["color"], framed["color"]), (drawing.CLEAR, "#ffffff"))

    def test_a_round_rect_becomes_a_button_that_keeps_its_tap(self):
        [widget] = self.draw(dict(type="label", text="", bg="#112233", pill=True, on_tap="zoom"))
        self.assertEqual((widget["type"], widget["pill"], widget["border"], widget["color"]),
                         ("button", True, 0, drawing.CLEAR))
        self.assertEqual((widget["bg"], widget["text"], widget["on_tap"]), ("#112233", "", "zoom"))

    def test_the_box_of_a_centred_value_is_not_a_second_value(self):
        number = dict(type="value", bind="coins", bg="#112233", align="center", rect=[0, 0, 40, 20])
        box, text = self.draw(*layout.place(number))
        self.assertEqual((box["type"], text["type"], text["bind"]), ("rect", "value", "coins"))
        self.assertNotIn("bind", box)


if __name__ == "__main__":
    unittest.main()
