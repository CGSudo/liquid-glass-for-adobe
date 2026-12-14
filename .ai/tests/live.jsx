// Live test of the plug-in's own idle-hook conversion: drop Liquid Glass on two shapes and a text layer, wait for AE's idle,
// then record what the plug-in built. Only in the instance started with LG_TEST_INSTANCE=1.
(function () {
	if ($.getenv("LG_TEST_INSTANCE") !== "1") return;
	var dir = $.getenv("LG_TEST_DIR");
	app.beginSuppressDialogs();
	app.project.close(CloseOptions.DO_NOT_SAVE_CHANGES);
	app.newProject();
	var c = app.project.items.addComp("live", 1280, 720, 1, 2, 30);
	c.openInViewer();
	var bg = c.layers.addSolid([0.2, 0.3, 0.8], "bg", 1280, 720, 1, 2);
	bg.property("ADBE Effect Parade").addProperty("ADBE Ramp");
	function circle(name, x) { var s = c.layers.addShape(); s.name = name; var v = s.property("ADBE Root Vectors Group").addProperty("ADBE Vector Group").property("ADBE Vectors Group");
		v.addProperty("ADBE Vector Shape - Ellipse").property("Size").setValue([220, 220]); v.addProperty("ADBE Vector Graphic - Fill").property("Color").setValue([1, 0, 0]);
		s.property("Position").setValue([x, 360]); return s; }
	var a = circle("first", 500), b = circle("second", 760);
	var t = c.layers.addText("LIVE"); t.property("Position").setValue([640, 600]);
	a.property("ADBE Effect Parade").addProperty("CGSudo Liquid Glass");
	b.property("ADBE Effect Parade").addProperty("CGSudo Liquid Glass");
	t.property("ADBE Effect Parade").addProperty("CGSudo Liquid Glass");
	$.global.lgCheck = function () {
		var log = "", groups = 0, G = null;
		for (var k = 1; k <= c.numLayers; k++) {
			var l = c.layer(k);
			log += l.name + "(fx=" + l.property("ADBE Effect Parade").numProperties + ",op=" + l.property("Opacity").value + (l.adjustmentLayer ? ",adj" : "") + ") ";
			if (l.name === "Liquid Glass") { groups++; G = l; }
		}
		if (G) { var fx = G.property("ADBE Effect Parade").property(1);
			log += "| slots " + fx.property("Shape from layer").value + "," + fx.property("Layer 2").value + "," + fx.property("Layer 3").value + " groupIdx=" + G.index; }
		log += " | groups=" + groups;
		var q = app.project.renderQueue.items.add(c); q.timeSpanStart = 0; q.timeSpanDuration = 1 / 30;
		q.outputModule(1).applyTemplate("TIFF Sequence with Alpha"); q.outputModule(1).file = new File(dir + "/live_[#####].tif");
		app.project.items.addComp("LOG", 100, 100, 1, 1, 30).layers.addText("LOGSTART " + log + " LOGEND");
		app.project.save(new File(dir + "/live.aepx"));
	};
	app.scheduleTask("$.global.lgCheck()", 8000, false); // the plug-in converts on AE's idle in between
})();
