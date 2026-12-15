# Liquid Glass showcase

Liquid Glass for Adobe by CGSudo. The saved project was tested in After Effects 2027 on Windows.

With Liquid Glass 0.9.0 or later installed, use **File › Scripts › Run Script File…** to build the numbered folders and examples below under **Liquid Glass showcase**. [Download the JSX generator](https://github.com/CGSudo/liquid-glass-for-adobe/raw/main/aftereffects/templates/LiquidGlass-Showcase.jsx)

The saved AEP opens in After Effects 2027 or later. [Download the AEP](https://github.com/CGSudo/liquid-glass-for-adobe/raw/main/aftereffects/templates/LiquidGlass-Showcase.aep) · [Exact settings reference](showcase-settings.md)

## How the glass examples are built
1. **Background:** most scenes use a solid with **Generate › 4-Color Gradient**. Some use shelves, foliage or an animated **Backdrop layer**. Colour and detail behind the glass make refraction visible.
2. **Glass shapes:** shape or text layers set to **0% Opacity**. They stay selectable and movable.
3. **Glass layer:** one full-frame **adjustment layer** named *Liquid Glass*, carrying the **Liquid Glass** effect. Pick the shapes in **Shape from layer** and **Layer 2…8**.
   - Use **+ Add layer** in Glass Studio to expose another picker, up to eight layers total. Shapes in the same effect can fuse as they approach within the **Merge** reach.
   - Turn on **Override** for a slot to give its layer its own **Bulge**, **Lens**, **Frost** and **Tint** while it shares the glass body.
   - For glass that **overlaps** without merging, use one glass layer per shape.
4. **Settings:** start from a look, then change the few values listed for each comp.
5. **Motion:** open **Controls › Effects** in each comp to adjust its sliders. The defaults animate when you preview the timeline. **Player progress**, **Build progress**, and **Reveal progress** have keyframes you can retime or scrub.

| Look | Shine | Lens | Dispersion | Frost | Vividness | Emboss | Edge glare | Glare focus | Glare size | Fresnel | Other |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Apple Clear | 1 | 60 | 25 | 0 | 1.15 | 0 | 0.9 | 0.35 | 30 | 0.4 | |
| Apple Frost | 1 | 50 | 20 | 18 | 1.2 | 0 | 0.8 | 0.3 | 24 | 0.35 | Sharp rim 0.85, Brightness 0.08 |
| Apple Dome | 0.6 | 120 | 40 | 0 | 1.1 | 0 | 1 | 0.6 | 20 | 0.6 | Dome 0.35, Sheen 0.3 |

## Composition index

### 00 Read me

- **00 READ ME** ? See what each folder teaches and where to find the Controls sliders.

### 01 Start here

- **01 Glass Bubble** ? Use a dome lens and thin-film iridescence to magnify the meadow. Try **Bubble bob (%)**.
- **01 Green Discs** ? Give each overlapping disc its own glass layer to keep both rims visible. Try **Disc drift (%)**.

### 02 Liquid merge & layers

- **02 Bubble Pair** ? Fuse two bubbles with Merge 24 and Liquid off. Layer 2 overrides Bulge, Lens, Frost and Tint. Try **Closest approach (px)**.
- **02 Liquid Merge** ? Watch three animated drops merge with Liquid on, using Viscosity 50, Stretch 25 and Ripples 15. Try **Merge cycle speed (%)**.
- **02 Multi-layer glass** ? One adjustment layer picks three shape layers. Scrub from 0 to 3 seconds to see them fuse, then continue to see them separate. Try **Motion amount (%)** and **Merge reach (px)**.
- **02 Per-layer override** ? The same motion and shared glass settings make the differences easy to see. Layer 2 has stronger **Bulge** and blue **Tint**. Layer 3 has extra **Frost**. Change their sliders under **Controls**, or toggle each **Override** on the glass effect.

### 03 Text

- **03 Glass Mark** ? Use editable type to reveal an amber and blue **Backdrop layer** against black. Try **Sweep speed (%)** and **Sweep travel (px)**.
- **03 Launch Mark** ? Reveal a frosted disc and settle an editable glass letter into it. Try **Reveal progress (%)**, **Settle amount (px)**, **Stripe speed (%)** and **Dispersion**.

### 04 Motion & UI

- **04 Glass Ribbons** ? Use stroked paths as glass outlines and animate their opposing motion with **Ribbon sway (%)**.
- **04 Glass Widget** ? Put weather text above a clear glass card and use **Weather drift (deg/s)** to animate the foliage behind it.
- **04 Music Player** ? Frost a card over drifting waves and scrub **Player progress (%)** to move the playhead.

### 05 3D & advanced

- **05 Fluted Glass** ? Watch a vase break into vertical slices behind a reeded cabinet door. Try **Vase travel (px)**, **Flute width (px)** and **Flute strength**.
- **05 Glass Slabs 3D** ? Assemble three frosted treads, then orbit the camera to see their depth. Try **Build progress (%)**, **Tread stagger (%)**, **Camera orbit (deg)** and **Thickness (px)**.

### 99 Support precomps

- **99 Launch Mark ? Stripe Backdrop** ? Feed moving bands into the glass letter?s hidden **Backdrop layer**. Try **Stripe travel (px)**.

The showcase uses an original letter for its marks. Swap in your own artwork.
