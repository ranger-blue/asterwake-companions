"""Gives Asterwake what it does not take from a Banana Native action: "show_page", "view_reset", the payload
and "map_payload"."""
import json


# Published by compat/maptap.h while the map is away from its home
MOVED = "aw_moved"


def key(page):
    return "aw_show_" + page


def tapped_maps(manifest):
    """The maps whose action expects the tapped point, on every layout."""
    return [widget for layout in [manifest, *manifest.get("layouts", [])] for page in layout.get("pages", [])
            for widget in page["widgets"] if widget.get("type") == "map" and widget.get("map_payload")]


def table(show_page, tap_map=""):
    """actions_table.h. show_page maps a page to the module actions that lead to it; tap_map is the
    area of the map whose action expects the tapped point."""
    keys = ",".join(json.dumps(key(page)) for page in show_page)
    rows = [f"    {{{json.dumps(action)},{index}}},"
            for index, actions in enumerate(show_page.values()) for action in actions]
    return "\n".join(["#pragma once", f"static const char *const page_keys[]={{{keys}}};",
                      "static const struct { const char *action; int page; } show_pages[]={", *rows, "};",
                      f"static const char *const map_area={json.dumps(tap_map)};", ""])


def check(manifest, show_page, tap_map=""):
    """Fails when the game's settings no longer match the actions of the upstream layout."""
    wanted = {name: action["show_page"] for name, action in manifest["actions"].items() if "show_page" in action}
    listed = {action: page for page, actions in show_page.items() for action in actions}
    if wanted != listed:
        raise ValueError(f'"show_page" in game.json is {listed}, the layout asks for {wanted}')
    if any(widget["id"] != widget["area"] for widget in tapped_maps(manifest)):
        raise ValueError("A map that takes taps must have the name of its area as its id")
    areas = sorted({widget["area"] for widget in tapped_maps(manifest)})
    if areas != ([tap_map] if tap_map else []):
        raise ValueError(f'"tap_map" in game.json is "{tap_map}", the layout takes taps on the maps of {areas}')


def switch_pages(manifest, show_page):
    manifest.setdefault("page_binds", []).extend(
        {"point": key(page), "equals": 1, "when_equal": {"page": page}} for page in show_page)


def send_payloads(manifest):
    """Asterwake hands a module action the tapped row only when the action asks for it."""
    for layout in [manifest, *manifest.get("layouts", [])]:
        for page in layout.get("pages", []):
            for widget in page["widgets"]:
                action = manifest["actions"].get(widget.get("on_tap"), {})
                if "payload" in widget and action.get("kind") == "module":
                    action["argument"] = "$payload"


def reset_views(manifest, tap_map=""):
    """A button that resets the view gets a twin over it, there only while the map was moved.

    One tap runs one action in Asterwake: the twin brings the map home, and with the map at home the
    button runs the module's action as before."""
    actions = manifest["actions"]
    for layout in [manifest, *manifest.get("layouts", [])]:
        for page in layout.get("pages", []):
            maps = [w["id"] for w in page["widgets"] if w.get("type") == "map"]
            if not maps:
                continue
            widgets = []
            for widget in page["widgets"]:
                widgets.append(widget)
                name = widget.get("on_tap")
                if not actions.get(name, {}).get("view_reset") or "need_bind" in widget or "hide_bind" in widget:
                    continue
                if maps[0] != tap_map:
                    raise ValueError(f'"{name}" resets the view of "{maps[0]}": the module only reads "tap_map"')
                actions[name + "_view"] = {"kind": "view_reset", "view": maps[0]}
                widgets.append(dict(type=widget["type"], rect=widget["rect"], text="", on_tap=name + "_view",
                                    need_bind=MOVED))
                widget["hide_bind"] = MOVED
            page["widgets"] = widgets
    return manifest


def tap_maps(manifest):
    """A tap area over each such map, for Asterwake alone: only it publishes the view the area waits
    for, so the map widget and its action stay as Banana Native reads them."""
    maps = tapped_maps(manifest)
    for layout in [manifest, *manifest.get("layouts", [])]:
        for page in layout.get("pages", []):
            widgets = []
            for widget in page["widgets"]:
                widgets.append(widget)
                if widget in maps:
                    # Right after the map, so that whatever lies on the map still takes the tap first
                    widgets.append(dict(type="label", rect=widget["rect"], text="", on_tap="aw_target",
                                        payload="$tap", need_bind="@map_view_w:" + widget["area"]))
            page["widgets"] = widgets
    if maps:
        manifest["actions"]["aw_target"] = dict(kind="module", action="aw_target", argument="$payload")


def apply(manifest, show_page, tap_map=""):
    check(manifest, show_page, tap_map)
    send_payloads(manifest)
    switch_pages(manifest, show_page)
    tap_maps(manifest)
    return reset_views(manifest, tap_map)
