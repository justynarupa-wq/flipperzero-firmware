import unittest

from framebuffer_preview import FRAME_SIZE, to_pbm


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


if __name__ == "__main__":
    unittest.main()
