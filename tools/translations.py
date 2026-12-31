"""Turns games/<id>/lang/<code>.tsv into the module's phrase table and the layout's labels."""
import json
import re

import walk

TEXT_KEYS = ("label", "button")
# For each translation, the codes the game may run in and the suffix of its message files
MESSAGES = {"pt-BR": {"pt-BR": "USpt", "pt": "USpt"}}


def load(game_dir):
    """{language code: {English: translation}}"""
    languages = {}
    for path in sorted((game_dir / "lang").glob("*.tsv")):
        lines = path.read_text(encoding="utf-8").split("\n")
        languages[path.stem] = dict(line.split("\t") for line in lines if line and not line.startswith("#"))
    return languages


def key(english):
    return "tr_" + re.sub(r"[^a-z0-9]+", "_", english.lower()).strip("_")


def labels(languages):
    """The fixed texts, by the name they are published under."""
    found = {}
    for phrases in languages.values():
        for english in phrases:
            if "{}" not in english and found.setdefault(key(english), english) != english:
                raise ValueError(f"Two texts share the key {key(english)}")
    return found


def table(languages):
    """i18n_table.h."""
    def c(value):
        return json.dumps(value, ensure_ascii=False)

    out, rows = [], []
    for name, phrases in languages.items():
        array = "i18n_" + name.replace("-", "_")
        out.append(f"static const Phrase {array}[]={{")
        out += [f"    {{{c(en)},{c(translated)}}}," for en, translated in phrases.items()]
        out.append("};")
        for code, suffix in MESSAGES[name].items():
            rows.append(f"    {{{c(code)},{c(suffix)},{array},sizeof {array}/sizeof *{array}}},")
    out += ["static const Language i18n_languages[]={", *rows, "};", "static const Label i18n_texts[]={"]
    out += [f"    {{{c(k)},{c(english)}}}," for k, english in sorted(labels(languages).items())]
    return "\n".join(out + ["};", ""])


def bind(manifest, languages):
    """Makes the module supply every fixed text, and refuses one that a language misses. A game without
    a translation keeps the texts of its layout."""
    if not languages:
        return manifest
    for widget in walk.widgets(manifest):
        text = widget.get("text", "")
        if widget.get("type") not in TEXT_KEYS or not re.search("[A-Za-z]", text):
            continue
        missing = [name for name, phrases in languages.items() if text not in phrases]
        if missing:
            raise ValueError(f"{text!r} has no translation in {', '.join(missing)}")
        widget.update(text="", bind_text=key(text))
    return manifest
