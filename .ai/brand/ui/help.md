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
| **Look** | Look | Applies a curated material preset (e.g. Clear, Frosted, Apple Clear) while keeping your shape's size settings. | Start with **Liquid Glass** or **Apple Clear**, then tweak Frost and Lens bend. | PS, AI, AE |
| **Frost** | Look | Blurs everything behind the glass, like frosted or sandblasted glass. | `0 px` for clear glass; `16–24 px` for frosted UI cards. | PS, AI, AE |
| **Lens bend** *(was: Lens)* | Look | Bends and magnifies the image behind the glass edge like a curved lens. | `60–80` for subtle refraction; `0` for a flat window. | PS, AI, AE |
| **Edge width** | Look | Sets how wide the curved, light-bending rim is around the shape. | `16 px` for UI buttons; `24–40 px` for video or large panels. | PS, AI, AE |
| **Shine** | Look | Controls how bright the specular highlights are along the glass edge. | `0.75` for crisp glass; `0.4` for soft frosted panels. | PS, AI, AE |

### 2. Shape
| Plain Name (Old Name) | Group | What it does | Tip & Starting Value | Hosts |
|---|---|---|---|---|
| **Edge softness** *(was: Splay)* | Shape | Softens how the curved rim blends into the flat middle of the glass. | `30` for natural glass; `80–100` for a soft bubble look. | PS, AI, AE |
| **Merge** | Shape | Melts nearby shapes together into one liquid body when they are closer than this distance. | `24 px` for gentle bridging; `0` to keep shapes separate. | PS, AI, AE |
| **Full-shape lens** *(was: Dome)* | Shape | Curves the entire shape like a water droplet or dome instead of only bending at the rim. | `0` for flat-middle UI panels; `0.35–1.0` for droplets and bubbles. | PS, AE |
| **Side thickness** *(was: Thickness)* | Shape | Adds a visible extruded side wall to the glass so it looks like a thick slab. | `0 px` for thin glass; `8–20 px` for chunky 3D slabs. | PS, AE |
| **Side angle** *(was: Thickness angle)* | Shape | Sets which direction the extruded glass side wall faces. | `135°` (bottom-right) matches a standard top-left light. | PS, AE |
| **Shape** | Shape | Picks the built-in outline geometry when no source layer is selected. | **Rounded rectangle** for cards; **Pill** for buttons. | AE |
| **Center** | Shape | Positions the built-in glass shape on the frame. | `50%, 50%` centers the shape in the comp. | AE |
| **Width** | Shape | Sets the horizontal width of the built-in glass shape in pixels. | `800 px` for a card; match your layer width for overlays. | AE |
| **Height** | Shape | Sets the vertical height of the built-in glass shape in pixels. | `400 px` for a card; `120 px` for a lower-third bar. | AE |
| **Corner radius** | Shape | Rounds the corners of a built-in rounded rectangle. | `80 px` for soft cards; `0` for sharp panes. | AE |
| **Rotation** | Shape | Rotates the built-in glass shape around its center. | `0°` for level UI; animate for spinning badges. | AE |
| **Shape from layer** | Shape | Uses another layer's outline as the glass shape instead of the built-in rectangle. | Pick a shape or text layer; precompose if it has motion. | AE |
| **Clip to layer alpha** *(was: Use clip alpha as shape)* | Shape | Uses the current layer's own transparency as the glass outline. | Turn on for footage, logos, or keyed subjects. | AE |
| **Backdrop layer** | Shape | Selects which layer sits behind the glass to be refracted and blurred. | Usually set automatically; pick manually if compositing custom layers. | AE |
| **Add second shape** | Shape | Adds a second built-in shape that can melt into the first using Merge. | Turn on to animate two droplets merging together. | AE |
| **Second shape (Shape / Center / Width / Height / Radius / Rotation)** | Shape | Controls the geometry and position of the second built-in glass shape. | Start with **Ellipse**, `300×300 px`, near the first shape. | AE |
| **Merge text letters** *(was: Liquid letters)* | Shape | Lets Merge melt nearby text characters together instead of keeping each letter separate. | Keep **Off** for readable titles; turn **On** for gooey logos. | AE |
| **Additional shape layers (Layer 2–8)** | Shape | Adds up to 7 more source layers that fuse into the same liquid glass body. | Assign extra shape layers when building multi-part liquid UIs. | AE |
| **Brightness threshold** *(was: Threshold)* | Shape | Turns bright areas above this level into glass (Brightness effect only). | `0.50` captures mid-highlights; raise to `0.8` for speculars only. | AE |
| **Threshold softness** *(was: Softness)* | Shape | Feathers the edge where bright areas transition into glass (Brightness effect only). | `1.0` for smooth organic transitions; `0` for hard cutouts. | AE |
| **Invert brightness** *(was: Invert)* | Shape | Makes dark areas become glass instead of bright areas (Brightness effect only). | Keep **Off** for highlights; turn **On** for dark silhouettes. | AE |

