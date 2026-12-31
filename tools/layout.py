"""Places the texts of a Banana Native layout the same way in Asterwake.

Banana Native centres a text in its box. Asterwake starts it at the box's left edge, and centres it
around that edge when asked to. So a centred text becomes its own widget, anchored in the middle of
the box with no width, which both apps draw in the same place. The box keeps its background and taps."""

TEXT_TYPES = ("label", "button", "value")
TEXT_KEYS = ("text", "bind_text", "text_map", "bind", "suffix")
BOX_KEYS = ("bg", "pill", "on_tap", "payload")


def whole(value):
    """Asterwake cuts a fractional text scale down; round to the nearest one instead."""
    return int(value + 0.5)


def place(widget):
    """The widgets that replace one widget."""
    has_text = any(widget.get(k) for k in ("text", "bind_text", "text_map", "bind"))
    if widget.get("type") not in TEXT_TYPES or not has_text:
        return [widget]
    x, y, w, h = widget["rect"]
    text = dict(widget, text_scale=whole(widget.get("text_scale", 4)))
    if h:
        text["text_center_h"] = int(h)
    align = widget.get("align", "center" if w else "left")
    # A button keeps the size the layout asks for, so that all of them match. Only one whose text
    # changes may still have to shrink, as text outside a button does.
    fit = bool(w) and ("on_tap" not in widget or "bind_text" in widget)
    if fit:
        text.update(wrap_width=widget.get("wrap_width", int(w)), fit_text=True, text_min_scale=2)
    if not w or align == "left":
        return [dict(text, align=align)]
    for key in BOX_KEYS:
        text.pop(key, None)
    text.update(align=align, rect=[x + (w // 2 if align == "center" else w), y, 0, h])
    if not any(k in widget for k in BOX_KEYS):
        return [text]
    box = {k: v for k, v in widget.items() if k not in TEXT_KEYS}
    if box["type"] == "value":
        box["type"] = "label"
    return [dict(box, text=""), text]


def apply(manifest):
    """Rewrites every page of the manifest and of its other screen shapes, in place."""
    for layout in [manifest, *manifest.get("layouts", [])]:
        for page in layout.get("pages", []):
            page["widgets"] = [new for old in page["widgets"] for new in place(old)]
    return manifest
