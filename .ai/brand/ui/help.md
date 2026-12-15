# Liquid Glass UI System — Design Decisions, Host Changes & Setting Help

## 5 Core Design Decisions

1. **Ink-first, single-accent restraint**: Replace the heavy `#0d4431` green gradient header and green dots/borders with `#101216` (`--ink`) and `#16191f` (`--ink-2`) surfaces, `#eef2f8` (`--text`) typography, and a single `#0057ff` (`--blue`) / `#6ca8ff` (`--blue-2`) accent used strictly for active states, slider fill, and modified readouts.
2. **Strict 2-size type scale**: Lock every host UI to two type sizes (`12px` Geist for labels, controls, and tabular values; `10px` Geist/Doto for section headers, badges, and the single help line) with generous `16px` outer padding and `10px` card spacing.
3. **Simple-first 6-group hierarchy**: Unify all settings across Photoshop, Illustrator, and After Effects into six predictable groups—**Look**, **Shape**, **Light**, **Colour**, **Effects**, **Advanced**—so beginners only touch Look + 4 key sliders while optics and overrides stay tucked away.
4. **One-line contextual help everywhere**: Replace the 2-line clipped help box with a single, crisp `28px` status/help line anchored at the bottom of every UI that updates on hover/focus with plain-English explanations (no physics jargon).
5. **Compact Drawbot Studio in After Effects**: Shrink AE's Glass Studio from `420×640` to `420×280` (header + horizontal 4-card look strip + 4 key sliders + single help line) and let AE's native collapsible parameter groups handle the remaining controls cleanly below.

---

## Shortlist of Changes Per Host

### Photoshop (`photoshop/index.html`, `photoshop/index.js`, `photoshop/looks.js`)
- Remove the green gradient `.hdr`; replace with a flat `44px` `#101216` bar, small mark, `12px` title, pill version tag, and `i` button.
- Restyle look cards (`56px` tall, clean `8px` radius, subtle `1px solid rgba(255,255,255,0.06)` border, `#0057ff` active ring) and use pill buttons (`border-radius: 999px`) for `Make Glass` and `Refresh`.
- Reorganize `TABS` / `SECTIONS` into **Look** (strip + Quick adjust), **Shape** (Edge width, Edge softness, Merge, Dome, Thickness), **Light** (Direction, Shine, Edge glare, Main/Opposite light colour, Backlight), **Colour** (Brightness, Vividness, Tint, Iridescence), **Effects** (Drop shadow, Dim background, Inner glow, Stroke, Film grain, Flutes, Edge effects), **Advanced** (Dispersion, Fresnel, Sharp rim, Emboss, Rim line, Glass bending, Sheen).
- Replace jargon labels (see table below) and shorten all help strings to fit the single-line `#status` bar.
- Keep UXP-safe CSS only: `display: flex`, `rgba()`, `border-radius`, explicit margins instead of CSS grid or `backdrop-filter`.

### Illustrator (`illustrator/ui/panel.html`)
- Adopt the exact same `#101216` / `#16191f` palette, `#0057ff` / `#6ca8ff` accent, `Geist` + `Doto` typography, and pill `OK` / `Cancel` / `Refresh` buttons in the `420×640` WebView2 window.
- Use subtle `backdrop-filter: blur(12px)` only on the floating Save-Look overlay and active tab pill where glass actually helps depth.
- Sync `SECTIONS` with Photoshop's 6-group structure and expose the newer core parameters (42–61: Edge glare, Fresnel, Sharp rim, Dome, Iridescence, Flutes, Thickness) when ready.
- Replace the 2-line `-webkit-line-clamp: 2` `.help` box with a clean 1-line `#help` bar.

### After Effects & Premiere (`aftereffects/Source/GlassStudioUI.h`, `GlassStudioModel.h`, `GlassStudioHelp.h`, `GlassHost.h`)
- Reduce `studio::kHeight` from `640` to `280` (`420×280`) in Drawbot:
  - `40px` compact header (`Liquid Glass` + active look pill)
  - `84px` horizontal look strip (4 visible cards + prev/next arrows, no 12-card grid)
  - `120px` 4 key sliders (`Frost`, `Lens bend`, `Edge width`, `Shine`) with `#0057ff` fill, `#f7f8fa` thumb, and right-aligned tabular values
  - `32px` single-line help bar at the bottom