### 3. Light
| Plain Name (Old Name) | Group | What it does | Tip & Starting Value | Hosts |
|---|---|---|---|---|
| **Light direction** *(was: Direction)* | Light | Sets the angle the main light comes from (`0°` is straight up). | `-45°` (top-left) feels natural for most UI and scenes. | PS, AI, AE |
| **Light follows motion** | Light | Automatically turns the light angle toward the direction a built-in shape moves. | Turn **On** for moving droplets; keep **Off** for static UI. | AE |
| **Edge glare** | Light | Adds Apple-style twin rim highlights that lift the underlying colour instead of turning grey. | `0.8–1.0` for modern iOS/macOS glass; `0` for classic bevels. | PS, AE |
| **Glare focus** | Light | Tightens the edge glare from a soft all-around wash into two sharp highlight peaks. | `0.35` for a broad wash; `0.65` for crisp twin peaks. | PS, AE |
| **Glare reach** *(was: Glare size)* | Light | Controls how far inward from the rim the edge glare extends, in pixels. | `18–30 px` works well on most cards and buttons. | PS, AE |
| **Main light colour** | Light | Sets the colour of the highlight on the side facing the light. | `#ffffff` (white) for neutral glass; warm gold for sunset scenes. | PS, AE |
| **Opposite light colour** | Light | Sets the colour of the secondary highlight on the side opposite the light. | `#ffffff` or a cool `#99ccff` bounce light. | PS, AE |
| **Edge backlight** *(was: Backlight)* | Light | Makes the two light colours glow inside the rim even over pure black backgrounds. | `0` over bright photos; `0.3–0.6` on dark mode or black comps. | PS, AE |

### 4. Colour
| Plain Name (Old Name) | Group | What it does | Tip & Starting Value | Hosts |
|---|---|---|---|---|
| **Brightness** | Colour | Shifts the brightness of everything seen through the glass. | `0.06` slightly lifts glass; `-0.45` creates smoked dark glass. | PS, AI, AE |
| **Vividness** | Colour | Boosts or reduces colour saturation through the glass (`1` = unchanged). | `1.15–1.25` keeps glass lively; `0.9` for muted smoked glass. | PS, AI, AE |
| **Tint colour** | Colour | Sets the colour of the glass body, like tinted sunglasses. | Pick `#ffffff` for clear, `#bfe6ff` for ice, or `#1a1d21` for smoked. | PS, AI, AE |
| **Tint amount** | Colour | Controls how strongly the tint colour shows through (`0` = no tint). | `0` for clear glass; `0.2–0.35` for subtle tinted glass. | PS, AI, AE |
| **Rainbow sheen** *(was: Iridescence)* | Colour | Adds a thin-film soap-bubble rainbow shimmer around the glass rim. | `0` for clean glass; `0.25–0.5` for holographic or bubble looks. | PS, AE |
| **Rainbow width** *(was: Iridescence size)* | Colour | Sets how wide the iridescent rainbow band reaches inward from the edge. | `10 px` for a subtle rim; `25 px` for a bold holographic border. | PS, AE |

