# Chatbot font assets

These LVGL faces use 4-bit coverage without compression and kerning. They run with LVGL's default bitmap-font configuration.

| Face | Source and instance | Glyphs |
|---|---|---|
| `nn_font_clock_88` | Montserrat 9.000, weight 600, 88 px | ASCII digits and colon. Map the ten digit code points to their OpenType `tnum` alternates before conversion. |
| `nn_font_lunar_vi_16` | Montserrat 9.000, weight 400, 16 px | Basic Latin and the precomposed letters in the Vietnamese lunar caption, leap marker and unavailable message. |
| `nn_font_weather_24` and `nn_font_weather_28` | Material Symbols Rounded 2.978, weight 500, fill 0, grade 0, optical size matching each bitmap size | `node tools/fonts/glyphs.mjs --weather-icons` prints the range. The Foundations gallery uses the 24 px outlines. |
| nn_font_chat_20 and nn_font_chat_22 | Montserrat 9.000, regular, 7-inch and 4.3-inch message bodies | All 240 glyphs from glyphs.mjs including all 134 Vietnamese letters. Speaker and chrome keep the host font. |
| nn_font_content_18 and nn_font_content_28 | Montserrat 9.000, weight 500, 18 and 28 px | What the built-in Montserrat Medium lacks: the 134 Vietnamese letters and 11 symbols, without Basic Latin. `nn_content_font()` adds them to the host face for media titles, channels and programmes. Other sizes use Chat 20 and Chat 22. |
| nn_font_desk_24 | Material Symbols Rounded, 500, fill 0, grade 0, optical size 24 | Assistant footer, Apps, calendar and quick controls. |
| nn_font_chat_stop_24 | Material Symbols Rounded, 500, fill 1, grade 0, optical size 24 | Filled Stop (U+E047) for Chat Interrupt. |
| nn_font_media_28 | Material Symbols Rounded, 500, fill 0, grade 0, optical size 28 | TV actions, drawer and popovers: 17 icons. |
| nn_font_media_fill_20 and nn_font_media_fill_28 | Material Symbols Rounded, 500, fill 1, grade 0, optical sizes 20 and 28 | Favourite star (U+E838) and the mark of the running channel (U+E01D). |
| nn_font_network_28 | Material Symbols Rounded, 500, fill 0, grade 0, optical size 28 | Lock and four network Wi-Fi strengths. |

Regenerate from the repo root with Python 3.11, FontTools and Node. Install the converter with
~~~sh
npm install --prefix node_modules/t5d lv_font_conv@1.5.3
~~~
Put the upstream Montserrat variable font and Material Symbols Rounded variable font in that directory as Montserrat.ttf and Icons.ttf respectively. Run **python tools/fonts/chat.py**. Input SHA-256 hashes are
~~~text
0f7b311b2f3279e4eef9b2f968bcdbab6e28f4daeb1f049f4f278a902bcd82f7  Montserrat.ttf
7e74e36533ccee12c2b81e75bfcf3ccf123d3bb7e7e46d65d94445f23db0c97c  Icons.ttf
~~~

| Face | Bitmap bytes | Estimated added flash on 32-bit LVGL |
|---|---:|---:|
| Chat 20 | 21,368 | 23.0 KiB |
| Chat 22 | 24,982 | 26.5 KiB |
| Content 18 | 13,317 | 14.4 KiB |
| Content 28 | 28,738 | 29.4 KiB |
| Desk 24 | 3,073 | 3.3 KiB |
| Network 28 | 1,300 | 1.4 KiB |

Estimates include 8-byte glyph descriptors (241 per text face), sparse indexes (110 bytes per text face), cmaps and font headers. Both message faces are linked for runtime mode switching. Confirm padding and LVGL configuration in the firmware map.

Use FontTools to pin the variable axes with `fontTools.varLib.instancer.instantiateVariableFont`. For the clock, apply the `tnum` single-substitution mapping to the Unicode cmap entries for `0` through `9`, and verify the resulting ten horizontal advances are equal. The generated files record the `lv_font_conv` 1.5.3 arguments, including the caption's range. Keep the Unicode code point labels in generated comments and omit literal accented characters there for the design lint.

The source fonts and licenses come from [Montserrat](https://github.com/google/fonts/tree/main/ofl/montserrat) and [Material Symbols](https://github.com/google/material-design-icons/tree/master/variablefont). [Montserrat's OFL](OFL-Montserrat.txt) and the [Material Symbols Apache license](LICENSE-Material-Symbols.txt) accompany the converted assets.
