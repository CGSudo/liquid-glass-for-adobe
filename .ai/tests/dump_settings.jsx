// Dumps every layer, transform, shape/text content and effect value of the open project's comps, one line per fact,
// into a LOG comp text layer (scripts can't write files by default), then saves to LG_TEST_DIR/dump.aepx.
// Line format: C|comp|w|h|dur|fps  L|comp|index|name|type|flags  P|comp|index|group|property|value  (values: numbers rounded,
// arrays comma-joined; animated: "anim k=t:v; ...").
(function () {
	if ($.getenv("LG_TEST_INSTANCE") !== "1") return;
	var dir = $.getenv("LG_TEST_DIR"), src = $.getenv("LG_DUMP_PROJECT");
	app.beginSuppressDialogs();
	app.open(new File(src));
	var out = [];
	function r(v) { return Math.round(v * 1000) / 1000; }
	function val(v) {
		if (v === null || v === undefined) return "";
		if (typeof v === "number") return String(r(v));
		if (typeof v === "boolean") return v ? "on" : "off";
		if (v instanceof Array) { var a = []; for (var i = 0; i < v.length; i++) a.push(typeof v[i] === "number" ? r(v[i]) : v[i]); return a.join(","); }
		if (v instanceof TextDocument) return "font=" + v.font + ";size=" + r(v.fontSize) + ";tracking=" + v.tracking + ";fill=" + val(v.fillColor) + ";text=" + String(v.text).replace(/[\r\n|]/g, " ");
		if (v instanceof Shape) return "path(" + v.vertices.length + " points)";
		return String(v).replace(/[\r\n|]/g, " ");
	}
	function prop(p) {
		if (p.numKeys && p.numKeys > 0) {
			var k = []; for (var i = 1; i <= p.numKeys; i++) k.push(r(p.keyTime(i)) + "s:" + val(p.keyValue(i)));
			return "anim " + k.join("; ") + (p.expressionEnabled ? " expr" : "");
		}
		var s = val(p.value);
		return p.expressionEnabled ? s + " (expression)" : s;
	}
	function walk(group, path, c, li, skipNames) {
		for (var i = 1; i <= group.numProperties; i++) {
			var p = group.property(i);
			if (!p || (p.enabled === false && p.propertyType !== PropertyType.PROPERTY)) continue;
			var name = path ? path + " > " + p.name : p.name;
			if (p.propertyType === PropertyType.PROPERTY) {
				if (p.propertyValueType === PropertyValueType.NO_VALUE || p.propertyValueType === PropertyValueType.CUSTOM_VALUE) continue;
				var mn = p.matchName;
				out.push("P|" + c.name + "|" + li + "|" + path + "|" + p.name + "|" + mn + "|" + prop(p));
			} else walk(p, name, c, li, skipNames);
		}
	}
	for (var j = 1; j <= app.project.numItems; j++) {
		var c = app.project.item(j);
		if (!(c instanceof CompItem) || c.name === "LOG" || c.name === "stripes") continue;
		out.push("C|" + c.name + "|" + c.width + "|" + c.height + "|" + r(c.duration) + "|" + c.frameRate);
		for (var k = 1; k <= c.numLayers; k++) {
			try {
			var L = c.layer(k);
			// Detect by what the layer holds: matchName and instanceof proved unreliable here.
			var has = function (m) { try { return L.property(m) !== null; } catch (x) { return false; } };
			var type = has("ADBE Text Properties") ? "text" : has("ADBE Root Vectors Group") ? "shape" : has("ADBE Camera Options Group") ? "camera"
				: has("ADBE Light Options Group") ? "light" : (L.adjustmentLayer ? "adjustment solid" : (L.source instanceof CompItem ? "precomp" : "solid"));
			var flags = []; if (L.threeDLayer) flags.push("3D"); if (!L.enabled) flags.push("hidden"); if (L.shy) flags.push("shy"); if (L.parent) flags.push("parent=" + L.parent.name);
			if (L.blendingMode !== BlendingMode.NORMAL) flags.push("mode=" + String(L.blendingMode).replace("BlendingMode.", ""));
			if (L.source && L.source.width) flags.push("size=" + L.source.width + "x" + L.source.height);
			out.push("L|" + c.name + "|" + k + "|" + L.name + "|" + type + "|" + flags.join(" "));
			var tg = L.property("ADBE Transform Group");
			var tr = ["ADBE Position", "ADBE Scale", "ADBE Rotate Z", "ADBE Rotate X", "ADBE Rotate Y", "ADBE Opacity"];
			for (var t = 0; t < tr.length; t++) { var tp = tg.property(tr[t]); if (tp) out.push("P|" + c.name + "|" + k + "|Transform|" + tp.name + "|" + tr[t] + "|" + prop(tp)); }
			if (L instanceof TextLayer) out.push("P|" + c.name + "|" + k + "|Text|Source Text|ADBE Text Document|" + val(L.property("Source Text").value));
			if (L instanceof ShapeLayer) walk(L.property("ADBE Root Vectors Group"), "Contents", c, k);
			var fx = L.property("ADBE Effect Parade"); // cameras and lights have none
			if (fx) for (var e = 1; e <= fx.numProperties; e++) { var ef = fx.property(e); out.push("E|" + c.name + "|" + k + "|" + ef.name + "|" + ef.matchName); walk(ef, "fx:" + ef.name, c, k); }
			var masks = L.property("ADBE Mask Parade"); if (masks && masks.numProperties) out.push("P|" + c.name + "|" + k + "|Masks|count||" + masks.numProperties);
			} catch (err) { out.push("X|" + c.name + "|" + k + "|" + err.toString() + " line " + err.line); }
		}
	}
	// One text layer per 400 lines keeps each text document small.
	var log = app.project.items.addComp("LOG", 100, 100, 1, 1, 30);
	for (var s = 0; s < out.length; s += 400) log.layers.addText("LOGSTART\n" + out.slice(s, s + 400).join("\n") + "\nLOGEND");
	app.project.save(new File(dir + "/dump.aepx"));
	app.project.close(CloseOptions.DO_NOT_SAVE_CHANGES);
	app.endSuppressDialogs(false);
})();