### 5. Effects
| Plain Name (Old Name) | Group | What it does | Tip & Starting Value | Hosts |
|---|---|---|---|---|
| **Shadow darkness** *(was: Drop shadow → Darkness)* | Effects | Controls how dark the drop shadow beneath the glass appears. | `0.15–0.25` for subtle lift; `0` for no shadow. | PS, AI, AE |
| **Shadow blur** *(was: Drop shadow → Softness)* | Effects | Blurs the edge of the drop shadow, in pixels. | `24 px` for a soft floating card; `8 px` for a tight shadow. | PS, AI, AE |
| **Shadow drop** *(was: Drop shadow → Drop)* | Effects | Shifts the shadow vertically below (positive) or above (negative) the glass. | `8–12 px` matches a top-lit floating panel. | PS, AI, AE |
| **Backdrop dim** *(was: Dim background → Amount)* | Effects | Darkens what is behind and around the glass so white text and edges stay readable. | `0` by default; `0.25–0.4` over busy photography. | PS, AI, AE |
| **Dim spread** *(was: Dim background → Spread)* | Effects | Sets how far outside the glass shape the background darkening fades out. | `40 px` for a smooth vignette behind the glass. | PS, AI, AE |
| **Inner glow** *(was: Inner glow → Amount)* | Effects | Adds a soft light just inside the glass edge. | `0.25–0.4` adds icy or frosted depth. | PS, AI, AE |
| **Inner glow size** *(was: Inner glow → Size)* | Effects | Sets how far inward from the edge the inner glow reaches. | `12–20 px` for soft edges. | PS, AI, AE |
| **Inner glow colour** *(was: Glow colour)* | Effects | Sets the colour of the inner glow. | `#ffffff` for frost, `#ccf2ff` for ice. | PS, AI, AE |
| **Inner glow blend** *(was: Blend mode)* | Effects | Chooses how the inner glow mixes with the glass (Normal, Screen, Overlay, Soft light, Add, Multiply). | **Screen** or **Add** to brighten; **Overlay** for contrast. | PS, AI, AE |
| **Stroke width** *(was: Stroke → Width)* | Effects | Draws a crisp border line just inside the glass edge (`0` = off). | `1 px` for Glassmorphism UI cards; `0` for pure liquid glass. | PS, AI, AE |
| **Stroke fill** *(was: Stroke → Fill)* | Effects | Chooses between a solid-colour border or a directional gradient border. | **Gradient** (`-45°`) gives a realistic top-lit glass rim. | PS, AI, AE |
| **Stroke colour** *(was: Stroke → Colour)* | Effects | Sets the stroke colour (or the start colour of a gradient stroke). | `#ffffff` at `0.7` opacity for crisp UI borders. | PS, AI, AE |
| **Stroke opacity** *(was: Stroke → Opacity)* | Effects | Sets the opacity of the stroke (or gradient start). | `0.7–1.0` for crisp highlights. | PS, AI, AE |
| **Stroke end colour** *(was: End colour)* | Effects | Sets the colour the gradient stroke blends toward. | `#ffffff` (fading via End opacity) for natural specular borders. | PS, AI, AE |
| **Stroke end opacity** *(was: End opacity)* | Effects | Sets the opacity at the far end of a gradient stroke. | `0.1–0.2` lets the rim highlight fade naturally. | PS, AI, AE |
| **Stroke angle** *(was: Angle)* | Effects | Sets the direction of the gradient stroke (`0°` puts the start colour at the top). | `-45°` to align with the default light direction. | PS, AI, AE |
| **Film size** | Effects | Picks a classic film gauge (Super 8 to 4×5) to auto-set realistic grain size. | **35 mm** for balanced texture; **Super 8** for chunky grain. | PS, AI |
| **Grain amount** *(was: Film grain → Amount)* | Effects | Adds fine photographic film grain over the glass surface. | `0.12–0.3` for tactile frosted glass; `0` for digital clarity. | PS, AI, AE |
| **Grain size** *(was: Film grain → Size)* | Effects | Fine-tunes the size of each grain speck in pixels. | `1.2–1.5 px` for subtle organic texture. | PS, AI, AE |
| **Reeded flutes** *(was: Flutes)* | Effects | Distorts the background in repeating parallel strips like reeded architectural glass. | `0` for smooth glass; `0.5–1.0` for ribbed glass panels. | PS, AE |
| **Flute width** | Effects | Sets the width of each reeded glass strip in pixels. | `24 px` for medium ribs; `10 px` for fine pinstripes. | PS, AE |
| **Flute angle** | Effects | Rotates the reeded glass strips (`0°` = vertical, `90°` = horizontal). | `0°` for classic vertical reeded glass. | PS, AE |
| **Edge effects** | Effects | Opens Photoshop Layer Styles (or points to Illustrator Appearance) for outer strokes and shadows. | Use for outer strokes that trace the exact vector shape. | PS, AI |
| **Wobble** | Effects | Adds gentle organic edge undulation over time in video comps. | `0` for still glass; `10–25` for subtle living liquid. | AE |
| **Wobble speed** | Effects | Sets how fast the edge undulation animates. | `1.0` for calm motion; `2.5` for energetic fluid. | AE |
| **Liquid motion** *(was: Liquid)* | Effects | Makes the glass stretch, slosh, and ripple like water when the layer moves. | Turn **On** for kinetic typography or dragged UI demos. | AE |
| **Motion strength** *(was: Liquid amount)* | Effects | Scales the overall intensity of the liquid motion (`100%` = normal). | `100` for natural physics; `150` for exaggerated cartoon slosh. | AE |
| **Thickness (fluid)** *(was: Viscosity)* | Effects | Controls how thick the fluid feels: high settles smoothly, low wobbles longer. | `45` for water-like glass; `75` for honey-like settling. | AE |
| **Spring back** *(was: Surface tension)* | Effects | Sets how quickly the stretched liquid snaps back into its original shape. | `50` for balanced bounce; `80` for snappy UI pills. | AE |
| **Motion stretch** *(was: Stretch)* | Effects | Elongates the glass along its movement path and narrows it across. | `30` for subtle squash-and-stretch. | AE |
| **Trailing lag** *(was: Tail)* | Effects | Lets the back edge lag behind the leading edge during fast movement. | `40` creates a smooth teardrop trail. | AE |
| **Edge ripples** *(was: Ripples)* | Effects | Adds secondary surface waves along the edge as the liquid settles. | `25` for subtle ripples; `0` for clean elastic motion. | AE |

