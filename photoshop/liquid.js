const OVERRIDE_PARAMS = [47, 2, 5, 9, 10, 11, 12];

// Sum mask coverage in a sliding box. The same kernel area cancels in the ownership ratio.
function boxCoverage(masks, w, h, radius, coverage) {
  const columns = new Float64Array(w);
  const size = w * h;
  function addRow(y, sign) {
    for (let offset = y * w; offset < masks.length; offset += size) {
      for (let x = 0; x < w; x++) columns[x] += sign * masks[offset + x];
    }
  }
  for (let y = 0; y < Math.min(h, radius + 1); y++) addRow(y, 1);
  for (let y = 0; y < h; y++) {
    let sum = 0;
    for (let x = 0; x < Math.min(w, radius + 1); x++) sum += columns[x];
    for (let x = 0; x < w; x++) {
      coverage[y * w + x] = sum;
      if (x + radius + 1 < w) sum += columns[x + radius + 1];
      if (x >= radius) sum -= columns[x - radius];
    }
    if (y + radius + 1 < h) addRow(y + radius + 1, 1);
    if (y >= radius) addRow(y - radius, -1);
  }
}

function renderLiquid(render, p, backdrop, masks, overrides, w, h) {
  const out = render(p, backdrop, masks, w, h);
  if (!overrides.some((values) => values?.[0])) return out;
  const size = w * h;
  const radius = Math.max(4, Math.round(p[20] * 0.5));
  const total = new Float64Array(size), coverage = new Uint32Array(size);
  const delta = new Float32Array(size * 3);
  boxCoverage(masks, w, h, radius, total);
  for (const [plane, values] of overrides.entries()) {
    if (!values?.[0]) continue;
    const local = p.slice();
    OVERRIDE_PARAMS.forEach((param, i) => { local[param] = values[i + 1]; });
    if (OVERRIDE_PARAMS.every((param) => local[param] === p[param])) continue;
    const { glass } = render(local, backdrop, masks, w, h);
    boxCoverage(masks.subarray(plane * size, (plane + 1) * size), w, h, radius, coverage);
    // Keep group alpha and shadow. Blend RGB differences from the same base, then round once.
    for (let i = 0; i < size; i++) {
      if (!coverage[i] || !out.glass[4 * i + 3]) continue;
      const weight = coverage[i] / total[i];
      for (let c = 0; c < 3; c++) delta[3 * i + c] += weight * (glass[4 * i + c] - out.glass[4 * i + c]);
    }
  }
  for (let i = 0; i < size; i++) {
    for (let c = 0; c < 3; c++) {
      const offset = 4 * i + c;
      out.glass[offset] = Math.round(Math.min(255, Math.max(0, out.glass[offset] + delta[3 * i + c])));
    }
  }
  return out;
}

module.exports = { OVERRIDE_PARAMS, renderLiquid };
