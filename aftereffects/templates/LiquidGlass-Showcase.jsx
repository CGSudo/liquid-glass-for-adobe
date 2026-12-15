// Liquid Glass showcase: one comp per reference look, built in the open project with Liquid Glass for After Effects.
// Use: File > Scripts > Run Script File... with Liquid Glass 0.9.0 or later.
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
	var chapters = [
		["00", "Read me"],
		["01", "Start here", "Follow a single glass lens, then see how separate glass layers overlap."],
		["02", "Liquid merge & layers", "Fuse shapes with one effect and give each layer its own glass settings."],
		["03", "Text", "Use editable type as the outline for glass marks and reveals."],
		["04", "Motion & UI", "Animate controls for widgets, a player and glass ribbons."],
		["05", "3D & advanced", "Work with camera depth and fluted glass."],
		["99", "Support precomps", "See the animated backdrop that feeds Launch Mark."]
	];
	var folders = {};
	for (var chapter = 0; chapter < chapters.length; chapter++) {
		var row = chapters[chapter], item = app.project.items.addFolder(row[0] + " " + row[1]);
		item.parentFolder = folder;
		folders[row[0]] = item;
	}

	// ---- helpers ----
	function comp(chapter, name, w, h) {
		var c = app.project.items.addComp(chapter + " " + name, w, h, 1, 6, 30);
		c.parentFolder = folders[chapter]; c.bgColor = [0, 0, 0]; built.push(c);
		return c;
	}
	function solid(c, name, col) { return c.layers.addSolid(col || [0, 0, 0], name, c.width, c.height, 1, c.duration); }
	function controls(c, entries) {
		var n = c.layers.addNull(c.duration); n.name = "Controls";
		var parade = n.property("ADBE Effect Parade");
		for (var i = 0; i < entries.length; i++) {
			var slider = parade.addProperty("ADBE Slider Control");
			slider.name = entries[i][0];
			var p = slider.property(1), initial = entries[i][1];
			if (entries[i].length === 3) {
				p.setValueAtTime(0, 0);
				p.setValueAtTime(entries[i][2], initial);
			} else p.setValue(initial);
		}
		n.moveToBeginning();
	}
	function slider(name) { return 'thisComp.layer("Controls").effect("' + name + '")(1)'; }
	function effect(layer) { return layer.property("ADBE Effect Parade").property(1); }
	function bind(prop, expression) {
		prop.expression = expression;
		if (prop.expressionError) throw new Error(prop.name + ": " + prop.expressionError);
	}
	function link(layer, property, label, lo, hi) {
		bind(effect(layer).property(property), "clamp(" + slider(label) + ", " + lo + ", " + hi + ")");
	}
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
	function shapeGroup(layer) {
		return layer.property("ADBE Root Vectors Group").addProperty("ADBE Vector Group").property("ADBE Vectors Group");
	}
	function rectangle(v, w, h, r, col, pos) {
		var e = v.addProperty(r < 0 ? "ADBE Vector Shape - Ellipse" : "ADBE Vector Shape - Rect");
		e.property("Size").setValue([w, h]); if (r >= 0) e.property("Roundness").setValue(r);
		if (pos) e.property("Position").setValue(pos);
		v.addProperty("ADBE Vector Graphic - Fill").property("Color").setValue(col || [1, 1, 1]);
	}
	function art(c, name, w, h, r, pos, col) { // glass outline: white fill, 0% opacity (still selectable)
		var s = c.layers.addShape(); s.name = name;
		rectangle(shapeGroup(s), w, h, r, col);
		s.property("Position").setValue(pos);
		if (!col) s.property("Opacity").setValue(0);
		return s;
	}
	function silhouette(c, name, path, col) {
		var s = c.layers.addShape(); s.name = name;
		var v = shapeGroup(s), shape = new Shape();
		shape.vertices = path.v; shape.inTangents = path.i; shape.outTangents = path.o; shape.closed = true;
		v.addProperty("ADBE Vector Shape - Group").property("ADBE Vector Shape").setValue(shape);
		v.addProperty("ADBE Vector Graphic - Fill").property("Color").setValue(col);
		return s;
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
	function overrideProp(glassLayer, slot, offset) {
		var id = "000" + (126 + 8 * slot + offset);
		return effect(glassLayer).property("CGSudo Liquid Glass-" + id.substr(id.length - 4));
	}
	function override(glassLayer, k, v) {
		function p(off) { return overrideProp(glassLayer, k, off); }
		p(0).setValue(1);
		if (v.bulge !== undefined) p(1).setValue(v.bulge);
		if (v.lens !== undefined) p(2).setValue(v.lens);
		if (v.frost !== undefined) p(3).setValue(v.frost);
		if (v.tint) p(4).setValue(v.tint);
		if (v.tintAmount !== undefined) p(5).setValue(v.tintAmount);
	}
	function ease(prop) { for (var i = 1; i <= prop.numKeys; i++) { var e = new KeyframeEase(0, i === 1 ? 33 : 80); try { prop.setTemporalEaseAtKey(i, [e], [e]); } catch (x) { prop.setTemporalEaseAtKey(i, [e, e], [e, e]); } } }
	function move(layer, keys) { var p = layer.property("Position"); for (var i = 0; i < keys.length; i++) p.setValueAtTime(keys[i][0], keys[i][1]); ease(p); }
	function drift(layer, label) {
		bind(layer.property("Position"), "var origin = key(1).value; origin + (value - origin) * " + slider(label) + " / 100;");
	}
	function curve(pts) { var n = pts.length, v = [], i = [], o = []; for (var k = 0; k < n; k++) { v.push(pts[k][0]); i.push(pts[k][1] || [0, 0]); o.push(pts[k][2] || [0, 0]); } return { v: v, i: i, o: o }; }

	// The three Apple looks (shared with Photoshop: looks.js), as control values.
	var CLEAR = { "Shine": 1, "Lens": 60, "Dispersion": 25, "Frost": 0, "Brightness": 0, "Vividness": 1.15, "Emboss": 0, "Edge glare": 0.9, "Glare focus": 0.35, "Glare size": 30, "Fresnel": 0.4 };
	var FROST = { "Shine": 1, "Lens": 50, "Dispersion": 20, "Frost": 18, "Brightness": 0.08, "Vividness": 1.2, "Emboss": 0, "Edge glare": 0.8, "Glare focus": 0.3, "Glare size": 24, "Fresnel": 0.35, "Sharp rim": 0.85 };
	var DOME = { "Shine": 0.6, "Lens": 120, "Dispersion": 40, "Frost": 0, "Brightness": 0.02, "Vividness": 1.1, "Emboss": 0, "Sheen": 0.3, "Edge glare": 1, "Glare focus": 0.6, "Glare size": 20, "Fresnel": 0.6, "Dome": 0.35 };
	function with_(base, extra) { var o = {}, k; for (k in base) o[k] = base[k]; for (k in extra) o[k] = extra[k]; return o; }

	function readMe() {
		var c = comp("00", "READ ME", 1920, 1080);
		var ink = [16 / 255, 18 / 255, 22 / 255], blue = [0, 87 / 255, 1];
		var left = ParagraphJustification.LEFT_JUSTIFY;
		solid(c, "Ink", ink);
		art(c, "Blue rule", 1680, 6, 0, [960, 290], blue);
		text(c, "Liquid Glass showcase", 84, [120, 155], null, null, 0, left);
		text(c, "Open any example, then select Controls and press E to see its sliders.",
			34, [120, 235], "Inter-Regular", null, 0, left);
		for (var i = 1; i < chapters.length; i++) {
			var row = chapters[i], y = 385 + (i - 1) * 105;
			text(c, row[0] + "  " + row[1], 34, [120, y], null, null, 0, left);
			text(c, row[2], 32, [620, y], "Inter-Regular", null, 0, left);
		}
	}

	function threeLayerDemo(name, withOverrides) {
		var c = comp("02", name, 1920, 1080);
		four(c, "Backdrop", [[[160, 120], [0.13, 0.25, 0.42]], [[1750, 100], [0.21, 0.32, 0.53]], [[160, 980], [0.36, 0.18, 0.29]], [[1750, 980], [0.47, 0.24, 0.18]]]);
		for (var i = 0; i < 9; i++) {
			stroke(c, "Backdrop stripe " + (i + 1), curve([[[-40, 820 + 52 * i]], [[1960, 140 + 52 * i]]]), 5, [0.7, 0.79, 0.92]);
		}
		var center = art(c, "1  Shared glass", 310, 310, -1, [960, 540]);
		var left = art(c, withOverrides ? "2  Blue bulge" : "2  Left disc", 250, 250, -1, [500, 540]);
		var right = art(c, withOverrides ? "3  Extra frost" : "3  Right disc", 250, 250, -1, [1420, 540]);
		move(left, [[0, [500, 540]], [3, [750, 540]], [6, [500, 540]]]);
		move(right, [[0, [1420, 540]], [3, [1170, 540]], [6, [1420, 540]]]);
		var glass = group(c, [center, left, right], with_(CLEAR, { "Merge": 70, "Edge width": 34, "Liquid": 1 }));
		effect(glass).property("Layers").setValue(4); // Popup order in GlassHost.h is Auto, 1, 2, 3, ...
		var sliders = [["Motion amount (%)", 100], ["Merge reach (px)", 70]];
		if (withOverrides) {
			override(glass, 1, { bulge: 0.9, lens: 60, frost: 0, tint: [0, 87 / 255, 1, 1], tintAmount: 0.45 });
			override(glass, 2, { lens: 60, frost: 45 });
			sliders.push(["Layer 2 Bulge", 0.9], ["Layer 2 Tint amount", 0.45], ["Layer 3 Frost (px)", 45]);
		}
		controls(c, sliders);
		drift(left, "Motion amount (%)"); drift(right, "Motion amount (%)");
		link(glass, "Merge", "Merge reach (px)", 0, 200);
		if (withOverrides) {
			bind(overrideProp(glass, 1, 1), "clamp(" + slider("Layer 2 Bulge") + ", 0, 1)");
			bind(overrideProp(glass, 1, 5), "clamp(" + slider("Layer 2 Tint amount") + ", 0, 1)");
			bind(overrideProp(glass, 2, 3), "clamp(" + slider("Layer 3 Frost (px)") + ", 0, 200)");
		}
	}

	// ---- scenes ----
	var scenes = {
		"READ ME": readMe,
		"Multi-layer glass": function () { threeLayerDemo("Multi-layer glass", false); },
		"Per-layer override": function () { threeLayerDemo("Per-layer override", true); },
		// Ref 2: two big clear discs overlapping on deep green; layered (two groups), so each keeps its own rim.
		"Green Discs": function () {
			var c = comp("01", "Green Discs", 1080, 1350);
			four(c, "field", [[[160, 120], [0.06, 0.24, 0.12], [260, 220]], [[960, 260], [0.02, 0.09, 0.05]], [[120, 1250], [0.14, 0.42, 0.2], [240, 1120]], [[1000, 1280], [0.01, 0.05, 0.03]]]);
			stroke(c, "light curve", curve([[[1150, 380], [0, 0], [-260, 260]], [[560, 980], [160, -260], [-160, 260]], [[-80, 1420]]]), 70, [0.42, 0.85, 0.46], 40);
			vignette(c, 0.35);
			var big = art(c, "disc upper", 940, 940, -1, [430, 430]), low = art(c, "disc lower", 860, 860, -1, [800, 1150]);
			move(big, [[0, [400, 410]], [6, [450, 450]]]); move(low, [[0, [830, 1180]], [6, [780, 1120]]]);
			group(c, [big], with_(CLEAR, { "Lens": 70, "Edge width": 46 }), "Liquid Glass upper");
			group(c, [low], with_(CLEAR, { "Lens": 70, "Edge width": 46 }), "Liquid Glass lower");
			controls(c, [["Disc drift (%)", 100]]);
			drift(big, "Disc drift (%)"); drift(low, "Disc drift (%)");
		},
		// Ref 3: clear glass weather widget over a leafy green backdrop; thin white type.
		"Glass Widget": function () {
			var c = comp("04", "Glass Widget", 1080, 1350);
			var f = solid(c, "foliage"), fn = f.property("ADBE Effect Parade").addProperty("ADBE Fractal Noise");
			fn.property("Contrast").setValue(160); fn.property("Brightness").setValue(-10);
			fn.property("Scale").setValue(260); fn.property("Complexity").setValue(5);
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
			controls(c, [["Weather drift (deg/s)", 10]]);
			bind(effect(f).property("Evolution"), "time * " + slider("Weather drift (deg/s)"));
		},
		// Ref 5: frosted music player card over glossy blue and peach waves.
		"Music Player": function () {
			var c = comp("04", "Music Player", 1920, 1080);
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
			var playhead = art(c, "playhead", 16, 16, -1, [400, 560], [1, 1, 1]);
			controls(c, [["Player progress (%)", 85, 6]]);
			bind(playhead.property("Position"), "[400 + 6 * clamp(" + slider("Player progress (%)") + ", 0, 100), value[1]]");
		},
		// Liquid merge: three drops meet, fuse, split.
		"Liquid Merge": function () {
			var c = comp("02", "Liquid Merge", 1920, 1080);
			four(c, "field", [[[200, 120], [1, 0.55, 0.7]], [[1750, 150], [0.45, 0.6, 1]], [[200, 980], [1, 0.8, 0.45]], [[1750, 1000], [0.6, 0.45, 1]]]);
			stroke(c, "light", curve([[[-100, 900], [0, 0], [700, -500]], [[2050, 200]]]), 110, [1, 1, 1], 45);
			var a = art(c, "drop a", 300, 300, -1, [600, 540]), b = art(c, "drop b", 220, 220, -1, [1320, 500]), d = art(c, "drop c", 170, 170, -1, [960, 220]);
			move(a, [[0, [520, 560]], [2.2, [880, 560]], [4.4, [640, 600]]]);
			move(b, [[0, [1400, 500]], [2.2, [1060, 520]], [4.4, [1300, 420]]]);
			move(d, [[0, [960, 160]], [2.2, [960, 420]], [4.4, [1000, 860]]]);
			group(c, [a, b, d], with_(CLEAR, { "Merge": 90, "Edge width": 34, "Liquid": 1, "Viscosity": 50, "Stretch": 25, "Ripples": 15 }));
			controls(c, [["Merge cycle speed (%)", 100]]);
			var cycle = "valueAtTime(time * Math.max(0, " + slider("Merge cycle speed (%)") + ") / 100)";
			bind(a.property("Position"), cycle); bind(b.property("Position"), cycle); bind(d.property("Position"), cycle);
		},
		// Ref 4: a glass bubble: a full dome lens with a thin-film rainbow, magnifying the meadow behind it.
		"Glass Bubble": function () {
			var c = comp("01", "Glass Bubble", 1080, 1350);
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
			controls(c, [["Bubble bob (%)", 100]]);
			drift(b, "Bubble bob (%)");
		},
		// Overrides: a big clear bubble and a small, rounder, tinted one in ONE merged body (Override on Layer 2).
		"Bubble Pair": function () {
			var c = comp("02", "Bubble Pair", 1920, 1080);
			four(c, "field", [[[200, 120], [0.55, 0.78, 1]], [[1750, 150], [0.96, 0.7, 0.86]], [[200, 980], [0.98, 0.86, 0.6]], [[1750, 1000], [0.5, 0.48, 0.98]]]);
			stroke(c, "light", curve([[[-100, 760], [0, 0], [800, -420]], [[2050, 260]]]), 90, [1, 1, 1], 40);
			var big = art(c, "big bubble", 520, 520, -1, [820, 540]), small = art(c, "small bubble", 240, 240, -1, [1240, 470]);
			// The outlines overlap at closest approach, so the bridge needs no temporal stretch.
			var g = group(c, [big, small], with_(CLEAR, { "Merge": 24, "Edge width": 50, "Liquid": 0 }));
			override(g, 1, { bulge: 1, lens: 150, frost: 0, tint: [0.4, 0.8, 1], tintAmount: 0.3 });
			controls(c, [["Orbit speed (%)", 100], ["Closest approach (px)", 330], ["Merge reach (px)", 24]]);
			bind(small.property("Position"),
				"var phase = time * Math.PI / 3 * " + slider("Orbit speed (%)") + " / 100;\n" +
				"var near = clamp(" + slider("Closest approach (px)") + ", 260, 560);\n" +
				"[820 + near + (580 - near) * (1 + Math.cos(phase)) / 2, 500 - 80 * Math.cos(phase / 2)]");
			link(g, "Merge", "Merge reach (px)", 0, 200);
		},
		// Ref 8: an original glass mark on black, lit from behind in orange and blue: it glows with nothing behind it.
		"Glass Mark": function () {
			var c = comp("03", "Glass Mark", 1080, 1080);
			solid(c, "dark studio", [0.012, 0.012, 0.018]);
			var bands = c.layers.addShape(); bands.name = "Amber and blue (hidden backdrop)";
			bands.property("Position").setValue([0, 0]);
			for (var k = 0; k < 2; k++) {
				rectangle(shapeGroup(bands), 200, 1500, 60, k === 0 ? [0.97, 0.38, 0.075] : [0.08, 0.36, 1], [540, 540]);
			}
			rectangle(shapeGroup(bands), 1080, 1080, 0, [0.016, 0.018, 0.028], [540, 540]);
			bands.property("ADBE Effect Parade").addProperty("ADBE Gaussian Blur 2").property(1).setValue(65);
			bands.enabled = false;
			var mark = text(c, "S", 760, [540, 800], "InterTight-Black", [1, 1, 1], 0); mark.name = "mark"; mark.property("Opacity").setValue(0);
			var g = group(c, [mark], with_(DOME, { "Dome": 0.7, "Lens": 90, "Edge width": 70, "Backlight": 0.35, "Main light colour": [1, 0.55, 0.15], "Opposite light colour": [0.25, 0.5, 1], "Edge glare": 1, "Glare focus": 0.4, "Glare size": 40, "Fresnel": 0.5, "Brightness": 0.05 }));
			effect(g).property("Backdrop layer").setValue(bands.index);
			controls(c, [["Sweep speed (%)", 100], ["Sweep travel (px)", 295], ["Brightness", 0.05], ["Lens strength", 90]]);
			for (var i = 0; i < 2; i++) {
				var v = bands.property("ADBE Root Vectors Group").property(i + 1).property("ADBE Vectors Group");
				var dir = i === 0 ? 1 : -1;
				bind(v.property(1).property("Position"),
					"var phase = time * Math.PI / 3 * " + slider("Sweep speed (%)") + " / 100;\n" +
					"[540 + " + dir + " * " + slider("Sweep travel (px)") + " * Math.cos(phase), 540]");
			}
			link(g, "Brightness", "Brightness", -1, 1);
			link(g, "Lens", "Lens strength", 0, 200);
		},
		// Ref 7: fluted (reeded) glass slicing the coral vase as it passes behind the cabinet door.
		"Fluted Glass": function () {
			var c = comp("05", "Fluted Glass", 1080, 1350);
			four(c, "cream cabinet", [[[100, 100], [0.93, 0.86, 0.72]], [[980, 100], [0.81, 0.71, 0.56]], [[100, 1250], [0.87, 0.77, 0.62]], [[980, 1250], [0.72, 0.60, 0.45]]]);
			for (var i = 0; i < 3; i++) {
				var y = 385 + 430 * i;
				art(c, "shelf shadow " + (i + 1), 1080, 38, 0, [540, y + 17], [0.63, 0.50, 0.36]);
				art(c, "cream shelf " + (i + 1), 1080, 16, 0, [540, y + 8], [0.96, 0.89, 0.75]);
			}
			var vase = silhouette(c, "coral vase", curve([
				[[-42, -300]], [[42, -300]], [[49, -232], [-8, -24], [12, 32]],
				[[127, -124], [0, -45], [0, 62]], [[76, 0], [44, 0]], [[-76, 0], [0, 0], [-44, 0]],
				[[-127, -124], [0, 62], [0, -45]], [[-49, -232], [-12, 32], [8, -24]]
			]), [0.85, 0.27, 0.21]);
			vase.property("Position").setValue([185, 815]);
			var pane = art(c, "reeded cabinet door", 530, 1110, 4, [730, 675]);
			var g = group(c, [pane], { "Flutes": 1, "Flute width": 54, "Frost": 3, "Lens": 20, "Edge width": 4, "Shine": 0.9, "Emboss": 0, "Brightness": 0.04, "Vividness": 1.08, "Dispersion": 18 });
			var frame = c.layers.addShape(); frame.name = "door frame";
			frame.property("Position").setValue([730, 675]);
			var wood = [0.33, 0.22, 0.14];
			rectangle(shapeGroup(frame), 566, 20, 2, wood, [0, -555]);
			rectangle(shapeGroup(frame), 566, 20, 2, wood, [0, 555]);
			rectangle(shapeGroup(frame), 20, 1110, 2, wood, [-265, 0]);
			rectangle(shapeGroup(frame), 20, 1110, 2, wood, [265, 0]);
			controls(c, [["Vase travel (px)", 580], ["Speed (%)", 100], ["Flute width (px)", 54], ["Flute strength", 1]]);
			bind(vase.property("Position"),
				"var phase = time * Math.PI / 3 * " + slider("Speed (%)") + " / 100;\n" +
				"[value[0] + " + slider("Vase travel (px)") + " * (1 - Math.cos(phase)) / 2, value[1]]");
			link(g, "Flute width", "Flute width (px)", 2, 100);
			link(g, "Flutes", "Flute strength", 0, 1);
		},
		// Ref 6: frosted blue glass slabs in 3D perspective, with visible thickness. 3D layers work as Liquid layers as they are.
		"Glass Slabs 3D": function () {
			var c = comp("05", "Glass Slabs 3D", 1080, 1350);
			four(c, "pale", [[[150, 150], [0.93, 0.96, 1]], [[950, 150], [0.82, 0.9, 1]], [[150, 1250], [0.78, 0.86, 0.98]], [[950, 1250], [0.9, 0.94, 1]]]);
			var floor = art(c, "soft floor shadow", 620, 800, -1, [540, 0], [0.20, 0.26, 0.36]);
			floor.threeDLayer = true;
			floor.property("Position").setValue([540, 927, -15]);
			floor.property("ADBE Transform Group").property("ADBE Rotate X").setValue(90);
			floor.property("Opacity").setValue(27);
			floor.property("ADBE Effect Parade").addProperty("ADBE Gaussian Blur 2").property(1).setValue(74);

			// Profile coordinates are [depth, height from y=710]. The ledges meet the tread planes.
			var stairs = curve([[[-349, 130]], [[-120, 130]], [[-120, 0]], [[120, 0]],
				[[120, -130]], [[349, -130]], [[349, -45]], [[-349, 215]]]);
			var railWidth = 52;
			for (var side = 0; side < 2; side++) {
				var x = 300 + 480 * side, name = "stringer " + (side + 1);
				for (var face = 0; face < 2; face++) {
					var wall = silhouette(c, name + (face ? " right face" : " left face"), stairs, [0.19, 0.21, 0.25]);
					wall.threeDLayer = true;
					wall.property("Position").setValue([x + (face - 0.5) * railWidth, 710, 0]);
					wall.property("ADBE Transform Group").property("ADBE Rotate Y").setValue(-90);
				}
				for (var edge = 0; edge < stairs.v.length; edge++) {
					var a = stairs.v[edge], b = stairs.v[(edge + 1) % stairs.v.length];
					var dz = b[0] - a[0], dy = b[1] - a[1];
					var colour = dy === 0 ? [0.30, 0.33, 0.38] : [0.15, 0.17, 0.21];
					var cap = art(c, name + " edge " + (edge + 1), railWidth, Math.sqrt(dz * dz + dy * dy), 0, [0, 0], colour);
					cap.threeDLayer = true;
					cap.property("Position").setValue([x, 710 + (a[1] + b[1]) / 2, (a[0] + b[0]) / 2]);
					cap.property("ADBE Transform Group").property("ADBE Rotate X").setValue(Math.atan2(dz, dy) * 180 / Math.PI);
				}
			}
			var cam = c.layers.addCamera("camera", [540, 675]);
			var treads = [], glasses = [];
			for (var k = 2; k >= 0; k--) {
				var p = art(c, "tread " + (k + 1), 620, 218, 12, [0, 0]); p.threeDLayer = true;
				p.property("Position").setValue([540, 840 - 130 * k, -240 + 240 * k]);
				p.property("ADBE Transform Group").property("ADBE Rotate X").setValue(90);
				treads[k] = p;
				glasses[k] = group(c, [p], with_(FROST, { "Frost": 22, "Edge width": 28, "Thickness": 22, "Thickness angle": 150, "Tint colour": [0.6, 0.78, 1], "Tint amount": 0.15 }), "Liquid Glass tread " + (k + 1));
			}
			controls(c, [["Build progress (%)", 100, 3.2], ["Tread stagger (%)", 21], ["Camera orbit (deg)", 25], ["Thickness (px)", 22]]);
			for (var i = 0; i < treads.length; i++) {
				var timing = "var delay = " + i + " * clamp(" + slider("Tread stagger (%)") + ", 0, 35);\n" +
					"var progress = " + slider("Build progress (%)") + ";\n";
				bind(treads[i].property("Position"), timing +
					"var offset = 1 - ease(progress, delay, delay + 30, 0, 1);\n" +
					"[value[0] + 260 * offset, value[1] - 120 * offset, value[2]]");
				bind(glasses[i].property("Opacity"), timing + "ease(progress, delay, delay + 12, 0, 100)");
				link(glasses[i], "Thickness", "Thickness (px)", 0, 100);
			}
			var transform = cam.property("ADBE Transform Group");
			cam.autoOrient = AutoOrientType.CAMERA_OR_POINT_OF_INTEREST;
			transform.property("Point of Interest").setValue([540, 710, 0]);
			bind(transform.property("ADBE Position"),
				"var a = degreesToRadians(-22 + ease(time, 3.2, 5.8, 0, " + slider("Camera orbit (deg)") + "));\n" +
				"[540 + 1550 * Math.sin(a), 55, -1550 * Math.cos(a)]");
		},
		// Ref 1: thick glossy glass ribbons on soft green: stroked paths are glass too.
		"Glass Ribbons": function () {
			var c = comp("04", "Glass Ribbons", 1080, 1350);
			four(c, "mint", [[[100, 100], [0.86, 0.92, 0.84]], [[980, 120], [0.72, 0.84, 0.7]], [[100, 1250], [0.42, 0.66, 0.4]], [[980, 1250], [0.2, 0.42, 0.22]]]);
			stroke(c, "glow", curve([[[1150, 200], [0, 0], [-400, 300]], [[500, 800], [200, -300], [-200, 300]], [[-100, 1400]]]), 220, [0.35, 0.7, 0.3], 120);
			var r1 = stroke(c, "ribbon a", curve([[[1200, 100], [0, 0], [-500, 380]], [[520, 760], [240, -330], [-240, 330]], [[-150, 1450]]]), 120, [1, 1, 1], 0);
			var r2 = stroke(c, "ribbon b", curve([[[1250, 700], [0, 0], [-300, 60]], [[620, 940], [260, -120], [-300, 140]], [[-150, 1300]]]), 90, [1, 1, 1], 0);
			r1.property("Opacity").setValue(0); r2.property("Opacity").setValue(0);
			move(r1, [[0, [0, 0]], [6, [30, -20]]]); move(r2, [[0, [0, 0]], [6, [-30, 25]]]);
			group(c, [r1, r2], with_(CLEAR, { "Merge": 40, "Edge width": 60, "Dome": 0.8, "Lens": 110, "Edge glare": 1, "Glare focus": 0.5, "Fresnel": 0.5, "Tint colour": [0.4, 0.85, 0.35], "Tint amount": 0.25 }));
			controls(c, [["Ribbon sway (%)", 100]]);
			drift(r1, "Ribbon sway (%)"); drift(r2, "Ribbon sway (%)");
		},
		// Ref 9: a prismatic mark inside a frosted disc. Soft pastel bands drift through the mark's hidden backdrop.
		"Launch Mark": function () {
			var c = comp("03", "Launch Mark", 1080, 1080);
			four(c, "studio", [[[540, 100], [0.96, 0.96, 0.97]], [[1000, 540], [0.82, 0.82, 0.84]], [[80, 540], [0.86, 0.86, 0.88]], [[540, 1050], [0.55, 0.55, 0.58]]]);
			var disc = art(c, "disc", 860, 860, -1, [540, 540]);
			var discGlass = group(c, [disc], with_(FROST, { "Frost": 30, "Edge width": 50, "Iridescence": 0.55, "Iridescence size": 40, "Brightness": 0.1, "Edge glare": 0.6 }), "Liquid Glass disc");
			var pc = app.project.items.addComp("99 Launch Mark \u2014 Stripe Backdrop", c.width, c.height, 1, c.duration, c.frameRate);
			pc.parentFolder = folders["99"];
			solid(pc, "light grey stripe base", [0.88, 0.88, 0.90]);
			var stripes = pc.layers.addShape(); stripes.name = "soft prismatic stripes";
			var pastel = [[0.99, 0.99, 1], [0.76, 0.88, 0.99], [0.88, 0.81, 0.98], [0.99, 0.85, 0.78]];
			for (var band = 0; band < 15; band++) {
				rectangle(shapeGroup(stripes), 180, 2400, 0, pastel[band % pastel.length], [(band - 7) * 180, 0]);
			}
			stripes.property("Position").setValue([540, 540]);
			stripes.property("Rotation").setValue(-30);
			stripes.property("ADBE Effect Parade").addProperty("ADBE Gaussian Blur 2").property(1).setValue(55);
			controls(pc, [["Stripe travel (px)", 700]]);
			bind(stripes.property("Position"), "[value[0] + " + slider("Stripe travel (px)") + " * (time / thisComp.duration - 0.5), value[1]]");
			var sl = c.layers.add(pc); sl.enabled = false; sl.timeRemapEnabled = true;
			var mark = text(c, "S", 600, [540, 760], "InterTight-Black", [1, 1, 1], 0); mark.name = "mark"; mark.property("Opacity").setValue(0);
			var g = group(c, [mark], with_(DOME, { "Dome": 1, "Lens": 110, "Edge width": 90, "Dispersion": 16, "Iridescence": 0.15, "Iridescence size": 20, "Edge glare": 0.65, "Fresnel": 0.6, "Frost": 18 }), "Liquid Glass mark");
			effect(g).property("Backdrop layer").setValue(sl.index);
			controls(c, [["Reveal progress (%)", 100, 2.2], ["Settle amount (px)", 96], ["Stripe speed (%)", 100], ["Dispersion", 16]]);
			var reveal = slider("Reveal progress (%)");
			bind(disc.property("Scale"), "var size = ease(" + reveal + ", 0, 72, 2, 100); [size, size]");
			bind(discGlass.property("Opacity"), "ease(" + reveal + ", 0, 12, 0, 100)");
			bind(mark.property("Position"),
				"var offset = ease(" + reveal + ", 40, 100, " + slider("Settle amount (px)") + ", 0);\n" +
				"[value[0], value[1] + offset]");
			bind(g.property("Opacity"), "ease(" + reveal + ", 40, 68, 0, 100)");
			bind(sl.property("ADBE Time Remapping"),
				"clamp((time - 2.2) * " + slider("Stripe speed (%)") + " / 100, 0, thisComp.duration - thisComp.frameDuration)");
			link(g, "Dispersion", "Dispersion", 0, 100);
		}
	};

	for (var name in scenes) {
		if (only && only !== name) continue;
		try { scenes[name](); log += built[built.length - 1].name + " ok; "; } catch (e) { log += name + " ERROR line " + e.line + ": " + e.toString() + "; "; }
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
