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


def to_text(frame: bytes) -> str:
    """Render a framebuffer in the terminal using two columns per pixel."""
    if len(frame) != FRAME_SIZE:
        raise ValueError(f"Expected exactly {FRAME_SIZE} bytes, got {len(frame)}")
    rows = []
    for y in range(HEIGHT):
        rows.append("".join(
            "##" if frame[(y // 8) * WIDTH + x] & (1 << (y % 8)) else "  "
            for x in range(WIDTH)
        ))
    return "\n".join(rows) + "\n"


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dump", type=Path)
    parser.add_argument("image", type=Path, nargs="?")
    parser.add_argument("--text", action="store_true", help="Print a terminal preview instead of writing a PBM")
    args = parser.parse_args()
    try:
        frame = args.dump.read_bytes()
        if args.text:
            if args.image is not None:
                parser.error("--text does not accept an output image")
            print(to_text(frame), end="")
        else:
            if args.image is None:
                parser.error("an output image is required unless --text is used")
            image = to_pbm(frame)
            with args.image.open("xb") as output:
                output.write(image)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()
