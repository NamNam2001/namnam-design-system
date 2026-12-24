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

# The other sizes of text that people wrote (nn_content_font), at Medium weight. Each face has every letter, plain and
# accented: a word that takes its letters from two faces shows two sizes when the firmware lacks one of them.
for size in (16, 18, 28):
    convert(f"nn_font_content_{size}", "widgets", size, "Montserrat.ttf", {"wght": 500}, text)

# Material Symbols Rounded, lock and network_wifi at four strengths.
convert("nn_font_network_28", "app", 28, "Icons.ttf",
        {"wght": 500, "FILL": 0, "GRAD": 0, "opsz": 28}, "0xe899,0xebe4,0xebd6,0xebe1,0xe1ba")

# Assistant footer, app grid and controls. Match the approved rounded outlines.
convert("nn_font_desk_24", "app", 24, "Icons.ttf",
        {"wght": 500, "FILL": 0, "GRAD": 0, "opsz": 24},
        "0xe5c3,0xe5c4,0xf159,0xe3ab,0xebcc,0xe0c9,0xe5cb,0xe5cc,0xe5cd,0xe9b2,0xefd6,0xe8b8,0xe429,0xe04f,0xe050,0xe63e,0xe648,0xea28,0xe338")

# The keys beside a running game: four arrows, and the bar of the two soft keys.
convert("nn_font_game_44", "app", 44, "Icons.ttf",
        {"wght": 500, "FILL": 0, "GRAD": 0, "opsz": 44}, "0xe316,0xe313,0xe314,0xe315,0xf108")

# Filled square for the Chat Interrupt button.
convert("nn_font_chat_stop_24", "app", 24, "Icons.ttf",
        {"wght": 500, "FILL": 1, "GRAD": 0, "opsz": 24}, "0xe047")

# TV player and channel list: list, skip_previous, skip_next, swap_horiz, volume_up, volume_off, more_horiz, arrow_back,
# close, chevron_right, bedtime, calendar_month, brightness_medium, search, star, playlist_play, autoplay, replay.
convert("nn_font_media_28", "widgets", 28, "Icons.ttf",
        {"wght": 500, "FILL": 0, "GRAD": 0, "opsz": 28},
        "0xe896,0xe045,0xe044,0xe8d4,0xe050,0xe04f,0xe5d3,0xe5c4,0xe5cd,0xe5cc,0xef44,0xebcc,0xe3ab,0xe8b6,0xe838,"
        "0xe05f,0xf6b5,0xe042")

# Filled star for favourites, the bars that mark the running channel, and history for the recent videos.
for size, icons in ((20, "0xe838,0xe01d,0xe889"), (28, "0xe838,0xe01d")):
    convert(f"nn_font_media_fill_{size}", "widgets", size, "Icons.ttf",
            {"wght": 500, "FILL": 1, "GRAD": 0, "opsz": size}, icons)

# The middle of the video player: replay_10, forward_10, pause, play_arrow.
convert("nn_font_media_fill_40", "widgets", 40, "Icons.ttf",
        {"wght": 500, "FILL": 1, "GRAD": 0, "opsz": 40}, "0xe059,0xe056,0xe034,0xe037")
