#!/usr/bin/env python3

import struct
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SIZES = (16, 32, 48)
SUPERSAMPLE = 4


def point_in_polygon(x, y, points):
    inside = False
    previous_x, previous_y = points[-1]
    for current_x, current_y in points:
        if (current_y > y) != (previous_y > y):
            crossing_x = (previous_x - current_x) * (y - current_y) / (
                previous_y - current_y
            ) + current_x
            if x < crossing_x:
                inside = not inside
        previous_x, previous_y = current_x, current_y
    return inside


def draw_icon(size, active):
    scale = SUPERSAMPLE
    dimension = size * scale
    center = dimension / 2
    radius = size * scale * 0.45
    border = size * scale * 0.065

    fill = (35, 155, 88) if active else (142, 148, 154)
    outline = (15, 75, 43) if active else (82, 88, 94)
    symbol = (255, 255, 255) if active else (226, 229, 232)
    pixels = [(0, 0, 0, 0)] * (dimension * dimension)

    for y in range(dimension):
        for x in range(dimension):
            distance = ((x + 0.5 - center) ** 2 + (y + 0.5 - center) ** 2) ** 0.5
            if distance <= radius:
                color = outline if distance >= radius - border else fill
                pixels[y * dimension + x] = (*color, 255)

    if active:
        polygon = [
            (0.57, 0.17),
            (0.35, 0.53),
            (0.51, 0.53),
            (0.41, 0.83),
            (0.68, 0.42),
            (0.53, 0.42),
        ]
        symbol_shapes = [[(x * dimension, y * dimension) for x, y in polygon]]
    else:
        symbol_shapes = [
            [(0.34, 0.32), (0.46, 0.32), (0.46, 0.68), (0.34, 0.68)],
            [(0.54, 0.32), (0.66, 0.32), (0.66, 0.68), (0.54, 0.68)],
        ]
        symbol_shapes = [
            [(x * dimension, y * dimension) for x, y in polygon]
            for polygon in symbol_shapes
        ]

    for y in range(dimension):
        for x in range(dimension):
            if any(point_in_polygon(x + 0.5, y + 0.5, polygon) for polygon in symbol_shapes):
                pixels[y * dimension + x] = (*symbol, 255)

    downsampled = []
    sample_count = scale * scale
    for y in range(size):
        for x in range(size):
            samples = [
                pixels[(y * scale + dy) * dimension + (x * scale + dx)]
                for dy in range(scale)
                for dx in range(scale)
            ]
            alpha_sum = sum(sample[3] for sample in samples)
            alpha = (alpha_sum + sample_count // 2) // sample_count
            color = (
                tuple(
                    (sum(sample[channel] * sample[3] for sample in samples) + alpha_sum // 2)
                    // alpha_sum
                    for channel in range(3)
                )
                if alpha_sum
                else (0, 0, 0)
            )
            downsampled.append(
                (*color, alpha)
            )
    return downsampled


def encode_bmp_icon(size, pixels):
    xor_bitmap = bytearray()
    and_row_size = ((size + 31) // 32) * 4
    and_bitmap = bytearray(and_row_size * size)

    for y in range(size - 1, -1, -1):
        for x in range(size):
            red, green, blue, alpha = pixels[y * size + x]
            xor_bitmap.extend((blue, green, red, alpha))
            if alpha < 128:
                row = size - 1 - y
                and_bitmap[row * and_row_size + x // 8] |= 1 << (7 - x % 8)

    image_size = len(xor_bitmap) + len(and_bitmap)
    header = struct.pack(
        "<IiiHHIIiiII",
        40,
        size,
        size * 2,
        1,
        32,
        0,
        image_size,
        0,
        0,
        0,
        0,
    )
    return header + xor_bitmap + and_bitmap


def encode_ico(active):
    images = [(size, encode_bmp_icon(size, draw_icon(size, active))) for size in SIZES]
    directory = bytearray(struct.pack("<HHH", 0, 1, len(images)))
    offset = 6 + len(images) * 16
    for size, image in images:
        directory.extend(
            struct.pack(
                "<BBBBHHII",
                size if size < 256 else 0,
                size if size < 256 else 0,
                0,
                0,
                1,
                32,
                len(image),
                offset,
            )
        )
        offset += len(image)
    return bytes(directory) + b"".join(image for _, image in images)


def write_preview(path, size, pixels):
    background = (248, 248, 248)
    rgb = bytearray()
    for red, green, blue, alpha in pixels:
        for channel, backdrop in zip((red, green, blue), background):
            rgb.append((channel * alpha + backdrop * (255 - alpha) + 127) // 255)
    path.write_bytes(f"P6\n{size} {size}\n255\n".encode("ascii") + rgb)


def validate_ico(data):
    reserved, image_type, count = struct.unpack_from("<HHH", data)
    if (reserved, image_type, count) != (0, 1, len(SIZES)):
        raise ValueError("Invalid ICO header")
    for index, expected_size in enumerate(SIZES):
        width, height, _, _, planes, bit_count, byte_count, offset = struct.unpack_from(
            "<BBBBHHII", data, 6 + index * 16
        )
        if (width, height, planes, bit_count) != (expected_size, expected_size, 1, 32):
            raise ValueError(f"Invalid ICO directory entry for {expected_size}px")
        if offset + byte_count > len(data):
            raise ValueError("ICO image data extends beyond file")


def main():
    assets = ROOT / "assets"
    previews = ROOT / "temp"
    assets.mkdir(parents=True, exist_ok=True)
    previews.mkdir(parents=True, exist_ok=True)

    for name, active in (("on", True), ("off", False)):
        ico = encode_ico(active)
        validate_ico(ico)
        (assets / f"icon_{name}.ico").write_bytes(ico)
        write_preview(previews / f"icon_{name}_preview.ppm", 48, draw_icon(48, active))


if __name__ == "__main__":
    main()