- Remove the 12-tab Drawbot switcher and interactive blob hero from Glass Studio; organize `kRows` in `GlassHost.h` into clean native AE topic groups (**Shape**, **Light**, **Colour**, **Effects**, **Motion & Overrides**, **Advanced**).
- Update `GlassStudioHelp.h` strings to match the plain-English table below.

---

## Complete Setting Reference (Union of All Hosts)

> Hosts key: **PS** = Photoshop, **AI** = Illustrator, **AE** = After Effects / Premiere Pro

### 1. Look
| Plain Name (Old Name) | Group | What it does | Tip & Starting Value | Hosts |
|---|---|---|---|---|
| **Look** | Look | A preset for the whole glass. Choose one to change the blur, bend, light and colour together. | Start with Apple Clear. | PS, AI, AE |
| **Frost** | Look | Blur seen through the glass. Raise it to soften detail and make text over the glass easier to read. | Try 16–24 for cards. | PS, AI, AE |
| **Lens bend** *(was: Lens)* | Look | Strength of the backdrop bend. Raise it to pull details farther out of place near the edge. | Try 60–80 for a glassy rim. | PS, AI, AE |
| **Edge width** | Look | Width of the curved rim. Raise it to spread the bend and highlights farther into the shape. | Try 16 for buttons. | PS, AI, AE |
| **Shine** | Look | Strength of the edge highlights. Raise it for brighter reflections and a more polished rim. | Try 0.75 for crisp glass. | PS, AI, AE |

### 2. Shape
| Plain Name (Old Name) | Group | What it does | Tip & Starting Value | Hosts |
|---|---|---|---|---|
| **Edge softness** *(was: Splay)* | Shape | How gradually the rim curves into the middle. Raise it for a gentler bend across more of the glass. | Start at 30. | PS, AI, AE |
| **Merge** | Shape | Merge distance between shapes. Raise it to bridge wider gaps and round the joins. | Try 24. At 0, gaps stay open. | PS, AI, AE |
| **Full-shape lens** *(was: Dome)* | Shape | How much the middle bulges. Raise it to bend the backdrop across the whole shape like a drop. | Try 0.5 for a bubble. | PS, AE |
| **Side thickness** *(was: Thickness)* | Shape | Depth of the visible side wall. Raise it to make the glass look like a thicker slab. | Try 8–20. At 0, it stays thin. | PS, AE |
| **Side angle** *(was: Thickness angle)* | Shape | Direction of the visible side wall. Raise it to rotate the wall clockwise around the edge. | Try 135° for bottom-right. | PS, AE |
| **Shape** | Shape | Outline of the built-in glass. Choose a rounded rectangle for a card or an ellipse for a drop. | Use a pill for buttons. | AE |
| **Center** | Shape | Position of the built-in shape. Raise X to move it right or Y to move it down. | Start at 50%, 50% for the middle. | AE |
| **Width** | Shape | Horizontal size of the built-in shape. Raise it to widen the glass from the middle. | Try 800 px for a card. | AE |
| **Height** | Shape | Vertical size of the built-in shape. Raise it to make the glass taller from the middle. | Try 120 px for a lower third. | AE |
| **Corner radius** | Shape | Roundness of a rectangle’s corners. Raise it to round them further. | Try 0 px for square corners or 80 px for soft cards. | AE |
| **Rotation** | Shape | Tilt of the built-in shape. Raise it to turn the glass clockwise around its center. | Start at 0° for level UI. | AE |
| **Shape from layer** | Shape | Layer that supplies the glass outline. Pick a layer to see glass in its visible shape. | Use a logo, shape or text layer. | AE |
| **Clip to layer alpha** *(was: Use clip alpha as shape)* | Shape | Uses the current layer’s transparency as the glass outline. Turn it on to follow a logo or keyed subject. | Use a clean cutout. | AE |
| **Backdrop layer** | Shape | Layer seen through the glass. Pick a different layer to change the image the glass bends and blurs. | Use for custom comps. | AE |
| **Add second shape** | Shape | Shows a second built-in outline. Turn it on to reveal another piece of glass that can merge with the first. | Use for two drops. | AE |
| **Second shape (Shape / Center / Width / Height / Radius / Rotation)** | Shape | Controls the second outline. Move, resize, round or rotate it to change how it meets the first. | Try a 300 px ellipse. | AE |
| **Merge text letters** *(was: Liquid letters)* | Shape | Joins nearby letters with glass bridges. Turn it on for a flowing wordmark. | Leave it off for crisp titles. | AE |
| **Additional shape layers (Layer 2–8)** | Shape | Extra layer slots for glass outlines. Fill more slots to add more pieces to the same glass group. | Use for multi-part designs. | AE |
| **Brightness threshold** *(was: Threshold)* | Shape | Brightness needed to become glass. Raise it to restrict the glass to brighter parts of the image. | Start at 0.50. | AE |
| **Threshold softness** *(was: Softness)* | Shape | Fade around the brightness cutoff. Raise it for smoother transitions between glass and clear areas. | Use 0 for a hard edge. | AE |
| **Invert brightness** *(was: Invert)* | Shape | Flips which brightness areas become glass. Turn it on to put glass over dark areas. | Use for dark silhouettes. | AE |

