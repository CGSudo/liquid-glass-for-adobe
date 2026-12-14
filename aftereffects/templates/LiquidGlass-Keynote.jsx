// Liquid Glass keynote template: an Apple keynote-style hero built in the open project. A flowing wallpaper, crisp
// Inter Tight type, four glass app icons that rise in with Liquid motion, and a glass tab bar. 1920x1080, 6 s, 30 fps.
// Use: install Liquid Glass for After Effects, then File > Scripts > Run Script File... and pick this file. Works in any
// After Effects version the plug-in supports (the saved .aep next to it only opens in After Effects 2027 or later).
// Fonts: Inter Tight and Inter (free, rsms.me/inter); After Effects substitutes another font if they are missing.
(function () {
	var test = $.getenv("LG_TEST_INSTANCE") === "1"; // only the hidden instance started by the repo's test scripts
	var dir = $.getenv("LG_TEST_DIR"), template = $.getenv("LG_TEMPLATE");
	if (test) { app.beginSuppressDialogs(); app.project.close(CloseOptions.DO_NOT_SAVE_CHANGES); }
	else app.beginUndoGroup("Liquid Glass keynote");
	var log = "ver=" + app.version + "\n";
	var W = 1920, H = 1080, T = 6;
	var c = app.project.items.addComp("Liquid Glass - Keynote", W, H, 1, T, 30);
	c.bgColor = [0, 0, 0];

	function shape(name, w, h, r, pos, parent) {
		var l = c.layers.addShape(); l.name = name;
		var v = l.property("ADBE Root Vectors Group").addProperty("ADBE Vector Group").property("ADBE Vectors Group");
		var s = v.addProperty(r < 0 ? "ADBE Vector Shape - Ellipse" : "ADBE Vector Shape - Rect");
		s.property("Size").setValue([w, h]);
		if (r >= 0) s.property("Roundness").setValue(r);
		v.addProperty("ADBE Vector Graphic - Fill").property("Color").setValue([1, 1, 1]);
		if (parent) l.parent = parent;
		l.property("Position").setValue(pos);
		return l;
	}
	function text(str, size, pos, opts) {
		opts = opts || {};
		var t = c.layers.addText(str); t.name = opts.name || str;
		var d = t.property("Source Text").value;
		d.fontSize = size; d.fillColor = opts.colour || [1, 1, 1]; d.applyFill = true;
		d.justification = ParagraphJustification.CENTER_JUSTIFY;
		d.font = opts.font || "InterTight-SemiBold";
		d.tracking = opts.tracking || 0;
		t.property("Source Text").setValue(d);
		t.property("Position").setValue(pos);
		return t;
	}
	// The light set-up (what the plug-in itself converts to when you drop Liquid Glass on a layer): the glass sits on a
	// full-frame adjustment layer right above the art, which After Effects already feeds the composite below, and the art
	// stays in place at 0% opacity, lending its outline through "Shape from layer". You can still select and move the art.
	function glass(layer, settings) {
		if ($.getenv("LG_ROUTE") === "none") return layer; // test baseline: the scene without glass
		var a = c.layers.addSolid([1, 1, 1], layer.name + " glass", W, H, 1, T);
		a.adjustmentLayer = true;
		a.moveBefore(layer);
		var fx = a.property("ADBE Effect Parade").addProperty("CGSudo Liquid Glass");
		for (var k in settings) fx.property(k).setValue(settings[k]);
		fx.property("Shape from layer").setValue(layer.index);
		layer.property("Opacity").setValue(0);
		return a;
	}
	function ease(prop) { // Apple-style: gentle start, long soft landing
		for (var i = 1; i <= prop.numKeys; i++) {
			var e = new KeyframeEase(0, i === 1 ? 33 : 80);
			try { prop.setTemporalEaseAtKey(i, [e], [e]); } catch (x) { prop.setTemporalEaseAtKey(i, [e, e], [e, e]); }
		}
	}
	function rise(layer, t0, dy, dur) { // rise into place from dy px below
		var p = layer.property("Position").value;
		layer.property("Position").setValueAtTime(t0, [p[0], p[1] + dy]); layer.property("Position").setValueAtTime(t0 + dur, p);
		ease(layer.property("Position"));
	}
	function fade(layer, t0, dur, to) {
		layer.property("Opacity").setValueAtTime(t0, 0); layer.property("Opacity").setValueAtTime(t0 + dur, to === undefined ? 100 : to);
		ease(layer.property("Opacity"));
	}

	try {
		// Wallpaper: a vivid four-colour field whose colour points drift slowly, so the light under the glass keeps moving.
		// Glass needs colour and movement behind it; over a still, flat gradient it reads as plastic. (Turbulent Displace
		// looked richer on paper but tore holes and doubled the scene memory: not worth it.)
		var wall = c.layers.addSolid([0, 0, 0], "wallpaper", W, H, 1, T);
		var g4 = wall.property("ADBE Effect Parade").addProperty("ADBE 4ColorGradient");
		var pts = [[[260, 160], [560, 380], [0.98, 0.32, 0.62]], [[1700, 120], [1420, 300], [0.24, 0.42, 1]],
			[[220, 1000], [520, 820], [1, 0.62, 0.18]], [[1700, 980], [1380, 760], [0.46, 0.18, 0.95]]];
		for (var i = 0; i < 4; i++) {
			var pt = g4.property("ADBE 4ColorGradient-000" + (1 + i * 2));
			pt.setValueAtTime(0, pts[i][0]); pt.setValueAtTime(T, pts[i][1]);
			g4.property("ADBE 4ColorGradient-000" + (2 + i * 2)).setValue(pts[i][2]);
		}
		var vig = c.layers.addSolid([0, 0, 0], "vignette", W, H, 1, T); // edges fall off, keynote-style
		var vr = vig.property("ADBE Effect Parade").addProperty("ADBE Ramp");
		vr.property("ADBE Ramp-0005").setValue(2); vr.property("ADBE Ramp-0001").setValue([960, 500]); vr.property("ADBE Ramp-0003").setValue([960 + 1400, 500]);
		vr.property("ADBE Ramp-0002").setValue([1, 1, 1]); vr.property("ADBE Ramp-0004").setValue([0.12, 0.1, 0.16]);
		vig.blendingMode = BlendingMode.MULTIPLY;

		// Type: one display face, hierarchy from weight and size together, tight tracking on the large line.
		var head = text("Liquid Glass.", 150, [960, 290], { tracking: -35, name: "headline" });
		var sub = text("A new material for After Effects.", 46, [960, 370], { font: "Inter-Medium", tracking: -5, name: "subhead" });

		// Four glass app icons rising in one after another; Liquid motion makes each stretch and settle like a drop.
		var glyphs = [], iconX = [600, 840, 1080, 1320], iconY = 640;
		var liquid = { "Edge width": 26, "Lens": 90, "Frost": 6, "Shine": 1, "Dispersion": 30, "Liquid": 1, "Viscosity": 65, "Stretch": 18, "Tail": 45, "Ripples": 8 };
		for (var k = 0; k < 4; k++) {
			var tile = shape("icon " + (k + 1), 190, 190, 52, [iconX[k], iconY]);
			glass(tile, liquid);
			// White glyphs ride on the tiles (parented), above all glass.
			var g = c.layers.addShape(); g.name = "glyph " + (k + 1);
			var gv = g.property("ADBE Root Vectors Group").addProperty("ADBE Vector Group").property("ADBE Vectors Group");
			if (k === 0) gv.addProperty("ADBE Vector Shape - Ellipse").property("Size").setValue([64, 64]);
			if (k === 1) {
				var star = gv.addProperty("ADBE Vector Shape - Star");
				star.property("Type").setValue(2); star.property("Points").setValue(3); // polygon: a play triangle
				star.property("Outer Radius").setValue(42); star.property("Outer Roundness").setValue(20); star.property("Rotation").setValue(90);
			}
			if (k === 2) gv.addProperty("ADBE Vector Shape - Ellipse").property("Size").setValue([84, 84]);
			if (k === 3) {
				var r1 = gv.addProperty("ADBE Vector Shape - Rect"); r1.property("Size").setValue([18, 84]); r1.property("Roundness").setValue(9);
				var r2 = gv.addProperty("ADBE Vector Shape - Rect"); r2.property("Size").setValue([84, 18]); r2.property("Roundness").setValue(9);
			}
			if (k === 2) { var st = gv.addProperty("ADBE Vector Graphic - Stroke"); st.property("Color").setValue([1, 1, 1]); st.property("Stroke Width").setValue(12); }
			else gv.addProperty("ADBE Vector Graphic - Fill").property("Color").setValue([1, 1, 1]);
			g.parent = tile;
			g.property("Position").setValue([k === 1 ? 6 : 0, 0]);
			glyphs.push(g);
			rise(tile, 0.6 + k * 0.14, 320, 0.7);
		}

		// Glass tab bar with its labels on top.
		var bar = shape("tab bar", 820, 104, 52, [960, 930]);
		var barGlass = glass(bar, { "Edge width": 22, "Frost": 14, "Shine": 0.9 });
		var labels = text("Home        Browse        Radio        Library", 30, [960, 941], { font: "Inter-Medium", tracking: 10, name: "tab labels" });

		// Glyphs and labels above every glass layer.
		for (var q = 0; q < glyphs.length; q++) glyphs[q].moveToBeginning();
		labels.moveToBeginning();

		// Entrance.
		fade(head, 0.1, 1.0); rise(head, 0.1, 30, 1.2);
		fade(sub, 0.45, 1.0, 88); rise(sub, 0.45, 24, 1.2);
		for (var j = 0; j < glyphs.length; j++) fade(glyphs[j], 1.0 + j * 0.14, 0.6);
		rise(bar, 1.5, 60, 0.9); fade(barGlass, 1.5, 0.7); fade(labels, 1.7, 0.7); rise(labels, 1.5, 60, 0.9);
		c.hideShyLayers = true;
	} catch (e) {
		log += "ERROR line " + e.line + ": " + e.toString() + "\n";
		if (!test) alert("Liquid Glass keynote: " + e.toString() + "\nIs Liquid Glass for After Effects installed?");
	}

	if (!test) { app.endUndoGroup(); c.openInViewer(); return; }
	if (template) app.project.save(new File(template)); // clean: no render queue, no log
	var rq = app.project.renderQueue.items.add(c);
	rq.outputModule(1).applyTemplate("TIFF Sequence with Alpha");
	rq.outputModule(1).file = new File(dir + "/keynote_[#####].tif");
	app.project.items.addComp("LOG", 100, 100, 1, 1, 30).layers.addText("LOGSTART " + log + " LOGEND");
	app.project.save(new File(dir + "/keynote.aepx"));
	app.project.close(CloseOptions.DO_NOT_SAVE_CHANGES);
	app.endSuppressDialogs(false);
})();
