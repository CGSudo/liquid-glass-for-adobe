# Rebuild the Liquid Glass Keynote template

**Every value, layer by layer:** [Exact settings](keynote-settings.md), generated from the saved project.

Build the template with Liquid Glass for Adobe by CGSudo. The supplied template was tested in After Effects 2027 on Windows. Install the plug-in, Inter Tight SemiBold and Inter Medium before you start.

![White headline, four glass icons and a glass tab bar over a multicolour wallpaper](../img/keynote.jpg)

1. **Create the comp.** Choose **Composition > New Composition**. Name it `Liquid Glass - Keynote`. Set Width and Height to **1920 × 1080**, Pixel Aspect Ratio to **Square Pixels**, Frame Rate to **30 fps**, Duration to **6 s**, and Background Color to **black**.

2. **Build the drifting wallpaper.** Choose **Layer > New > Solid**. Name it `wallpaper`, set it to black and click **Make Comp Size**. Apply **Effect > Generate > 4-Color Gradient**. Keyframe the four Point properties in Effect Controls with the coordinates below. Keep their motion linear. Set the corresponding Color properties to the RGB values shown. For exact normalized colour input, Alt-click a Color stopwatch and enter `[red, green, blue, 1]` with the three numbers substituted.

   | Point | Position at 0 s | Position at 6 s | RGB |
   | --- | --- | --- | --- |
   | 1 | (260, 160) | (560, 380) | (0.98, 0.32, 0.62) |
   | 2 | (1700, 120) | (1420, 300) | (0.24, 0.42, 1) |
   | 3 | (220, 1000) | (520, 820) | (1, 0.62, 0.18) |
   | 4 | (1700, 980) | (1380, 760) | (0.46, 0.18, 0.95) |

   The last point keys sit at the comp end. If the time indicator stops at the last visible frame, temporarily extend the comp and wallpaper layer. Place the keys at **6 s**, then restore the duration and layer end.

3. **Darken the edges.** Add another black, comp-size solid named `vignette` above `wallpaper`. Apply **Effect > Generate > Gradient Ramp**. Set **Ramp Shape** to **Radial Ramp**. Set **Start of Ramp** to **(960, 500)** and **Start Color** to white **(1, 1, 1)**. Set **End of Ramp** to **(2360, 500)** and **End Color** to **(0.12, 0.10, 0.16)**. Use the same colour entry method as for the wallpaper. Set the layer's blending mode to **Multiply** in the Timeline. Press **F4** if the Modes column is hidden.

4. **Set the type.** With the Horizontal Type tool, click once for each line to create point text. Use **Window > Character** for font, size, tracking and white fill. Use **Window > Paragraph** to centre-align the text. Set each layer's **Transform > Position**.

   | Layer | Text | Font | Size | Tracking | Position |
   | --- | --- | --- | --- | --- | --- |
   | `headline` | Liquid Glass. | Inter Tight SemiBold | 150 px | −35 | (960, 290) |
   | `subhead` | A new material for After Effects. | Inter Medium | 46 px | −5 | (960, 370) |

5. **Build the glass icons.** Use **Layer > New > Shape Layer** for each tile. Add a Rectangle and a Fill from the **Contents > Add** menu. Make each fill white and each rectangle **190 × 190 px** with **Roundness 52**. Keep the path centred on the layer origin. Name the layers `icon 1` through `icon 4`. Set their layer Positions, from left to right, to **(600, 640)**, **(840, 640)**, **(1080, 640)** and **(1320, 640)**.

   In the grouped light setup, the glass lives on ONE full-frame adjustment layer named "Liquid Glass"; art layers are set to 0% opacity and are picked in "Shape from layer" / "Layer 2..8" (Liquid layers group); shapes closer than Merge px fuse into one liquid body. Dropping the effect on a shape/text layer converts it automatically (or adds it to an existing group).

   The Keynote script gives each icon and the tab bar its own adjustment. To match it, create a white comp-size solid immediately above each icon. Name it `icon 1 glass` through `icon 4 glass` and enable its **Adjustment Layer** switch in the Timeline. Apply **Effect > CGSudo > Liquid Glass** to each adjustment. Set **Shape from layer** to the matching icon and set that icon's layer **Opacity** to **0%**. Leave **Layer 2..8** empty. In **Effect Controls**, set these values on each icon adjustment. Leave other controls at their defaults.

   | Control | Value |
   | --- | --- |
   | Edge width | 26 |
   | Lens | 90 |
   | Frost | 6 |
   | Shine | 1 |
   | Dispersion | 30 |
   | Liquid motion > Liquid | On |
   | Liquid motion > Viscosity | 65 |
   | Liquid motion > Stretch | 18 |
   | Liquid motion > Tail | 45 |
   | Liquid motion > Ripples | 8 |

