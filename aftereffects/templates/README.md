# Liquid Glass templates for After Effects

## Showcase (11 looks)

![Showcase comps](LiquidGlass-Showcase.png)

`LiquidGlass-Showcase.jsx` builds eleven comps: Green Discs, Glass Widget, Music Player, Liquid Merge, Bubble Pair (per-layer Override), Glass Bubble, Glass Mark, Fluted Glass, Glass Slabs 3D, Glass Ribbons and Launch Mark. `LiquidGlass-Showcase.aep` holds the same comps (After Effects 2027 or later). The step-by-step recipes are in `docs/templates/tutorials/showcase.md`. The marks use an original letter, not a brand logo.

## Keynote

![Keynote template, frame 100](LiquidGlass-Keynote.jpg)

An Apple keynote-style hero, 1920×1080, 6 s, 30 fps ([preview video](LiquidGlass-Keynote.mp4)):
- **Type:** Inter Tight SemiBold headline with tight tracking; Inter Medium subhead.
- **Wallpaper:** a four-colour field whose colour points drift slowly, so the light under the glass keeps moving.
- **Glass app icons:** four of them rise in one after another with **Liquid motion** on: each stretches as it rises and settles like a drop.
- **Glass tab bar:** with its labels on top.

Rendered in After Effects 2027 on Windows with Liquid Glass for After Effects. Cost: 4.8 GB peak and 102 CPU-seconds for the 6 s. The same kind of scene built the 0.8.0 way peaked at 13.4 GB and took 554 CPU-seconds.

### Use it
Install Liquid Glass for After Effects first. Then use either file:

| File | Works in | How |
|---|---|---|
| `LiquidGlass-Keynote.jsx` | any After Effects the plug-in supports | **File › Scripts › Run Script File…**, pick the file. It builds the comp in your open project (one undo step). |
| `LiquidGlass-Keynote.aep` | After Effects 2027 or later | Open it. Projects can't be opened in older versions, so use the script there. |

**Fonts:** Inter Tight and Inter are free (rsms.me/inter). Without them, After Effects substitutes another font.

### How it's built (the light set-up)
- **Glass layers:** each `… glass` layer is a full-frame adjustment layer carrying Liquid Glass, with **Shape from layer** pointing at the art below it.
- **Art layers:** `icon 1`…`icon 4` and `tab bar` sit at 0% opacity. They only lend their outline, and you can still select and move them.
- **Why it's light:** After Effects already hands an adjustment layer the picture below it, so no extra render is needed.
- **Fades:** go on the glass layer's opacity. Moves go on the art.
- **Glyphs:** parented to their icons.
- **Your own projects:** dropping Liquid Glass on a shape or text layer sets this up for you automatically.
