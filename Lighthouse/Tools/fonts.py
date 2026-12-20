"""Offline art tool. Run only to refresh the two reviewed glyph sheets."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

for name, base, cell in [('title', 126, 168), ('ui', 56, 80)]:
    source = Path('Standalone', name + '.ttf')
    # Match raylib's requested height from ascent to descent, including descenders.
    em = ImageFont.truetype(source, 1000)
    face = ImageFont.truetype(source, round(1000*base / sum(em.getmetrics())))
    sheet = Image.new('L', (16*cell, 6*cell))
    canvas = ImageDraw.Draw(sheet)
    advances = bytearray()
    for i in range(95):
        char = chr(32+i)
        pad = (cell-base)//2
        left, top, right, bottom = face.getbbox(char)
        if min(left,top)+pad < 2 or max(right,bottom)+pad > cell-2:
            raise ValueError(f'Glyph outside cell: {char}')
        canvas.text((i%16*cell+pad, i//16*cell+pad), char, font=face, fill=255)
        advances.append(round(face.getlength(char)))
    image = Image.new('LA', sheet.size, (255,0))
    image.putalpha(sheet)
    image.save(source.with_suffix('.png'))
    source.with_suffix('.widths').write_bytes(advances)
