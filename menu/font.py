"""Writes font.h from Pillow's built-in font (Aileron, CC0): 1 bit per pixel, 40 rows per letter,
each row in as few bytes as the letter needs."""
from PIL import Image, ImageDraw, ImageFont

font = ImageFont.load_default(34)
bits, widths, starts = [], [], []
for code in range(32, 128):
    ch = "O" if code == 127 else chr(code)
    width = round(font.getlength(ch))
    assert width <= 32, ch
    im = Image.new("L", (32, 40))
    draw = ImageDraw.Draw(im)
    draw.text((0, -4), ch, 255, font=font)
    if code == 127:  # O with a macron, which the font lacks
        draw.rectangle((width // 2 - 6, 0, width // 2 + 5, 2), 255)
    box = im.getbbox()
    assert ch == " " or box and box[3] <= 40 and font.getbbox(ch)[3] <= 44, ch
    px = im.load()
    rows = [sum(1 << x for x in range(32) if px[x, y] > 110) for y in range(40)]
    size = (max(rows).bit_length() + 7) // 8
    starts.append(len(bits))
    widths.append(width)
    for r in rows:
        bits += r.to_bytes(size, "little")
starts.append(len(bits))
kanji = []  # the seal: 48x48 pixels each, bit after bit
seal = ImageFont.truetype("C:/Windows/Fonts/YuGothB.ttc", 46)
for ch in "\u6028\u970a":
    im = Image.new("L", (48, 48))
    ImageDraw.Draw(im).text((24, 24), ch, 255, font=seal, anchor="mm")
    on = [v > 120 for v in im.tobytes()]
    assert 300 < sum(on) < 1500, ch
    kanji += [sum(on[i + b] << b for b in range(8)) for i in range(0, len(on), 8)]
# Byte offset of a pixel in a 128x128 tile (64KB_R_X, 4 bytes, 16 pipes) is tile_x ^ tile_y.
def spread(v, bits):
    return sum((v >> a & 1) << b for a, b in bits)
tile_x = [spread(v, [(0, 2), (1, 3), (2, 7), (3, 8), (4, 9), (6, 10), (5, 11), (4, 13), (6, 15)]) for v in range(128)]
tile_y = [spread(v, [(0, 4), (1, 5), (2, 6), (3, 8), (4, 9), (5, 10), (6, 11), (3, 12), (6, 14)]) for v in range(128)]
with open("font.h", "w") as f:
    for kind, name, data in ("uint8_t", "font_width", widths), ("uint16_t", "font_start", starts), ("uint8_t", "font_bits", bits), ("uint8_t", "kanji_bits", kanji), ("uint16_t", "tile_x", tile_x), ("uint16_t", "tile_y", tile_y):
        f.write("static const %s %s[%d] = {%s};\n" % (kind, name, len(data), ",".join(map(str, data))))