### 6. Advanced
| Plain Name (Old Name) | Group | What it does | Tip & Starting Value | Hosts |
|---|---|---|---|---|
| **Rainbow edge** *(was: Dispersion)* | Advanced | Splits refracted light into a subtle prism rainbow along curved edges. | `20` for realistic glass; `60–80` for crystal/diamond looks. | PS, AI, AE |
| **Edge Fresnel** *(was: Fresnel)* | Advanced | Brightens the very outer grazing edge toward white, like real glass at steep angles. | `0.35–0.6` for Apple-style glass; `0` for classic refraction. | PS, AE |
| **Clear rim** *(was: Sharp rim)* | Advanced | Keeps the curved rim crystal clear while only the flat middle stays frosted. | `0.85` (with Frost > 10) recreates Apple's frosted controls. | PS, AE |
| **Edge bevel** *(was: Emboss)* | Advanced | Shades the curved edge with a bright light side and a dark opposite side. | `0.32` for classic 3D bevel; `0` for flat Apple-style glass. | PS, AI, AE |
| **Rim line** | Advanced | Sets the thickness of the crisp bright hairline around the outer edge, in pixels. | `1.2 px` for subtle definition; `0.5 px` for delicate edges. | PS, AI, AE |
| **Refractive index** *(was: IOR / Glass type)* | Advanced | Sets how strongly the material bends light (`1.0` = air, `1.5` = glass, `2.4` = diamond). | `1.5` for standard glass; `1.9` for dense crystal. | PS, AI, AE |
| **Surface sheen** *(was: Sheen)* | Advanced | Controls the broad, soft highlight across the curved bevel (`1` = default). | `1.0` for standard polish; `0.3` for subtle matte-edge glass. | PS, AI, AE |
| **Layer overrides (Layer 1–8)** | Advanced | Overrides Bulge, Lens bend, Frost, and Tint per source layer in a multi-layer glass group. | Enable **Override** on a single slot to make one pill frosted while others stay clear. | AE |