### 3. Light
| Plain Name (Old Name) | Group | What it does | Tip & Starting Value | Hosts |
|---|---|---|---|---|
| **Light direction** *(was: Direction)* | Light | Direction the main light comes from. Raise the angle to move the bright side clockwise. | Try −45° for top-left. | PS, AI, AE |
| **Light follows motion** | Light | Links light direction to movement. Turn it on to make the highlight swing as the glass changes course. | Use on moving drops. | AE |
| **Edge glare** | Light | Bright spots along the rim. Raise it to make them stand out more. | Try 0.8 for a bright, glossy rim. | PS, AE |
| **Glare focus** | Light | How concentrated the bright spots are. Raise it to tighten the glare into two sharper highlights. | Try 0.35 for a soft wash. | PS, AE |
| **Glare reach** *(was: Glare size)* | Light | How far the glare fades into the glass. Raise it to spread the highlight farther from the rim. | Try 18–30 for cards. | PS, AE |
| **Main light colour** | Light | Hue of the main reflection. Pick a warmer or cooler colour to shift the bright side of the rim. | Start with white. | PS, AE |
| **Opposite light colour** | Light | Hue of the reflection across from the main light. Pick a different colour to tint that side of the rim. | Try #99ccff. | PS, AE |
| **Edge backlight** *(was: Backlight)* | Light | Coloured light just inside the rim. Raise it to bring out the outline on a dark backdrop. | Try 0.3–0.6. | PS, AE |

### 4. Colour
| Plain Name (Old Name) | Group | What it does | Tip & Starting Value | Hosts |
|---|---|---|---|---|
| **Brightness** | Colour | Lightness of the image through the glass. Raise it to brighten the glass. | Try 0.06 for a lift or −0.45 for smoked glass. | PS, AI, AE |
| **Vividness** | Colour | Strength of backdrop colours through the glass. Raise it for richer colours or lower it for a muted look. | Start at 1.2. | PS, AI, AE |
| **Tint colour** | Colour | Colour mixed into the glass. Pick another swatch to change the cast across the whole shape. | Try #bfe6ff for ice. | PS, AI, AE |
| **Tint amount** | Colour | Strength of the chosen tint. Raise it to make that colour more visible through the glass. | Try 0.2–0.35 for a light tint. | PS, AI, AE |
| **Rainbow sheen** *(was: Iridescence)* | Colour | Shifting rainbow colour along the rim. Raise it for stronger soap-bubble colours. | Start at 0.25 for a subtle shimmer. | PS, AE |
| **Rainbow width** *(was: Iridescence size)* | Colour | Width of the rainbow band. Raise it to spread the colour farther in from the edge. | Try 10 for a slim band. | PS, AE |

