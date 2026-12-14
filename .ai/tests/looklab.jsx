// Look lab: one frame of a reference-style scene, glass settings from LG_LOOK (JSON). LG_SCENE picks the scene.
(function () {
	if ($.getenv("LG_TEST_INSTANCE") !== "1") return;
	var dir = $.getenv("LG_TEST_DIR"), scene = $.getenv("LG_SCENE") || "discs";
	var look = eval("(" + ($.getenv("LG_LOOK") || "{}") + ")");
	app.beginSuppressDialogs(); app.project.close(CloseOptions.DO_NOT_SAVE_CHANGES);
	var W = 1080, H = 1350, log = "";
	var c = app.project.items.addComp("lab", W, H, 1, 1 / 30, 30);
	function grad(cols) { // four-colour field: [[x,y],[r,g,b]] x4
		var l = c.layers.addSolid([0, 0, 0], "bg", W, H, 1, c.duration);
		var g = l.property("ADBE Effect Parade").addProperty("ADBE 4ColorGradient");
		for (var i = 0; i < 4; i++) { g.property("ADBE 4ColorGradient-000" + (1 + 2 * i)).setValue(cols[i][0]); g.property("ADBE 4ColorGradient-000" + (2 + 2 * i)).setValue(cols[i][1]); }
		return l;
	}
	function shape(name, w, h, r, pos) {
		var s = c.layers.addShape(); s.name = name;
		var v = s.property("ADBE Root Vectors Group").addProperty("ADBE Vector Group").property("ADBE Vectors Group");
		var e = v.addProperty(r < 0 ? "ADBE Vector Shape - Ellipse" : "ADBE Vector Shape - Rect");
		e.property("Size").setValue([w, h]); if (r >= 0) e.property("Roundness").setValue(r);
		v.addProperty("ADBE Vector Graphic - Fill").property("Color").setValue([1, 1, 1]);
		s.property("Position").setValue(pos); s.property("Opacity").setValue(0); return s;
	}
	function ring(name, d, pos, width, col) { // a stroked circle drawn into the backdrop (soft light curves behind the glass)
		var s = c.layers.addShape(); s.name = name;
		var v = s.property("ADBE Root Vectors Group").addProperty("ADBE Vector Group").property("ADBE Vectors Group");
		v.addProperty("ADBE Vector Shape - Ellipse").property("Size").setValue([d, d]);
		var st = v.addProperty("ADBE Vector Graphic - Stroke"); st.property("Color").setValue(col); st.property("Stroke Width").setValue(width);
		s.property("Position").setValue(pos);
		s.property("ADBE Effect Parade").addProperty("ADBE Gaussian Blur 2").property(1).setValue(width * 0.8);
		return s;
	}
	var members = [];
	try {
	if (scene === "discs") { // ref 2: dark green field, two big overlapping discs
		grad([[[200, 100], [0.05, 0.2, 0.1]], [[900, 300], [0.02, 0.08, 0.04]], [[100, 1200], [0.12, 0.36, 0.16]], [[1000, 1250], [0.01, 0.04, 0.02]]]);
		ring("light curve", 1500, [1200, 1150], 60, [0.3, 0.65, 0.35]);
		members.push(shape("disc big", 980, 980, -1, [420, 430]), shape("disc low", 900, 900, -1, [820, 1180]));
	}
	if (scene === "icons") { // Apple-style: icons on a bright gradient
		grad([[[100, 100], [1, 0.55, 0.7]], [[1000, 150], [0.45, 0.6, 1]], [[100, 1250], [1, 0.8, 0.45]], [[1000, 1300], [0.6, 0.45, 1]]]);
		ring("light curve", 1300, [700, 1500], 90, [1, 1, 1]);
		members.push(shape("icon a", 300, 300, 72, [340, 560]), shape("icon b", 300, 300, 72, [700, 560]), shape("pill", 760, 170, 85, [540, 950]));
	}
	var g = c.layers.addSolid([1, 1, 1], "Liquid Glass", W, H, 1, c.duration); g.adjustmentLayer = true;
	var fx = g.property("ADBE Effect Parade").addProperty("CGSudo Liquid Glass");
	var slots = ["Shape from layer", "Layer 2", "Layer 3", "Layer 4"];
	for (var i = 0; i < members.length; i++) fx.property(slots[i]).setValue(members[i].index);
	for (var k in look) { try { fx.property(k).setValue(look[k]); } catch (e) { log += "bad " + k + "; "; } }
	} catch (err) { log += "ERROR line " + err.line + ": " + err.toString(); }
	var rq = app.project.renderQueue.items.add(c); rq.outputModule(1).applyTemplate("TIFF Sequence with Alpha"); rq.outputModule(1).file = new File(dir + "/lab_[#####].tif");
	app.project.items.addComp("LOG", 100, 100, 1, 1, 30).layers.addText("LOGSTART " + log + " LOGEND");
	app.project.save(new File(dir + "/keynote.aepx")); app.project.close(CloseOptions.DO_NOT_SAVE_CHANGES); app.endSuppressDialogs(false);
})();
