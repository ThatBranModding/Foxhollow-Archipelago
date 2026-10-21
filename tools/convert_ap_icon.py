import argparse
from pathlib import Path


def encode_rgba8(image):
    pixels = image.convert("RGBA")
    if pixels.width % 4 or pixels.height % 4:
        raise ValueError("GX RGBA8 dimensions must be divisible by four")
    data = bytearray()
    for top in range(0, pixels.height, 4):
        for left in range(0, pixels.width, 4):
            block = [pixels.getpixel((left + x, top + y)) for y in range(4) for x in range(4)]
            data.extend(
                component for red, green, blue, alpha in block for component in (alpha, red)
            )
            data.extend(
                component for red, green, blue, alpha in block for component in (green, blue)
            )
    return bytes(data)


def main():
    from PIL import Image

    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    with Image.open(args.source) as original:
        image = original.convert("RGBA")
        image.thumbnail((128, 128), Image.Resampling.LANCZOS)
        canvas = Image.new("RGBA", (128, 128))
        canvas.alpha_composite(image, ((128 - image.width) // 2, (128 - image.height) // 2))
    args.output.write_bytes(encode_rgba8(canvas))


if __name__ == "__main__":
    main()
