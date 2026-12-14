// Generated: Liquid Group test matrix. Saves several projects into LG_TEST_DIR; each queues its own TIFFs.
(function () {
	if ($.getenv("LG_TEST_INSTANCE") !== "1") return;
	var dir = $.getenv("LG_TEST_DIR"); app.beginSuppressDialogs(); app.project.close(CloseOptions.DO_NOT_SAVE_CHANGES);
	var T = "(function (compId, layerId, match, shapeId, mergeId, lettersId, slot2Id) {\n\tfunction pid(id) { var s = \"000\" + id; return match + \"-\" + s.substr(s.length - 4); }\n\tvar comp = null, L = null, src = null;\n\tfor (var i = 1; i <= app.project.numItems; i++) if (app.project.item(i).id === compId) { comp = app.project.item(i); break; }\n\tif (!(comp instanceof CompItem)) return \"no comp\";\n\tfor (var j = 1; j <= comp.numLayers; j++) if (comp.layer(j).id === layerId) { L = comp.layer(j); break; }\n\tif (!L) return \"no layer\";\n\tvar fxs = L.property(\"ADBE Effect Parade\");\n\tfor (var k = fxs.numProperties; k >= 1; k--) if (fxs.property(k).matchName === match) { src = fxs.property(k); break; }\n\tif (!src) return \"no effect\";\n\t// Values, keyframes and expressions, property by property; the Glass Studio control holds no value of its own.\n\tfunction copyProp(p, q) {\n\t\tif (p.propertyValueType === PropertyValueType.NO_VALUE || p.propertyValueType === PropertyValueType.CUSTOM_VALUE) return;\n\t\ttry {\n\t\t\tif (p.numKeys > 0) { for (var m = 1; m <= p.numKeys; m++) q.setValueAtTime(p.keyTime(m), p.keyValue(m)); }\n\t\t\telse q.setValue(p.value);\n\t\t\tif (p.expressionEnabled) q.expression = p.expression;\n\t\t} catch (e) {}\n\t}\n\tfunction copy(a, b) {\n\t\tfor (var n = 1; n <= a.numProperties; n++) {\n\t\t\tvar p = a.property(n), q = b.property(n);\n\t\t\tif (q) { if (p.propertyType === PropertyType.PROPERTY) copyProp(p, q); else copy(p, q); }\n\t\t}\n\t}\n\tapp.beginUndoGroup(\"Liquid Glass\");\n\t// A Liquid Glass group already in this comp with a free slot takes the layer: one glass, one liquid body that merges.\n\tfor (var gi = 1; gi <= comp.numLayers; gi++) {\n\t\tvar G = comp.layer(gi);\n\t\tif (G === L || !G.adjustmentLayer) continue;\n\t\tvar gfx = G.property(\"ADBE Effect Parade\"), fxG = null;\n\t\tfor (var e = 1; e <= gfx.numProperties; e++) if (gfx.property(e).matchName === match) { fxG = gfx.property(e); break; }\n\t\tif (!fxG) continue;\n\t\tvar ids = [shapeId, slot2Id, slot2Id + 1, slot2Id + 2, slot2Id + 3, slot2Id + 4, slot2Id + 5, slot2Id + 6];\n\t\tfor (var si = 0; si < ids.length; si++) {\n\t\t\tvar slot = fxG.property(pid(ids[si]));\n\t\t\tif (!slot || slot.value) continue;\n\t\t\tif (G.index > L.index) G.moveBefore(L); // the glass sits above every layer it shapes\n\t\t\tslot.setValue(L.index);\n\t\t\tvar lo = L.property(\"ADBE Transform Group\").property(\"ADBE Opacity\");\n\t\t\tif (lo.expressionEnabled) lo.expression = \"\";\n\t\t\twhile (lo.numKeys > 0) lo.removeKey(1);\n\t\t\tlo.setValue(0);\n\t\t\tsrc.remove();\n\t\t\tfor (var u = 1; u <= comp.numLayers; u++) comp.layer(u).selected = false;\n\t\t\tG.selected = true;\n\t\t\tapp.endUndoGroup();\n\t\t\treturn \"ok\";\n\t\t}\n\t}\n\tvar A = comp.layers.addSolid([1, 1, 1], \"Liquid Glass\", comp.width, comp.height, comp.pixelAspect, comp.duration);\n\tA.adjustmentLayer = true; // before the effect goes on, so the effect doesn't treat this layer as art to convert\n\tA.moveBefore(L);\n\tA.inPoint = L.inPoint; A.outPoint = L.outPoint;\n\tA.label = L.label;\n\tvar dst = A.property(\"ADBE Effect Parade\").addProperty(match);\n\tcopy(src, dst);\n\tdst.property(pid(shapeId)).setValue(L.index);\n\tif (L instanceof TextLayer && !dst.property(pid(lettersId)).value) dst.property(pid(mergeId)).setValue(0); // letters stay apart, as before\n\t// The glass fades with the art: its opacity animation moves to the glass, and the art itself goes fully transparent.\n\tvar o = L.property(\"ADBE Transform Group\").property(\"ADBE Opacity\"), oa = A.property(\"ADBE Transform Group\").property(\"ADBE Opacity\");\n\tcopyProp(o, oa);\n\tif (o.expressionEnabled) o.expression = \"\";\n\twhile (o.numKeys > 0) o.removeKey(1);\n\to.setValue(0);\n\tsrc.remove();\n\tfor (var s = 1; s <= comp.numLayers; s++) comp.layer(s).selected = false;\n\tA.selected = true;\n\tapp.endUndoGroup();\n\treturn \"ok\";\n})(%d, %d, \"%s\", %d, %d, %d, %d)", log = "", W = 1280, H = 720;
	function convert(c, l) { var vals = [c.id, l.id, "CGSudo Liquid Glass", 9, 31, 81, 105], i = 0;
		return eval(T.replace(/%[ds]/g, function () { return String(vals[i++]); })); }
	function backdrop(c) { var bg = c.layers.addSolid([0.2, 0.3, 0.8], "bg", W, H, 1, c.duration);
		var r = bg.property("ADBE Effect Parade").addProperty("ADBE Ramp"); r.property("ADBE Ramp-0002").setValue([1, 0.4, 0.2]); r.property("ADBE Ramp-0004").setValue([0.1, 0.3, 0.9]);
		c.layers.addSolid([1, 1, 1], "grid", W, H, 1, c.duration).property("ADBE Effect Parade").addProperty("ADBE Grid"); }
	function circle(c, name, d, a, b) { var s = c.layers.addShape(); s.name = name; var v = s.property("ADBE Root Vectors Group").addProperty("ADBE Vector Group").property("ADBE Vectors Group");
		v.addProperty("ADBE Vector Shape - Ellipse").property("Size").setValue([d, d]); v.addProperty("ADBE Vector Graphic - Fill").property("Color").setValue([1, 0, 0]);
		var p = s.property("Position"); p.setValueAtTime(0, a); p.setValueAtTime(1, [640, 360]); p.setValueAtTime(2, b); return s; }
	function drop(c, l) { l.property("ADBE Effect Parade").addProperty("CGSudo Liquid Glass"); return convert(c, l); }
	function groups(c) { var n = 0; for (var k = 1; k <= c.numLayers; k++) if (c.layer(k).name === "Liquid Glass") n++; return n; }
	function look(c) { for (var k = 1; k <= c.numLayers; k++) if (c.layer(k).name === "Liquid Glass") { var fx = c.layer(k).property("ADBE Effect Parade").property(1);
		var set = { "Merge": 80, "Edge width": 26, "Frost": 6, "Liquid": 1, "Edge glare": 0.9, "Fresnel": 0.4, "Sharp rim": 0.8, "Emboss": 0 }; for (var key in set) fx.property(key).setValue(set[key]); } }
	function queue(c, name, half) { var rq = app.project.renderQueue.items.add(c); if (half) rq.setSettings({ "Resolution": [2, 2] });
		rq.outputModule(1).applyTemplate("TIFF Sequence with Alpha"); rq.outputModule(1).file = new File(dir + "/" + name + "_[#####].tif"); }
	function clearQueue() { var q = app.project.renderQueue; for (var i = q.numItems; i >= 1; i--) q.item(i).remove(); }
	function save(name) { app.project.save(new File(dir + "/" + name + ".aepx")); }
	try {
		// 1. three circles + a text layer in one group, Liquid on
		var c = app.project.items.addComp("matrix", W, H, 1, 2, 30); backdrop(c);
		var cs = [circle(c, "big", 220, [250, 360], [330, 420]), circle(c, "small", 120, [1030, 380], [900, 260]), circle(c, "mid", 160, [660, 90], [700, 600])];
		var t = c.layers.addText("JOIN"); var d = t.property("Source Text").value; d.fontSize = 160; d.fillColor = [1, 0, 0]; d.applyFill = true; d.justification = ParagraphJustification.CENTER_JUSTIFY;
		try { d.font = "Arial-BoldMT"; } catch (e) {} t.property("Source Text").setValue(d); t.property("Position").setValue([640, 640]);
		var all = cs.concat([t]); for (var i = 0; i < all.length; i++) log += all[i].name + ":" + drop(c, all[i]) + " ";
		log += "| groups=" + groups(c) + " layers=" + c.numLayers + " ";
		look(c);
		clearQueue(); queue(c, "m8"); save("m8");
		app.project.bitsPerChannel = 16; clearQueue(); queue(c, "m16"); save("m16");
		app.project.bitsPerChannel = 32; clearQueue(); queue(c, "m32"); save("m32");
		app.project.bitsPerChannel = 8; clearQueue(); queue(c, "mhalf", true); save("mhalf");
		// 2. a member deleted afterwards: the slot is left empty, the rest still render
		c.layer("mid").remove(); clearQueue(); queue(c, "mdel"); save("mdel");
		log += "after delete layers=" + c.numLayers + " ";
		// 3. nine drops: the ninth starts a second group
		var c2 = app.project.items.addComp("nine", W, H, 1, 1 / 30, 30); backdrop(c2);
		for (var k = 0; k < 9; k++) { var s = circle(c2, "dot " + (k + 1), 90, [120 + k * 130, 360], [120 + k * 130, 360]); log += drop(c2, s) === "ok" ? "" : "drop" + k + "fail "; }
		log += "| nine groups=" + groups(c2) + " ";
		look(c2); clearQueue(); queue(c2, "nine"); save("nine");
	} catch (e) { log += "ERROR line " + e.line + ": " + e.toString(); }
	app.project.items.addComp("LOG", 100, 100, 1, 1, 30).layers.addText("LOGSTART " + log + " LOGEND");
	save("log"); app.project.close(CloseOptions.DO_NOT_SAVE_CHANGES); app.endSuppressDialogs(false);
})();