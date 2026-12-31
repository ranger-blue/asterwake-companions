"""Writes the layout the way Asterwake draws it, where that differs from Banana Native."""

TEXT_KEYS = ("text", "bind_text", "text_map")
CLEAR = "#00000000"


def bind_terrain(manifest):
    """Asterwake looks for a map's bound picture on the map widget, not on its area."""
    areas = manifest.get("map", {}).get("areas", {})
    for widget in widgets(manifest):
        picture = areas.get(widget.get("area"), {}).get("image_bind")
        if widget.get("type") == "map" and picture:
            widget["image_bind"] = picture


def fill_boxes(manifest):
    """Asterwake paints no background behind an empty label, but it paints a rect."""
    for widget in widgets(manifest):
        if widget.get("type") == "label" and "bg" in widget and not any(widget.get(k) for k in TEXT_KEYS):
            # A rect frames itself in its "color"
            widget.update(type="rect", color=CLEAR)


def widgets(manifest):
    for layout in [manifest, *manifest.get("layouts", [])]:
        for page in layout.get("pages", []):
            yield from page["widgets"]


def shape_rects(manifest):
    """Asterwake frames a rect in its "color", white when it has none, and rounds a button but not a rect."""
    for widget in widgets(manifest):
        if widget.get("type") != "rect":
            continue
        widget.setdefault("color", CLEAR)
        if widget.get("pill"):
            widget.update(type="button", text="", border=0)


def apply(manifest):
    bind_terrain(manifest)
    fill_boxes(manifest)
    shape_rects(manifest)
    return manifest
