"""The parts of a layout manifest, on the base canvas and on its other screen shapes."""


def layouts(manifest):
    return [manifest, *manifest.get("layouts", [])]


def pages(manifest):
    return [page for layout in layouts(manifest) for page in layout.get("pages", [])]


def widgets(manifest):
    return [widget for page in pages(manifest) for widget in page["widgets"]]
