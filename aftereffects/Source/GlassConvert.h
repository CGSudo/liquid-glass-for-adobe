// Turns "Liquid Glass applied to a layer" into the light set-up: the glass moves to a full-frame adjustment layer right above
// the art, which After Effects already feeds the composite below, and the art stays in place at 0% opacity as the outline.
// This replaces the hidden backdrop layer, whose extra render of everything below cost ~8x the time in stacked scenes.
// The art keeps its outline at 0% opacity: layer parameters are read without the layer's opacity and effects.
#pragma once
#include <cstdio>
#include <string>

// ExtendScript, run once from the idle hook. %d/%s are filled by ConvertScript. Returns "ok" or why it did nothing.
static const char* kConvertJs = R"JS((function (compId, layerId, match, shapeId, mergeId, lettersId, slot2Id, countId) {
	function pid(id) { var s = "000" + id; return match + "-" + s.substr(s.length - 4); }
	var comp = null, L = null, src = null;
	for (var i = 1; i <= app.project.numItems; i++) if (app.project.item(i).id === compId) { comp = app.project.item(i); break; }
	if (!(comp instanceof CompItem)) return "no comp";
	for (var j = 1; j <= comp.numLayers; j++) if (comp.layer(j).id === layerId) { L = comp.layer(j); break; }
	if (!L) return "no layer";
	var fxs = L.property("ADBE Effect Parade");
	for (var k = fxs.numProperties; k >= 1; k--) if (fxs.property(k).matchName === match) { src = fxs.property(k); break; }
	if (!src) return "no effect";
	// Values, keyframes and expressions, property by property; the Glass Studio control holds no value of its own.
	function copyProp(p, q) {
		if (p.propertyValueType === PropertyValueType.NO_VALUE || p.propertyValueType === PropertyValueType.CUSTOM_VALUE) return;
		try {
			if (p.numKeys > 0) { for (var m = 1; m <= p.numKeys; m++) q.setValueAtTime(p.keyTime(m), p.keyValue(m)); }
			else q.setValue(p.value);
			if (p.expressionEnabled) q.expression = p.expression;
		} catch (e) {}
	}
	function copy(a, b) {
		for (var n = 1; n <= a.numProperties; n++) {
			var p = a.property(n), q = b.property(n);
			if (q) { if (p.propertyType === PropertyType.PROPERTY) copyProp(p, q); else copy(p, q); }
		}
	}
	app.beginUndoGroup("Liquid Glass");
	try {
		// A Liquid Glass group already in this comp with a free slot takes the layer: one glass, one liquid body that merges.
		for (var gi = 1; gi <= comp.numLayers; gi++) {
			var G = comp.layer(gi);
			if (G === L || !G.adjustmentLayer) continue;
			var gfx = G.property("ADBE Effect Parade"), fxG = null;
			for (var e = 1; e <= gfx.numProperties; e++) if (gfx.property(e).matchName === match) { fxG = gfx.property(e); break; }
			if (!fxG) continue;
			var ids = [shapeId, slot2Id, slot2Id + 1, slot2Id + 2, slot2Id + 3, slot2Id + 4, slot2Id + 5, slot2Id + 6];
			var count = fxG.property(pid(countId)), visible = count.value > 1 ? count.value - 1 : ids.length;
			for (var si = 0; si < ids.length && si <= visible; si++) {
				var slot = fxG.property(pid(ids[si]));
				if (!slot || slot.value) continue;
				if (G.index > L.index) G.moveBefore(L); // the glass sits above every layer it shapes
				slot.setValue(L.index);
				if (si === visible) count.setValue(visible + 2);
				G.inPoint = Math.min(G.inPoint, L.inPoint);
				G.outPoint = Math.max(G.outPoint, L.outPoint);
				var lo = L.property("ADBE Transform Group").property("ADBE Opacity");
				if (lo.expressionEnabled) lo.expression = "";
				while (lo.numKeys > 0) lo.removeKey(1);
				lo.setValue(0);
				src.remove();
				for (var u = 1; u <= comp.numLayers; u++) comp.layer(u).selected = false;
				G.selected = true;
				return "ok";
			}
		}
		var A = comp.layers.addSolid([1, 1, 1], "Liquid Glass", comp.width, comp.height, comp.pixelAspect, comp.duration);
		A.adjustmentLayer = true; // before the effect goes on, so the effect doesn't treat this layer as art to convert
		A.moveBefore(L);
		A.inPoint = L.inPoint; A.outPoint = L.outPoint;
		A.label = L.label;
		var dst = A.property("ADBE Effect Parade").addProperty(match);
		copy(src, dst);
		dst.property(pid(shapeId)).setValue(L.index);
		if (L instanceof TextLayer && !dst.property(pid(lettersId)).value) dst.property(pid(mergeId)).setValue(0); // letters stay apart, as before
		// The glass fades with the art: its opacity animation moves to the glass, and the art itself goes fully transparent.
		var o = L.property("ADBE Transform Group").property("ADBE Opacity"), oa = A.property("ADBE Transform Group").property("ADBE Opacity");
		copyProp(o, oa);
		if (o.expressionEnabled) o.expression = "";
		while (o.numKeys > 0) o.removeKey(1);
		o.setValue(0);
		src.remove();
		for (var s = 1; s <= comp.numLayers; s++) comp.layer(s).selected = false;
		A.selected = true;
		return "ok";
	} finally { app.endUndoGroup(); }
})(%d, %d, "%s", %d, %d, %d, %d, %d))JS";

inline std::string ConvertScript(long compId, long layerId, const char* match, int shapeId, int mergeId, int lettersId, int slot2Id, int countId)
{
	std::string s(std::strlen(kConvertJs) + 256, '\0');
	const int n = std::snprintf(&s[0], s.size(), kConvertJs, (int)compId, (int)layerId, match, shapeId, mergeId, lettersId, slot2Id, countId);
	s.resize(n > 0 ? (size_t)n : 0);
	return s;
}