6. **Make the tab bar.** Add a shape layer named `tab bar` at **(960, 930)**. Give it a centred white rectangle, **820 × 104 px**, with **Roundness 52**. Place a white comp-size solid named `tab bar glass` immediately above it and turn on its **Adjustment Layer** switch. Apply **Effect > CGSudo > Liquid Glass**, pick `tab bar` in **Shape from layer** and set the art layer's **Opacity** to **0%**. On the effect set **Edge width 22**, **Frost 14** and **Shine 0.9**. Leave the other controls at their defaults.

7. **Add the glyphs and labels.** Create a shape layer for each glyph. Add its paths under **Contents** with the fill or stroke shown. Pick the matching icon in **Parent & Link** before entering the glyph's local Position. Move all glyphs above every glass adjustment.

   | Layer | Shape and appearance | Parent | Position after parenting |
   | --- | --- | --- | --- |
   | `glyph 1` | Ellipse **64 × 64 px**, white fill | `icon 1` | (0, 0) |
   | `glyph 2` | Polystar with Type **Polygon**, **3** Points, Outer Radius **42**, Outer Roundness **20**, Rotation **90°**, white fill | `icon 2` | (6, 0) |
   | `glyph 3` | Ellipse **84 × 84 px**, white Stroke Width **12**, no fill | `icon 3` | (0, 0) |
   | `glyph 4` | Rectangles **18 × 84 px** and **84 × 18 px**, both with Roundness **9**, sharing a white fill | `icon 4` | (0, 0) |

   Create centre-aligned white point text named `tab labels`. Set **Inter Medium**, **30 px**, Tracking **10** and Position **(960, 941)**. Use the text below, with eight spaces between labels. Move this layer to the top. Under it, stack glyphs 4 through 1, then the tab bar pair, then icon pairs 4 through 1. Keep each adjustment above its art and the subhead and headline just above the vignette.

   ```text
   Home        Browse        Radio        Library
   ```

8. **Keyframe the entrance.** Move to the start time, enter the start value and click the property stopwatch. Move to the end time and enter the end value. Times are in seconds. For times between frames, use the nearest frame when working by hand. The script preserves the authored subframe times. Each icon rises 320 px over 0.7 s, with starts staggered by 0.14 s. Each glyph fades in over 0.6 s, with the same stagger.

   | Layer | Property | Start time | Start value | End time | End value |
   | --- | --- | --- | --- | --- | --- |
   | `headline` | Position | 0.10 | (960, 320) | 1.30 | (960, 290) |
   | `headline` | Opacity | 0.10 | 0% | 1.10 | 100% |
   | `subhead` | Position | 0.45 | (960, 394) | 1.65 | (960, 370) |
   | `subhead` | Opacity | 0.45 | 0% | 1.45 | 88% |
   | `icon 1` | Position | 0.60 | (600, 960) | 1.30 | (600, 640) |
   | `icon 2` | Position | 0.74 | (840, 960) | 1.44 | (840, 640) |
   | `icon 3` | Position | 0.88 | (1080, 960) | 1.58 | (1080, 640) |
   | `icon 4` | Position | 1.02 | (1320, 960) | 1.72 | (1320, 640) |
   | `glyph 1` | Opacity | 1.00 | 0% | 1.60 | 100% |
   | `glyph 2` | Opacity | 1.14 | 0% | 1.74 | 100% |
   | `glyph 3` | Opacity | 1.28 | 0% | 1.88 | 100% |
   | `glyph 4` | Opacity | 1.42 | 0% | 2.02 | 100% |
   | `tab bar` | Position | 1.50 | (960, 990) | 2.40 | (960, 930) |
   | `tab bar glass` | Opacity | 1.50 | 0% | 2.20 | 100% |
   | `tab labels` | Position | 1.50 | (960, 1001) | 2.40 | (960, 941) |
   | `tab labels` | Opacity | 1.70 | 0% | 2.40 | 100% |

   For each entrance pair, select its keys and choose **Animation > Keyframe Assistant > Easy Ease**. Then use **Animation > Keyframe Velocity** to set speed to **0** at both keys. Set influence to **33%** at the first key and **80%** at the last key, on both sides where editable. Keep the icon and tab bar art at **0% Opacity**. Turn on the comp's **Hide Shy Layers** switch to match the script. Preview the entrance to see the icons stretch as they rise.

## Or run the script

With Liquid Glass installed, choose **File > Scripts > Run Script File...** and select [LiquidGlass-Keynote.jsx](https://github.com/CGSudo/liquid-glass-for-adobe/raw/main/aftereffects/templates/LiquidGlass-Keynote.jsx). It builds the comp in your open project in one undo step. To open the supplied project directly, use [LiquidGlass-Keynote.aep](https://github.com/CGSudo/liquid-glass-for-adobe/raw/main/aftereffects/templates/LiquidGlass-Keynote.aep) in After Effects 2027 or later.
