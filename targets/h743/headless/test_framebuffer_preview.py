import unittest
from pathlib import Path
import subprocess
import sys
import tempfile

from framebuffer_preview import FRAME_SIZE, to_pbm, to_text


class FramebufferPreviewTest(unittest.TestCase):
    def test_blank_and_full(self):
        header = b"P4\n128 64\n"
        for value in (0, 255):
            self.assertEqual(to_pbm(bytes([value]) * FRAME_SIZE), header + bytes([value]) * FRAME_SIZE)

    def test_corners_and_page_boundary(self):
        frame = bytearray(FRAME_SIZE)
        frame[0] = 1
        frame[1023] = 128
        frame[127] = 128
        frame[128] = 1
        expected = bytearray(FRAME_SIZE)
        expected[0] = 128
        expected[1023] = 1
        expected[7 * 16 + 15] = 1
        expected[8 * 16] = 128
        self.assertEqual(to_pbm(frame), b"P4\n128 64\n" + expected)

    def test_invalid_size(self):
        for size in (0, FRAME_SIZE - 1, FRAME_SIZE + 1):
            with self.assertRaises(ValueError):
                to_pbm(bytes(size))

    def test_text_corners(self):
        frame = bytearray(FRAME_SIZE)
        frame[0] = 1
        frame[-1] = 128
        rows = to_text(frame).splitlines()
        self.assertEqual(len(rows), 64)
        self.assertTrue(all(len(row) == 256 for row in rows))
        self.assertEqual(rows[0], "##" + " " * 254)
        self.assertEqual(rows[-1], " " * 254 + "##")

    def test_text_invalid_size(self):
        with self.assertRaises(ValueError):
            to_text(b"")

    def test_cli(self):
        script = Path(__file__).with_name("framebuffer_preview.py")
        with tempfile.TemporaryDirectory() as directory:
            dump = Path(directory) / "frame.bin"
            output = Path(directory) / "frame.pbm"
            dump.write_bytes(bytes(FRAME_SIZE))
            cmd = [sys.executable, str(script), str(dump)]
            subprocess.run(cmd + [str(output)], check=True, capture_output=True)
            self.assertEqual(output.read_bytes(), to_pbm(dump.read_bytes()))
            result = subprocess.run(cmd + [str(output)], capture_output=True)
            self.assertNotEqual(result.returncode, 0)
            self.assertEqual(output.read_bytes(), to_pbm(dump.read_bytes()))
            result = subprocess.run(cmd + ["--text"], check=True, capture_output=True, text=True)
            self.assertEqual(result.stdout, to_text(dump.read_bytes()))


if __name__ == "__main__":
    unittest.main()
