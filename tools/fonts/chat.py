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

# Material Symbols Rounded, lock and network_wifi at four strengths.
convert("nn_font_network_28", "app", 28, "Icons.ttf",
        {"wght": 500, "FILL": 0, "GRAD": 0, "opsz": 28}, "0xe899,0xebe4,0xebd6,0xebe1,0xe1ba")
