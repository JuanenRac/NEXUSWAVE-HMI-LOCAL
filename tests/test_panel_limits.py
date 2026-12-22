"""NEXUSWAVE-HMI-LOCAL - limits of the panel: text keys, text shape and the script run against a fake page.

Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
"""
import json
import re
import shutil
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LANGUAGES = ["en", "es", "de", "fr", "it", "ja", "zh", "pt"]

HARNESS = r"""
const fs = require("fs");
const vm = require("vm");
const dir = process.argv[1];
const html = fs.readFileSync(dir + "/index.html", "utf8");
const keys = [...html.matchAll(/data-text="([^"]*)"/g)].map((m) => m[1]);
const elements = keys.map((key) => ({ dataset: { text: key }, textContent: "" }));
const listeners = {};
const select = {
  options: [],
  value: "",
  add(option) { this.options.push(option); },
  addEventListener(type, handler) { listeners[type] = handler; },
};
const document = {
  documentElement: { lang: "" },
  getElementById(id) { return id === "language" ? select : null; },
  querySelectorAll(selector) { return selector === "[data-text]" ? elements : []; },
};
function Option(text, value) { this.text = text; this.value = value; }
const context = vm.createContext({ document, Option });
vm.runInContext(fs.readFileSync(dir + "/text.js", "utf8"), context, { filename: "text.js" });
vm.runInContext(fs.readFileSync(dir + "/app.js", "utf8"), context, { filename: "app.js" });
const texts = vm.runInContext("TEXTS", context);
const result = { options: select.options.map((o) => o.value), steps: [], keys, listeners: Object.keys(listeners) };
function snapshot(label) {
  result.steps.push({ label, lang: document.documentElement.lang, texts: elements.map((e) => e.textContent) });
}
snapshot("initial");
for (const language of Object.keys(texts)) {
  select.value = language;
  listeners.change();
  snapshot(language);
}
let failure = null;
try {
  select.value = "xx";
  listeners.change();
} catch (error) {
  failure = error.name;
}
result.unknownLanguage = failure;
console.log(JSON.stringify(result));
"""


def _table():
    source = (ROOT / "panel" / "text.js").read_text(encoding="utf-8")
    return json.loads(source.split("const TEXTS = ", 1)[1].strip().rstrip(";"))


class PanelTextShapeTest(unittest.TestCase):
    def test_every_key_used_by_the_page_exists_in_every_language(self):
        html = (ROOT / "panel" / "index.html").read_text(encoding="utf-8")
        keys = re.findall(r'data-text="([^"]*)"', html)
        self.assertTrue(keys)
        self.assertEqual(len(keys), len(set(keys)))
        for language, texts in _table().items():
            for key in keys:
                self.assertIn(key, texts, language)

    def test_no_text_is_unused_by_the_page(self):
        html = (ROOT / "panel" / "index.html").read_text(encoding="utf-8")
        keys = set(re.findall(r'data-text="([^"]*)"', html))
        self.assertEqual(set(_table()["en"]), keys)

    def test_texts_are_clean_strings(self):
        for language, texts in _table().items():
            for key, value in texts.items():
                where = f"{language}.{key}"
                self.assertIsInstance(value, str, where)
                self.assertEqual(value, value.strip(), where)
                self.assertNotIn("\n", value, where)
                self.assertNotIn("\r", value, where)
                self.assertNotIn("\t", value, where)
                self.assertNotIn("<", value, where)
                self.assertNotIn("&", value, where)

    def test_languages_are_in_the_expected_order_and_are_not_copies_of_english(self):
        table = _table()
        self.assertEqual(list(table), LANGUAGES)
        for language in LANGUAGES[1:]:
            self.assertNotEqual(table[language]["skeleton"], table["en"]["skeleton"], language)
            self.assertNotEqual(table[language]["no_data"], table["en"]["no_data"], language)

    def test_the_files_end_with_one_newline_and_have_no_carriage_returns(self):
        for name in ["text.js", "app.js", "index.html", "style.css"]:
            data = (ROOT / "panel" / name).read_bytes()
            self.assertTrue(data.endswith(b"\n"), name)
            self.assertFalse(data.endswith(b"\n\n"), name)
            self.assertNotIn(b"\r", data, name)

    def test_the_page_loads_the_texts_before_the_script(self):
        html = (ROOT / "panel" / "index.html").read_text(encoding="utf-8")
        self.assertLess(html.index('src="text.js"'), html.index('src="app.js"'))
        self.assertEqual(html.count('id="language"'), 1)


@unittest.skipUnless(shutil.which("node"), "Node.js is not installed")
class PanelScriptTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        completed = subprocess.run(
            ["node", "-e", HARNESS, str(ROOT / "panel")],
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=60,
            check=False,
        )
        if completed.returncode != 0:
            raise AssertionError(completed.stderr)
        cls.result = json.loads(completed.stdout)

    def test_the_selector_lists_the_eight_languages_and_listens_to_changes(self):
        self.assertEqual(self.result["options"], LANGUAGES)
        self.assertEqual(self.result["listeners"], ["change"])

    def test_the_page_starts_in_english(self):
        first = self.result["steps"][0]
        table = _table()
        self.assertEqual(first["lang"], "en")
        self.assertEqual(first["texts"], [table["en"][key] for key in self.result["keys"]])

    def test_every_language_changes_the_page_language_and_every_text(self):
        table = _table()
        steps = self.result["steps"][1:]
        self.assertEqual([step["label"] for step in steps], LANGUAGES)
        for step in steps:
            expected = [table[step["label"]][key] for key in self.result["keys"]]
            self.assertEqual(step["lang"], step["label"])
            self.assertEqual(step["texts"], expected, step["label"])

    def test_an_unknown_language_is_refused_with_a_type_error(self):
        self.assertEqual(self.result["unknownLanguage"], "TypeError")


if __name__ == "__main__":
    unittest.main()
