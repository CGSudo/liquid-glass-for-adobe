# Make three Apple glass looks

Use the **Liquid Glass** effect from Liquid Glass for Adobe by CGSudo. The supplied examples were tested in After Effects 2027 on Windows.

![Side-by-side glass looks compared on the same colourful backdrop, with two rounded tiles and a pill in each panel](../img/apple-looks.png)

1. **Set up a comparison.** Put a colourful backdrop with an edge or stripe under a shape. Choose **Effect > CGSudo > Liquid Glass** with the shape selected. The effect converts the shape to the adjustment-layer setup. Select that adjustment and open **Window > Effect Controls**. Duplicate the comp in the Project panel for each look so the backdrop and outline match across comparisons.

   For grouped glass, the glass lives on ONE full-frame adjustment layer named "Liquid Glass"; art layers are set to 0% opacity and are picked in "Shape from layer" / "Layer 2..8" (Liquid layers group); shapes closer than Merge px fuse into one liquid body. Dropping the effect on a shape/text layer converts it automatically (or adds it to an existing group).

2. **Apply a look.** Use **Look** in Effect Controls to choose **Apple Clear**, **Apple Frost** or **Apple Dome**. The Look menu returns to its resting state after applying the settings. Set **Merge** to **70 px** to match the demos. The Look menu preserves your current **Edge width** and **Merge**.

3. **Check the settings.** Use the values below to verify the preset or enter it by hand on a fresh effect. A dash means the recipe gives no override. Leave that control at its default.

   | Control | What it changes | Apple Clear | Apple Frost | Apple Dome |
   | --- | --- | ---: | ---: | ---: |
   | Shine | Strength of the surface highlights | 1 | 1 | 0.6 |
   | Lens | How strongly the glass bends the backdrop | 60 | 50 | 120 |
   | Dispersion | Colour separation in the refraction | 25 | 20 | 40 |
   | Frost | How much the glass blurs the backdrop | 0 | 18 | 0 |
   | Brightness | How much the glass lifts the backdrop's brightness | 0 | 0.08 | 0.02 |
   | Vividness | Colour saturation through the glass | 1.15 | 1.2 | 1.1 |
   | Emboss | Strength of the bevel-like shading | 0 | 0 | 0 |
   | Sheen | Strength of the surface sheen | — | — | 0.3 |
   | Edge glare | Strength of the highlights that follow the rim | 0.9 | 0.8 | 1 |
   | Glare focus | How tightly the glare gathers into highlights | 0.35 | 0.3 | 0.6 |
   | Glare size | How far the glare spreads at the edge | 30 | 24 | 20 |
   | Fresnel | How much the rim lightens toward white | 0.4 | 0.35 | 0.6 |
   | Sharp rim | How much crisp refraction shows at the rim of frosted glass | — | 0.85 | — |
   | Dome | How much the whole face curves into a bubble-like lens | — | — | 0.35 |

4. **Pick the look for your shot.** Use **Apple Clear** on a clear card or widget when you want detail behind the glass to stay visible. Use **Apple Frost** for a card or control strip that needs a softened centre with a crisp rim. Use **Apple Dome** on a bubble or orb when you want the backdrop to bend across the whole face. Scrub or move the source art across a backdrop edge to see where each look bends, softens or brightens it.