### 5. Effects
| Plain Name (Old Name) | Group | What it does | Tip & Starting Value | Hosts |
|---|---|---|---|---|
| **Shadow darkness** *(was: Drop shadow → Darkness)* | Effects | Strength of the drop shadow. Raise it for a darker shadow and more separation from the backdrop. | Start at 0.2. | PS, AI, AE |
| **Shadow blur** *(was: Drop shadow → Softness)* | Effects | Softness of the shadow edge. Raise it to spread the shadow and soften its outline. | Try 24 for a floating card. | PS, AI, AE |
| **Shadow drop** *(was: Drop shadow → Drop)* | Effects | Vertical offset of the shadow. Raise it to move the shadow down and make the glass feel lifted. | Try 8–12. | PS, AI, AE |
| **Backdrop dim** *(was: Dim background → Amount)* | Effects | Darkening around the glass. Raise it to quiet the surrounding image and make the shape stand out. | Try 0.25 on a busy photo. | PS, AI, AE |
| **Dim spread** *(was: Dim background → Spread)* | Effects | Reach of the dark halo. Raise it to darken a wider area around the glass. | Try 40 for a soft fade. | PS, AI, AE |
| **Inner glow** *(was: Inner glow → Amount)* | Effects | Light along the inside edge. Raise it to make that edge glow more strongly. | Try 0.25–0.4 for frosted depth. | PS, AI, AE |
| **Inner glow size** *(was: Inner glow → Size)* | Effects | Width of the glow inside the edge. Raise it to let the glow reach farther toward the middle. | Try 12–20 for soft edges. | PS, AI, AE |
| **Inner glow colour** *(was: Glow colour)* | Effects | Hue of the light inside the edge. Pick another colour to change the glow. | Try white for frost or #ccf2ff for ice. | PS, AI, AE |
| **Inner glow blend** *(was: Blend mode)* | Effects | How the glow mixes with the glass beneath it. Choose Screen to brighten, Add for more punch or Overlay for contrast. | Start with Screen. | PS, AI, AE |
| **Stroke width** *(was: Stroke → Width)* | Effects | Thickness of the border inside the outline. Raise it for a bolder edge. | Try 1 for a fine line. At 0, it disappears. | PS, AI, AE |
| **Stroke fill** *(was: Stroke → Fill)* | Effects | How colour runs along the border. Choose Solid for one colour or Gradient for a fade between two ends. | Use Gradient for a lit rim. | PS, AI, AE |
| **Stroke colour** *(was: Stroke → Colour)* | Effects | Colour of the solid border or the start of its fade. Pick another swatch to change that part of the rim. | Try white. | PS, AI, AE |
| **Stroke opacity** *(was: Stroke → Opacity)* | Effects | Visibility of the solid border or the start of its fade. Raise it to make the line more visible. | Try 0.7 for a crisp edge. | PS, AI, AE |
| **Stroke end colour** *(was: End colour)* | Effects | Colour at the far end of a gradient border. Pick another swatch to change where the border fade ends. | Try a cool blue. | PS, AI, AE |
| **Stroke end opacity** *(was: End opacity)* | Effects | Visibility at the far end of a gradient border. Raise it to show more of that end. | Try 0.1–0.2 for a soft fade. | PS, AI, AE |
| **Stroke angle** *(was: Angle)* | Effects | Direction of the gradient along the border. Raise it to rotate the starting colour clockwise. | Try −45° for a lit top-left. | PS, AI, AE |
| **Film size** | Effects | Film format used to size the grain. Choose a smaller format for coarser, more visible grain. | Start with 35 mm. | PS, AI |
| **Grain amount** *(was: Film grain → Amount)* | Effects | Strength of the speckled texture. Raise it to see more texture across the glass. | Try 0.12–0.3 for a tactile finish. | PS, AI, AE |
| **Grain size** *(was: Film grain → Size)* | Effects | Size of the grain specks. Raise it for larger, coarser texture. | Try 1.2–1.5 for fine grain. | PS, AI, AE |
| **Reeded flutes** *(was: Flutes)* | Effects | Strength of the ribbed glass pattern. Raise it to make each rib bend the image more strongly. | Try 0.5 for a ribbed panel. | PS, AE |
| **Flute width** | Effects | Width of each rib. Raise it for wider, fewer bands across the glass. | Try 24 for medium ribs or 10 for fine stripes. | PS, AE |
| **Flute angle** | Effects | Direction of the ribs. Raise the angle to rotate the stripes across the glass. | Use 0° for vertical ribs. | PS, AE |
| **Edge effects** | Effects | Layer styling for the source outline. Open it to add strokes, glows or shadows that follow the shape. | Use for exact outlines. | PS, AI |
| **Wobble** | Effects | Amount the outline waves on its own. Raise it to make the edge sway farther in and out. | Try 10–25 for gentle motion. | AE |
| **Wobble speed** | Effects | Pace of the edge waves. Raise it to make the outline wobble more often. | Try 1.0 for calm motion. | AE |
| **Liquid motion** *(was: Liquid)* | Effects | Movement that makes glass act like a drop. Turn it on to see stretching and ripples when the layer moves. | Use on animated glass. | AE |
| **Motion strength** *(was: Liquid amount)* | Effects | Overall intensity of liquid motion. Raise it for more visible stretching and sloshing. | Start at 100%. | AE |
| **Thickness (fluid)** *(was: Viscosity)* | Effects | How much the glass resists sloshing. Raise it for smoother settling with less bounce. | Try 45 for a water-like feel. | AE |
| **Spring back** *(was: Surface tension)* | Effects | Speed the glass returns to shape after moving. Raise it for a quicker snap back. | Try 50 for a balanced bounce. | AE |
| **Motion stretch** *(was: Stretch)* | Effects | Elongation along the direction of travel. Raise it to make moving glass longer and narrower. | Try 30 for a gentle stretch. | AE |
| **Trailing lag** *(was: Tail)* | Effects | How far the back edge trails in motion. Raise it for a longer, drop-shaped tail. | Start at 40. | AE |
| **Edge ripples** *(was: Ripples)* | Effects | Small waves along the edge as the glass settles. Raise it to make the waves more visible. | Try 25 for subtle ripples. | AE |

