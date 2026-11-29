"""Convert a local debugger framebuffer dump to a portable monochrome image."""

import argparse
from pathlib import Path

WIDTH = 128
HEIGHT = 64
FRAME_SIZE = WIDTH * HEIGHT // 8


def to_pbm(frame: bytes) -> bytes:
    """Convert vertical-LSB U8g2 bytes into horizontal-MSB binary PBM rows."""
    if len(frame) != FRAME_SIZE:
        raise ValueError(f"Expected exactly {FRAME_SIZE} bytes, got {len(frame)}")
    pixels = bytearray(FRAME_SIZE)
    for y in range(HEIGHT):
        for x in range(WIDTH):
            if frame[(y // 8) * WIDTH + x] & (1 << (y % 8)):
                pixels[y * (WIDTH // 8) + x // 8] |= 0x80 >> (x % 8)
    return b"P4\n128 64\n" + pixels


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dump", type=Path)
    parser.add_argument("image", type=Path)
    args = parser.parse_args()
    try:
        image = to_pbm(args.dump.read_bytes())
        with args.image.open("xb") as output:
            output.write(image)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()
