import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace

from PIL import Image
from render import logo, title, palette


class TemplateTests(unittest.TestCase):
    def test_logo_fits_without_stretching(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "wide.png"
            Image.new("RGB", (640, 320), "red").save(path)
            mark = logo(SimpleNamespace(logo=path))
            self.assertEqual(mark.size, (348, 348))
            self.assertEqual(mark.getbbox(), (0, 87, 348, 261))

    def test_empty_and_long_wordmarks(self):
        self.assertIsNone(title(SimpleNamespace(name="")).getbbox())
        bounds = title(SimpleNamespace(name="Sample Studio International", font=None)).getbbox()
        self.assertGreaterEqual(bounds[0], 20)
        self.assertLessEqual(bounds[2], 480)

    def test_palette(self):
        red, gold = (255, 0, 0), (255, 180, 30)
        self.assertNotEqual(palette(red, gold), palette(gold, red))
