# Chatbot font assets

These LVGL faces use 4-bit coverage without compression and kerning. They run with LVGL's default bitmap-font configuration.

| Face | Source and instance | Glyphs |
|---|---|---|
| `nn_font_clock_88` | Montserrat 9.000, weight 600, 88 px | ASCII digits and colon. Map the ten digit code points to their OpenType `tnum` alternates before conversion. |
| `nn_font_lunar_vi_16` | Montserrat 9.000, weight 400, 16 px | Basic Latin and the precomposed letters in the Vietnamese lunar caption, leap marker and unavailable message. |
| `nn_font_weather_24` and `nn_font_weather_28` | Material Symbols Rounded 2.978, weight 500, fill 0, grade 0, optical size matching each bitmap size | `node tools/fonts/glyphs.mjs --weather-icons` prints the range. The Foundations gallery uses the 24 px outlines. |

Use FontTools to pin the variable axes with `fontTools.varLib.instancer.instantiateVariableFont`. For the clock, apply the `tnum` single-substitution mapping to the Unicode cmap entries for `0` through `9`, and verify the resulting ten horizontal advances are equal. The generated files record the `lv_font_conv` 1.5.3 arguments, including the caption's range. Keep the Unicode code point labels in generated comments and omit literal accented characters there for the design lint.

The source fonts and licenses come from [Montserrat](https://github.com/google/fonts/tree/main/ofl/montserrat) and [Material Symbols](https://github.com/google/material-design-icons/tree/master/variablefont). [Montserrat's OFL](OFL-Montserrat.txt) and the [Material Symbols Apache license](LICENSE-Material-Symbols.txt) accompany the converted assets.