### 6. Advanced
| Plain Name (Old Name) | Group | What it does | Tip & Starting Value | Hosts |
|---|---|---|---|---|
| **Rainbow edge** *(was: Dispersion)* | Advanced | Colour separation at the curved edge. Raise it to see stronger rainbow fringes around bent details. | Start at 20. | PS, AI, AE |
| **Edge Fresnel** *(was: Fresnel)* | Advanced | White highlight on the outer rim. Raise it to make the very edge brighter. | Try 0.35–0.6 for a luminous rim. | PS, AE |
| **Clear rim** *(was: Sharp rim)* | Advanced | How much detail stays sharp at a frosted edge. Raise it to see a clearer rim around a blurred centre. | Try 0.85 with Frost on. | PS, AE |
| **Edge bevel** *(was: Emboss)* | Advanced | Light and dark shading on the curved rim. Raise it to make the edge look more raised. | Start at 0.32. | PS, AI, AE |
| **Rim line** | Advanced | Width of the thin bright outline. Raise it to make the rim line thicker and easier to see. | Try 1.2 for a fine edge. | PS, AI, AE |
| **Refractive index** *(was: IOR / Glass type)* | Advanced | How strongly the glass material bends the image. Raise it for a stronger bend at the rim. | Try 1.5 for ordinary glass. | PS, AI, AE |
| **Surface sheen** *(was: Sheen)* | Advanced | Soft reflection across the curved rim. Raise it to make that reflection brighter. | Try 0.3 for a matte edge. | PS, AI, AE |
| **Layer overrides (Layer 1–8)** | Advanced | Separate glass settings for one layer. Enable a slot to give its shape its own bulge, bend, frost or tint. | Try frosting one shape. | AE |

### Shape context
| Plain Name (Old Name) | Group | What it does | Tip & Starting Value | Hosts |
|---|---|---|---|---|
| **Liquid merge** | Shape | Joins nearby shapes with a flowing bridge. Turn it on to fuse the glass across small gaps. | Use Merge distance for wider gaps. | PS, AI |
| **Source Override** | Shape | Separate glass settings for the selected shape. Turn it on to change its bulge, bend, frost or tint. | Try frosting just one shape. | PS, AI |
| **Source Bulge** | Shape | Curve of this shape’s glass. Raise it to make the middle swell and bend the backdrop like a drop. | Try 0.5. | PS, AI |
| **Source Lens** | Shape | Strength of the backdrop bend in this shape. Raise it to pull details farther out of place. | Try 60 for a visible bend. | PS, AI |
| **Source Frost** | Shape | Blur seen through this shape. Raise it to soften the backdrop here and keep nearby shapes clear. | Try 16 for a frosted look. | PS, AI |
| **Source Tint colour** | Shape | Colour mixed into this shape. Pick another swatch to change its tint. | Try #bfe6ff for ice. | PS, AI |
| **Source Tint amount** | Shape | Strength of this shape’s tint. Raise it to make the chosen colour more visible here. | Try 0.2 for a light tint. | PS, AI |
