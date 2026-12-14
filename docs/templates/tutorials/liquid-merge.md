# Merge three shapes into liquid glass

Use the **Liquid Glass** effect from Liquid Glass for Adobe by CGSudo. The supplied examples were tested in After Effects 2027 on Windows.

![Three glass shapes forming bridges, fusing into a single body and splitting apart on a coloured grid](../img/group-merge.png)

1. **Draw three separate shapes.** Choose **Composition > New Composition**. Put a colourful image or gradient at the bottom of the Timeline so you can see the refraction. Deselect all layers before using the Ellipse tool each time. Draw three ellipses on separate shape layers above the backdrop. Start with space between them.

2. **Create the glass group.** Open **Window > Effects & Presets**, find **Liquid Glass** under **CGSudo** and drag it onto the first shape in the Timeline. Wait for the adjustment layer to appear. Then drop the same effect onto the other two shapes in order. Open **Window > Effect Controls** with the adjustment selected. The first shape should be in **Shape from layer**. Expand **Liquid layers** and check that the others are in **Layer 2** and **Layer 3**.

   This is the light setup: one full-frame adjustment layer named **Liquid Glass** carries the glass for every shape. The shapes stay in place at 0% opacity and only lend their outlines, so you can still select and move them. Shapes closer than **Merge** px fuse into one liquid body.

3. **Set the merge distance.** Set **Merge** to **70 px** on the glass adjustment, as in the demo. Move the shapes closer to watch smooth bridges form between them. Try up to **90 px** if you want the shapes to bridge across wider gaps.

4. **Bring the shapes together and apart.** Select the art layers and press **P** to show Position. At the start of the comp, click the Position stopwatches to record the separated shapes. Move the playhead forward and drag the shapes close enough for bridges to form. Move the playhead forward again and move them apart. Preview the result. The art layers drive the movement even at **0% Opacity**.

5. **Turn on Liquid motion.** Select the glass adjustment. In **Effect Controls > Liquid motion**, tick **Liquid**. Preview again. Watch for stretching during the move, a drag on the trailing edge and ripples as the shapes settle. Use the native Effect Controls for these settings.

   | Control | Default | What it changes |
   | --- | --- | --- |
   | Liquid amount | 100 | Overall strength of the motion |
   | Viscosity | 45 | How thick the liquid is: higher settles slowly without bouncing, lower wobbles |
   | Surface tension | 50 | How fast the shape springs back |
   | Stretch | 30 | How much the shape lengthens with speed |
   | Tail | 40 | How much the trailing edge lags |
   | Ripples | 25 | Strength of the waves along the edge |

6. **Optional. Layer glass without fusing it.** Choose **Layer > New > Adjustment Layer** and put the new full-frame adjustment above the glass you want behind it. Apply **Effect > CGSudo > Liquid Glass** directly to that adjustment. Put a separate art layer underneath it, set the art's **Opacity** to **0%**, and choose it in the new adjustment's **Shape from layer**. Keep each outline assigned to its own group. Move the groups' art so the outlines cross. The glass overlaps, and bridges form only between members of the same group.
