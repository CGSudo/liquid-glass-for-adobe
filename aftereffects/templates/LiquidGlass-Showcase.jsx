// Liquid Glass showcase: one comp per reference look, built in the open project with Liquid Glass for After Effects.
// Use: File > Scripts > Run Script File... (any AE the plug-in supports). Each comp is 1080x1350 (portrait) or 1920x1080.
// Every glass uses the light set-up: one adjustment layer named "Liquid Glass" per group; art layers at 0% opacity lend
// their outlines through Shape from layer / Layer 2..8. Fonts: Inter Tight / Inter (free); AE substitutes if missing.
// No logos or trademarks: shapes are original.
(function () {
	var test = $.getenv("LG_TEST_INSTANCE") === "1";
	var dir = $.getenv("LG_TEST_DIR"), only = $.getenv("LG_ONLY"), template = $.getenv("LG_TEMPLATE");
	if (test) { app.beginSuppressDialogs(); app.project.close(CloseOptions.DO_NOT_SAVE_CHANGES); }
	else app.beginUndoGroup("Liquid Glass showcase");
	var log = "", built = [];
	var folder = app.project.items.addFolder("Liquid Glass showcase");

	// ---- helpers ----
	function comp(name, w, h, secs) { var c = app.project.items.addComp(name, w, h, 1, secs || 6, 30); c.parentFolder = folder; c.bgColor = [0, 0, 0]; built.push(c); return c; }
	function solid(c, name, col) { return c.layers.addSolid(col || [0, 0, 0], name, c.width, c.height, 1, c.duration); }
	function four(c, name, pts) { // pts: [[x,y],[r,g,b]] x4, optional drift: [x2,y2] as pts[i][2]
		var l = solid(c, name), g = l.property("ADBE Effect Parade").addProperty("ADBE 4ColorGradient");
		for (var i = 0; i < 4; i++) {
			var p = g.property("ADBE 4ColorGradient-000" + (1 + 2 * i));
			if (pts[i][2]) { p.setValueAtTime(0, pts[i][0]); p.setValueAtTime(c.duration, pts[i][2]); } else p.setValue(pts[i][0]);
			g.property("ADBE 4ColorGradient-000" + (2 + 2 * i)).setValue(pts[i][1]);
		}
		return l;
	}
	function vignette(c, amount) {
		var v = solid(c, "vignette"), r = v.property("ADBE Effect Parade").addProperty("ADBE Ramp");
		r.property("ADBE Ramp-0005").setValue(2); r.property("ADBE Ramp-0001").setValue([c.width / 2, c.height / 2]);
		r.property("ADBE Ramp-0003").setValue([c.width / 2 + Math.max(c.width, c.height) * 0.9, c.height / 2]);
		r.property("ADBE Ramp-0002").setValue([1, 1, 1]); r.property("ADBE Ramp-0004").setValue([amount, amount, amount]);
		v.blendingMode = BlendingMode.MULTIPLY; return v;
	}
	function stroke(c, name, pathPts, width, col, blur) { // a soft light curve drawn into the backdrop
		var s = c.layers.addShape(); s.name = name;
		var v = s.property("ADBE Root Vectors Group").addProperty("ADBE Vector Group").property("ADBE Vectors Group");
		var sh = new Shape(); sh.vertices = pathPts.v; sh.inTangents = pathPts.i; sh.outTangents = pathPts.o; sh.closed = false;
		v.addProperty("ADBE Vector Shape - Group").property("ADBE Vector Shape").setValue(sh);
		var st = v.addProperty("ADBE Vector Graphic - Stroke"); st.property("Color").setValue(col); st.property("Stroke Width").setValue(width);
		st.property("ADBE Vector Stroke Line Cap").setValue(2);
		if (blur) s.property("ADBE Effect Parade").addProperty("ADBE Gaussian Blur 2").property(1).setValue(blur);
		s.property("Position").setValue([0, 0]); // path points are comp pixels: put the layer origin at the comp corner
		return s;
	}
	function art(c, name, w, h, r, pos) { // glass outline: white fill, 0% opacity (still selectable)
		var s = c.layers.addShape(); s.name = name;
		var v = s.property("ADBE Root Vectors Group").addProperty("ADBE Vector Group").property("ADBE Vectors Group");
		var e = v.addProperty(r < 0 ? "ADBE Vector Shape - Ellipse" : "ADBE Vector Shape - Rect");
		e.property("Size").setValue([w, h]); if (r >= 0) e.property("Roundness").setValue(r);
		v.addProperty("ADBE Vector Graphic - Fill").property("Color").setValue([1, 1, 1]);
		s.property("Position").setValue(pos); s.property("Opacity").setValue(0); return s;
	}
	function text(c, str, size, pos, font, col, track, just) {
		var t = c.layers.addText(str), d = t.property("Source Text").value;
		d.fontSize = size; d.fillColor = col || [1, 1, 1]; d.applyFill = true; d.font = font || "InterTight-SemiBold";
		d.tracking = track || 0; d.justification = just || ParagraphJustification.CENTER_JUSTIFY;
		t.property("Source Text").setValue(d); t.property("Position").setValue(pos); return t;
	}
	// One Liquid Glass group over `members` (merge into one body), with `look` values by control name.
	function group(c, members, look, name) {
		var a = solid(c, name || "Liquid Glass", [1, 1, 1]); a.adjustmentLayer = true;
		var top = members[0]; for (var i = 1; i < members.length; i++) if (members[i].index < top.index) top = members[i];
		a.moveBefore(top);
		var fx = a.property("ADBE Effect Parade").addProperty("CGSudo Liquid Glass");
		var slots = ["Shape from layer", "Layer 2", "Layer 3", "Layer 4", "Layer 5", "Layer 6", "Layer 7", "Layer 8"];
		for (var k = 0; k < members.length; k++) fx.property(slots[k]).setValue(members[k].index);
		for (var key in look) { try { fx.property(key).setValue(look[key]); } catch (e) { log += c.name + ": no control " + key + "; "; } }
		return a;
	}
	// Per-layer Override for Liquid layers slot k (0 = Shape from layer): its own Bulge, Lens, Frost, Tint while still merged.
	// Override controls repeat their names per slot, so they are reached by match name (param ids 126 + 8k onward).
	function override(glassLayer, k, v) {
		var fx = glassLayer.property("ADBE Effect Parade").property(1), base = 126 + 8 * k;
		function p(off) { var s = "000" + (base + off); return fx.property("CGSudo Liquid Glass-" + s.substr(s.length - 4)); }
		p(0).setValue(1);
		if (v.bulge !== undefined) p(1).setValue(v.bulge);
		if (v.lens !== undefined) p(2).setValue(v.lens);
		if (v.frost !== undefined) p(3).setValue(v.frost);
		if (v.tint) p(4).setValue(v.tint);
		if (v.tintAmount !== undefined) p(5).setValue(v.tintAmount);
	}
	function ease(prop) { for (var i = 1; i <= prop.numKeys; i++) { var e = new KeyframeEase(0, i === 1 ? 33 : 80); try { prop.setTemporalEaseAtKey(i, [e], [e]); } catch (x) { prop.setTemporalEaseAtKey(i, [e, e], [e, e]); } } }
	function move(layer, keys) { var p = layer.property("Position"); for (var i = 0; i < keys.length; i++) p.setValueAtTime(keys[i][0], keys[i][1]); ease(p); }
	function curve(pts) { var n = pts.length, v = [], i = [], o = []; for (var k = 0; k < n; k++) { v.push(pts[k][0]); i.push(pts[k][1] || [0, 0]); o.push(pts[k][2] || [0, 0]); } return { v: v, i: i, o: o }; }

	// The three Apple looks (shared with Photoshop: looks.js), as control values.
	var CLEAR = { "Shine": 1, "Lens": 60, "Dispersion": 25, "Frost": 0, "Brightness": 0, "Vividness": 1.15, "Emboss": 0, "Edge glare": 0.9, "Glare focus": 0.35, "Glare size": 30, "Fresnel": 0.4 };
	var FROST = { "Shine": 1, "Lens": 50, "Dispersion": 20, "Frost": 18, "Brightness": 0.08, "Vividness": 1.2, "Emboss": 0, "Edge glare": 0.8, "Glare focus": 0.3, "Glare size": 24, "Fresnel": 0.35, "Sharp rim": 0.85 };
	var DOME = { "Shine": 0.6, "Lens": 120, "Dispersion": 40, "Frost": 0, "Brightness": 0.02, "Vividness": 1.1, "Emboss": 0, "Sheen": 0.3, "Edge glare": 1, "Glare focus": 0.6, "Glare size": 20, "Fresnel": 0.6, "Dome": 0.35 };
	function with_(base, extra) { var o = {}, k; for (k in base) o[k] = base[k]; for (k in extra) o[k] = extra[k]; return o; }

	// ---- scenes ----
	var scenes = {
		// Ref 2: two big clear discs overlapping on deep green; layered (two groups), so each keeps its own rim.
		"Green Discs": function () {
			var c = comp("Green Discs", 1080, 1350);
			four(c, "field", [[[160, 120], [0.06, 0.24, 0.12], [260, 220]], [[960, 260], [0.02, 0.09, 0.05]], [[120, 1250], [0.14, 0.42, 0.2], [240, 1120]], [[1000, 1280], [0.01, 0.05, 0.03]]]);
			stroke(c, "light curve", curve([[[1150, 380], [0, 0], [-260, 260]], [[560, 980], [160, -260], [-160, 260]], [[-80, 1420]]]), 70, [0.42, 0.85, 0.46], 40);
			vignette(c, 0.35);
			var big = art(c, "disc upper", 940, 940, -1, [430, 430]), low = art(c, "disc lower", 860, 860, -1, [800, 1150]);
			move(big, [[0, [400, 410]], [6, [450, 450]]]); move(low, [[0, [830, 1180]], [6, [780, 1120]]]);
			group(c, [big], with_(CLEAR, { "Lens": 70, "Edge width": 46 }), "Liquid Glass upper");
			group(c, [low], with_(CLEAR, { "Lens": 70, "Edge width": 46 }), "Liquid Glass lower");
		},
		// Ref 3: clear glass weather widget over a leafy green backdrop; thin white type.
		"Glass Widget": function () {
			var c = comp("Glass Widget", 1080, 1350);
			var f = solid(c, "foliage"), fn = f.property("ADBE Effect Parade").addProperty("ADBE Fractal Noise");
			fn.property("Contrast").setValue(160); fn.property("Brightness").setValue(-10);
			fn.property("Scale").setValue(260); fn.property("Complexity").setValue(5);
			fn.property("Evolution").setValueAtTime(0, 0); fn.property("Evolution").setValueAtTime(6, 60);
			var tri = f.property("ADBE Effect Parade").addProperty("ADBE Tritone");
			tri.property("Highlights").setValue([0.78, 0.92, 0.55]); tri.property("Midtones").setValue([0.16, 0.42, 0.14]); tri.property("Shadows").setValue([0.01, 0.06, 0.02]);
			f.property("ADBE Effect Parade").addProperty("ADBE Gaussian Blur 2").property(1).setValue(6);
			vignette(c, 0.45);
			var card = art(c, "widget", 780, 760, 90, [540, 640]);
			group(c, [card], with_(CLEAR, { "Lens": 45, "Edge width": 30, "Frost": 2, "Brightness": 0.04, "Fresnel": 0.5 }));
			text(c, "09:16", 132, [540, 470], "InterTight-Light", [1, 1, 1], -20);
			text(c, "Sunday 1 Jan", 34, [540, 525], "Inter-Regular", [1, 1, 1], 20).property("Opacity").setValue(80);
			text(c, "34°", 300, [540, 860], "InterTight-ExtraLight", [1, 1, 1], -30);
			text(c, "Storm with rain", 40, [540, 930], "Inter-Regular", [1, 1, 1], 30).property("Opacity").setValue(85);
		},
		// Ref 5: frosted music player card over glossy blue and peach waves.
		"Music Player": function () {
			var c = comp("Music Player", 1920, 1080);
			four(c, "sky", [[[200, 100], [0.86, 0.9, 1], [320, 160]], [[1700, 120], [0.55, 0.72, 1]], [[200, 1000], [1, 0.82, 0.7]], [[1750, 980], [0.2, 0.42, 0.95], [1600, 900]]]);
			var w1 = stroke(c, "wave blue", curve([[[-200, 700], [0, 0], [400, -260]], [[900, 520], [-300, 120], [320, -120]], [[2200, 300]]]), 260, [0.12, 0.36, 0.95], 60);
			var w2 = stroke(c, "wave peach", curve([[[-200, 980], [0, 0], [500, -200]], [[1100, 780], [-380, 140], [380, -140]], [[2200, 620]]]), 180, [1, 0.72, 0.55], 50);
			move(w1, [[0, [0, 0]], [6, [40, -20]]]); move(w2, [[0, [0, 0]], [6, [-40, 20]]]);
			var card = art(c, "player", 760, 420, 60, [700, 540]);
			group(c, [card], with_(FROST, { "Edge width": 34, "Frost": 26 }));
			var cover = c.layers.addSolid([0.12, 0.16, 0.24], "cover art", 150, 150, 1, c.duration); cover.property("Position").setValue([420, 440]);
			text(c, "Old Scratch Blues", 40, [520, 430], "InterTight-Medium", [1, 1, 1], -5, ParagraphJustification.LEFT_JUSTIFY);
			text(c, "Jack White", 30, [520, 474], "Inter-Regular", [1, 1, 1], 0, ParagraphJustification.LEFT_JUSTIFY).property("Opacity").setValue(70);
			var bar = art(c, "progress", 600, 8, 4, [700, 560]); bar.property("Opacity").setValue(60);
			text(c, "◁◁      Ⅱ      ▷▷", 40, [700, 660], "Inter-Regular", [1, 1, 1], 0);
		},
		// Liquid merge: three drops meet, fuse, split.
		"Liquid Merge": function () {
			var c = comp("Liquid Merge", 1920, 1080);
			four(c, "field", [[[200, 120], [1, 0.55, 0.7]], [[1750, 150], [0.45, 0.6, 1]], [[200, 980], [1, 0.8, 0.45]], [[1750, 1000], [0.6, 0.45, 1]]]);
			stroke(c, "light", curve([[[-100, 900], [0, 0], [700, -500]], [[2050, 200]]]), 110, [1, 1, 1], 45);
			var a = art(c, "drop a", 300, 300, -1, [600, 540]), b = art(c, "drop b", 220, 220, -1, [1320, 500]), d = art(c, "drop c", 170, 170, -1, [960, 220]);
			move(a, [[0, [520, 560]], [2.2, [880, 560]], [4.4, [640, 600]]]);
			move(b, [[0, [1400, 500]], [2.2, [1060, 520]], [4.4, [1300, 420]]]);
			move(d, [[0, [960, 160]], [2.2, [960, 420]], [4.4, [1000, 860]]]);
			group(c, [a, b, d], with_(CLEAR, { "Merge": 90, "Edge width": 34, "Liquid": 1, "Viscosity": 50, "Stretch": 25, "Ripples": 15 }));
		},
		// Ref 4: a glass bubble: a full dome lens with a thin-film rainbow, magnifying the meadow behind it.
		"Glass Bubble": function () {
			var c = comp("Glass Bubble", 1080, 1350);
			four(c, "sky", [[[150, 120], [0.55, 0.75, 0.82]], [[950, 160], [0.36, 0.6, 0.72]], [[150, 1250], [0.2, 0.45, 0.4]], [[950, 1260], [0.3, 0.55, 0.62]]]);
			var f = solid(c, "meadow"), fn = f.property("ADBE Effect Parade").addProperty("ADBE Fractal Noise");
			fn.property("Contrast").setValue(220); fn.property("Scale").setValue(70); fn.property("Complexity").setValue(4);
			fn.property("Evolution").setValueAtTime(0, 0); fn.property("Evolution").setValueAtTime(6, 40);
			var tri = f.property("ADBE Effect Parade").addProperty("ADBE Tritone");
			tri.property("Highlights").setValue([0.98, 0.98, 0.9]); tri.property("Midtones").setValue([0.32, 0.62, 0.22]); tri.property("Shadows").setValue([0.04, 0.16, 0.06]);
			var m = f.property("ADBE Mask Parade").addProperty("ADBE Mask Atom"), sh = new Shape();
			sh.vertices = [[0, 760], [1080, 700], [1080, 1350], [0, 1350]]; sh.closed = true; m.property("ADBE Mask Shape").setValue(sh); m.property("ADBE Mask Feather").setValue([120, 120]);
			var b = art(c, "bubble", 700, 700, -1, [540, 860]);
			move(b, [[0, [540, 880]], [3, [560, 840]], [6, [540, 870]]]);
			group(c, [b], with_(DOME, { "Dome": 0.8, "Lens": 60, "Edge width": 60, "Dispersion": 25, "Iridescence": 0.32, "Iridescence size": 30, "Fresnel": 0.3, "Sheen": 0, "Brightness": 0, "Frost": 0, "Edge glare": 1, "Glare focus": 0.7 }));
		},
		// Overrides: a big clear bubble and a small, rounder, tinted one in ONE merged body (Override on Layer 2).
		"Bubble Pair": function () {
			var c = comp("Bubble Pair", 1920, 1080);
			four(c, "field", [[[200, 120], [0.55, 0.78, 1]], [[1750, 150], [0.96, 0.7, 0.86]], [[200, 980], [0.98, 0.86, 0.6]], [[1750, 1000], [0.5, 0.48, 0.98]]]);
			stroke(c, "light", curve([[[-100, 760], [0, 0], [800, -420]], [[2050, 260]]]), 90, [1, 1, 1], 40);
			var big = art(c, "big bubble", 520, 520, -1, [820, 540]), small = art(c, "small bubble", 240, 240, -1, [1240, 470]);
			move(small, [[0, [1400, 420]], [3, [1150, 500]], [6, [1380, 600]]]);
			var g = group(c, [big, small], with_(CLEAR, { "Merge": 110, "Edge width": 50, "Liquid": 1 }));
			override(g, 1, { bulge: 1, lens: 150, frost: 0, tint: [0.4, 0.8, 1], tintAmount: 0.3 });
		},
		// Ref 8: an original glass mark on black, lit from behind in orange and blue: it glows with nothing behind it.
		"Glass Mark": function () {
			var c = comp("Glass Mark", 1080, 1080);
			four(c, "studio", [[[540, 300], [0.06, 0.06, 0.08]], [[900, 540], [0.02, 0.02, 0.03]], [[180, 540], [0.02, 0.02, 0.03]], [[540, 1000], [0.0, 0.0, 0.0]]]);
			var mark = text(c, "S", 760, [540, 800], "InterTight-Black", [1, 1, 1], 0); mark.name = "mark"; mark.property("Opacity").setValue(0);
			var r = mark.property("ADBE Transform Group").property("ADBE Rotate Z"); r.setValueAtTime(0, -4); r.setValueAtTime(6, 4); ease(r);
			group(c, [mark], with_(DOME, { "Dome": 0.7, "Lens": 90, "Edge width": 70, "Backlight": 0.9, "Main light colour": [1, 0.55, 0.15], "Opposite light colour": [0.25, 0.5, 1], "Edge glare": 1, "Glare focus": 0.4, "Glare size": 40, "Fresnel": 0.5, "Brightness": 0.05 }));
		},
		// Ref 7: fluted (reeded) glass slicing soft yellow-green spheres.
		"Fluted Glass": function () {
			var c = comp("Fluted Glass", 1080, 1350);
			four(c, "haze", [[[100, 100], [0.82, 0.86, 0.8]], [[980, 100], [0.74, 0.8, 0.72]], [[100, 1250], [0.7, 0.78, 0.62]], [[980, 1250], [0.8, 0.84, 0.76]]]);
			var spheres = [[260, 320, 300], [760, 260, 220], [560, 700, 380], [220, 1040, 260], [860, 1080, 300]];
			for (var i = 0; i < spheres.length; i++) {
				// A full-frame solid drawing one soft sphere (Circle effect, feathered): no layer bounds to clip a blur.
				var s = solid(c, "sphere " + (i + 1)), ce = s.property("ADBE Effect Parade").addProperty("ADBE Circle");
				var ctr = ce.property("Center"); ctr.setValueAtTime(0, [spheres[i][0], spheres[i][1]]); ctr.setValueAtTime(6, [spheres[i][0] + (i % 2 ? 40 : -40), spheres[i][1] + 30]); ease(ctr);
				ce.property("Radius").setValue(spheres[i][2] / 2); ce.property("Feather Outer Edge").setValue(spheres[i][2] * 0.35);
				ce.property("Color").setValue(i % 2 ? [0.78, 0.86, 0.2] : [0.97, 0.88, 0.25]);
			}
			var pane = art(c, "fluted pane", 1180, 1450, 0, [540, 675]);
			group(c, [pane], { "Flutes": 1, "Flute width": 64, "Frost": 3, "Lens": 20, "Edge width": 4, "Shine": 0.9, "Emboss": 0, "Brightness": 0.04, "Vividness": 1.08, "Dispersion": 18 });
		},
		// Ref 6: frosted blue glass slabs in 3D perspective, with visible thickness. 3D layers work as Liquid layers as they are.
		"Glass Slabs 3D": function () {
			var c = comp("Glass Slabs 3D", 1080, 1350);
			four(c, "pale", [[[150, 150], [0.93, 0.96, 1]], [[950, 150], [0.82, 0.9, 1]], [[150, 1250], [0.78, 0.86, 0.98]], [[950, 1250], [0.9, 0.94, 1]]]);
			var blob = art(c, "blue shadow", 420, 260, -1, [560, 640]); blob.property("Opacity").setValue(100);
			blob.property("ADBE Root Vectors Group").property(1).property("ADBE Vectors Group").property("ADBE Vector Graphic - Fill").property("Color").setValue([0.12, 0.32, 0.7]);
			blob.property("ADBE Effect Parade").addProperty("ADBE Gaussian Blur 2").property(1).setValue(90);
			var slabs = [[[420, 520, 0], -30], [[640, 820, 60], -30], [[460, 1120, 120], -30]];
			var cam = c.layers.addCamera("camera", [540, 675]);
			for (var k = 0; k < slabs.length; k++) {
				var p = art(c, "slab " + (k + 1), 980, 330, 165, [0, 0]); p.threeDLayer = true;
				p.property("Position").setValue(slabs[k][0]);
				p.property("ADBE Transform Group").property("ADBE Rotate Z").setValue(slabs[k][1]);
				p.property("ADBE Transform Group").property("ADBE Rotate X").setValue(28);
				var ry = p.property("ADBE Transform Group").property("ADBE Rotate Y"); ry.setValueAtTime(0, -12); ry.setValueAtTime(6, 10); ease(ry);
				group(c, [p], with_(FROST, { "Frost": 22, "Edge width": 40, "Thickness": 22, "Thickness angle": 150, "Tint colour": [0.6, 0.78, 1], "Tint amount": 0.15 }), "Liquid Glass slab " + (k + 1));
			}
		},
		// Ref 1: thick glossy glass ribbons on soft green: stroked paths are glass too.
		"Glass Ribbons": function () {
			var c = comp("Glass Ribbons", 1080, 1350);
			four(c, "mint", [[[100, 100], [0.86, 0.92, 0.84]], [[980, 120], [0.72, 0.84, 0.7]], [[100, 1250], [0.42, 0.66, 0.4]], [[980, 1250], [0.2, 0.42, 0.22]]]);
			stroke(c, "glow", curve([[[1150, 200], [0, 0], [-400, 300]], [[500, 800], [200, -300], [-200, 300]], [[-100, 1400]]]), 220, [0.35, 0.7, 0.3], 120);
			var r1 = stroke(c, "ribbon a", curve([[[1200, 100], [0, 0], [-500, 380]], [[520, 760], [240, -330], [-240, 330]], [[-150, 1450]]]), 120, [1, 1, 1], 0);
			var r2 = stroke(c, "ribbon b", curve([[[1250, 700], [0, 0], [-300, 60]], [[620, 940], [260, -120], [-300, 140]], [[-150, 1300]]]), 90, [1, 1, 1], 0);
			r1.property("Opacity").setValue(0); r2.property("Opacity").setValue(0);
			move(r1, [[0, [0, 0]], [6, [30, -20]]]); move(r2, [[0, [0, 0]], [6, [-30, 25]]]);
			group(c, [r1, r2], with_(CLEAR, { "Merge": 40, "Edge width": 60, "Dome": 0.8, "Lens": 110, "Edge glare": 1, "Glare focus": 0.5, "Fresnel": 0.5, "Tint colour": [0.4, 0.85, 0.35], "Tint amount": 0.25 }));
		},
		// Ref 9: a thick prismatic mark inside a frosted disc with a rainbow rim. Bold black-and-white stripes drift behind
		// the mark only (its Backdrop layer, hidden), so bands slide through it and split into colour at its edges.
		"Launch Mark": function () {
			var c = comp("Launch Mark", 1080, 1080);
			four(c, "studio", [[[540, 100], [0.96, 0.96, 0.97]], [[1000, 540], [0.82, 0.82, 0.84]], [[80, 540], [0.86, 0.86, 0.88]], [[540, 1050], [0.55, 0.55, 0.58]]]);
			var disc = art(c, "disc", 860, 860, -1, [540, 540]);
			group(c, [disc], with_(FROST, { "Frost": 30, "Edge width": 50, "Iridescence": 0.55, "Iridescence size": 40, "Brightness": 0.1, "Edge glare": 0.6 }), "Liquid Glass disc");
			var stripes = solid(c, "stripes (hidden backdrop)", [1, 1, 1]);
			var vb = stripes.property("ADBE Effect Parade").addProperty("ADBE Venetian Blinds");
			vb.property("ADBE Venetian Blinds-0001").setValue(50); vb.property("ADBE Venetian Blinds-0002").setValue(-30); vb.property("ADBE Venetian Blinds-0003").setValue(150);
			var bg = solid(c, "stripes base", [0.02, 0.02, 0.03]); bg.moveAfter(stripes);
			var pc = c.layers.precompose([stripes.index, bg.index], "stripes", true); var sl = c.layer("stripes");
			sl.property("Position").setValueAtTime(0, [440, 540]); sl.property("Position").setValueAtTime(6, [700, 540]); sl.enabled = false;
			var mark = text(c, "S", 600, [540, 760], "InterTight-Black", [1, 1, 1], 0); mark.name = "mark"; mark.property("Opacity").setValue(0);
			var g = group(c, [mark], with_(DOME, { "Dome": 1, "Lens": 170, "Edge width": 90, "Dispersion": 35, "Iridescence": 0.15, "Iridescence size": 20, "Edge glare": 1, "Fresnel": 0.6, "Frost": 0 }), "Liquid Glass mark");
			g.property("ADBE Effect Parade").property(1).property("Backdrop layer").setValue(sl.index);
		}
	};

	for (var name in scenes) {
		if (only && only !== name) continue;
		try { scenes[name](); log += name + " ok; "; } catch (e) { log += name + " ERROR line " + e.line + ": " + e.toString() + "; "; }
	}

	if (!test) { app.endUndoGroup(); if (built.length) built[0].openInViewer(); if (log.indexOf("ERROR") >= 0) alert(log); return; }
	if (template) app.project.save(new File(template));
	for (var b = 0; b < built.length; b++) {
		var rq = app.project.renderQueue.items.add(built[b]);
		rq.outputModule(1).applyTemplate("TIFF Sequence with Alpha");
		rq.outputModule(1).file = new File(dir + "/" + built[b].name.replace(/ /g, "_") + "_[#####].tif");
	}
	app.project.items.addComp("LOG", 100, 100, 1, 1, 30).layers.addText("LOGSTART " + log + " LOGEND");
	app.project.save(new File(dir + "/keynote.aepx"));
	app.project.close(CloseOptions.DO_NOT_SAVE_CHANGES);
	app.endSuppressDialogs(false);
})();
