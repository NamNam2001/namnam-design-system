"""Generate LVGL faces for the chatbot. See README.md for source files and tools."""
from pathlib import Path
import re
from subprocess import check_output, run
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont

work = Path("node_modules/t5d")


def convert(name, folder, size, source, axes, ranges):
    instance = work / f"{name}.ttf"
    instantiateVariableFont(TTFont(work / source), axes).save(instance)
    output = Path(f"ui-embedded/{folder}/{name}.c")
    run(["node", work / "node_modules/lv_font_conv/lv_font_conv.js",
         "--font", instance.as_posix(), "--size", str(size), "--bpp", "4", "--format", "lvgl",
         "-r", ranges, "--no-kerning", "--no-compress", "--lv-font-name", name,
         "-o", output.as_posix()], check=True)
    source = re.sub(r'(/\* U\+[0-9A-Fa-f]+) ".*?" \*/', r'\1 */', output.read_text(encoding="utf8"))
    source = "\n".join(line.rstrip() for line in source.splitlines()).rstrip() + "\n"
    output.write_text(source, encoding="ascii", newline="\n")
    bitmap = source.split("glyph_bitmap[] = {")[1].split("};")[0]
    print(name, bitmap.count("0x"), "bitmap bytes", source.count(".bitmap_index"), "descriptors")


text = check_output(["node", "tools/fonts/glyphs.mjs"], text=True).splitlines()[-1]
for size in (20, 22):
    convert(f"nn_font_chat_{size}", "widgets/bubble", size, "Montserrat.ttf", {"wght": 400}, text)

# Letters and punctuation that LVGL's built-in Montserrat lacks, at its Medium weight. They extend the
# built-in face for text that people wrote (nn_content_font), so Basic Latin is not stored twice.
extra = text.removeprefix("0x20-0x7E,")
for size in (18, 28):
    convert(f"nn_font_content_{size}", "widgets", size, "Montserrat.ttf", {"wght": 500}, extra)

# Material Symbols Rounded, lock and network_wifi at four strengths.
convert("nn_font_network_28", "app", 28, "Icons.ttf",
        {"wght": 500, "FILL": 0, "GRAD": 0, "opsz": 28}, "0xe899,0xebe4,0xebd6,0xebe1,0xe1ba")

# Assistant footer, app grid and controls. Match the approved rounded outlines.
convert("nn_font_desk_24", "app", 24, "Icons.ttf",
        {"wght": 500, "FILL": 0, "GRAD": 0, "opsz": 24},
        "0xe5c3,0xe5c4,0xf159,0xe3ab,0xebcc,0xe0c9,0xe5cb,0xe5cc,0xe5cd,0xe9b2,0xefd6,0xe8b8,0xe429,0xe04f,0xe050,0xe63e,0xe648")

# Filled square for the Chat Interrupt button.
convert("nn_font_chat_stop_24", "app", 24, "Icons.ttf",
        {"wght": 500, "FILL": 1, "GRAD": 0, "opsz": 24}, "0xe047")

# TV player and channel list: list, skip_previous, skip_next, swap_horiz, volume_up, volume_off, more_horiz, arrow_back,
# close, keyboard_arrow_up, keyboard_arrow_down, chevron_right, bedtime, calendar_month, brightness_medium, search, star.
convert("nn_font_media_28", "widgets", 28, "Icons.ttf",
        {"wght": 500, "FILL": 0, "GRAD": 0, "opsz": 28},
        "0xe896,0xe045,0xe044,0xe8d4,0xe050,0xe04f,0xe5d3,0xe5c4,0xe5cd,0xe316,0xe313,0xe5cc,0xef44,0xebcc,0xe3ab,0xe8b6,0xe838")

# Filled star for favourites and the bars that mark the running channel.
for size in (20, 28):
    convert(f"nn_font_media_fill_{size}", "widgets", size, "Icons.ttf",
            {"wght": 500, "FILL": 1, "GRAD": 0, "opsz": size}, "0xe838,0xe01d")
