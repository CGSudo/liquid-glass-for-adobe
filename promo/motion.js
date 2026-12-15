const launch = document.querySelector('#launch');
const shots = [...launch.querySelectorAll('.shot')];
const clamp = x => Math.max(0, Math.min(1, x));
const mix = (a, b, p) => a + (b - a) * p;
const smooth = x => { const p = clamp(x); return p * p * (3 - 2 * p); };
const spring = x => {
  if (x >= 1) return 1;
  const p = clamp(x);
  return 1 - Math.exp(-7 * p) * Math.cos(10 * p);
};
function pose(node, opacity, x = 0, y = 0, scale = 1) {
  if (!node) return;
  node.style.opacity = clamp(opacity);
  node.style.transform = `translate(${x}px,${y}px) scale(${scale})`;
}
function entry(node, t, delay = 0, distance = 45) {
  const p = (t - delay) / .8;
  pose(node, p * 3, 0, distance * (1 - spring(p)));
}
const score = {
  reveal(shot, t, q) {
    const travel = spring((t - .56) / 1.25);
    const fuse = smooth((t - 1.12) / .57);
    pose(q('.drop-a'), smooth(t / .48) * (1 - fuse), mix(-128, 38, travel), mix(131, 76, travel));
    pose(q('.drop-b'), smooth(t / .56) * (1 - fuse), mix(329, 165, travel), mix(-21, 44, travel));
    pose(q('.fused'), fuse, 0, 0, .82 + .18 * spring((t - 1.13) / .86));
    pose(q('.reveal-orbit'), .58 * smooth(t / 1.5), 0, 0, .85 + .15 * smooth(t / 3));
    entry(q('h1'), t, 1.4, 62);
  },
  pain(shot, t) {
    [...shot.querySelectorAll('.pain-row')].forEach((line, i) => {
      const p = (t - [.03, .78, 1.56][i]) / .64;
      pose(line, p * 3.5, 70 * (1 - spring(p)));
    });
  },
  apply(shot, t, q) {
    entry(q('.apply-copy h2'), t, .14);
    entry(q('.apply-copy p'), t, 2.27, 24);
    entry(q('.window'), t, .03, 26);
    const pick = smooth((t - .99) / .13) * (1 - smooth((t - 2.30) / .21));
    pose(q('.silhouette'), .95 * (1 - smooth((t - 2.28) / .48)));
    pose(q('.selection'), pick);
    const win = q('.window');
    const across = smooth((t - 1.2) / .94);
    const press = Math.max(0, 1 - Math.abs(t - 2.22) / .10);
    pose(q('.glass-button'), 1, 0, 0, 1 - .08 * press);
    pose(q('.pointer'), smooth((t - .43) / .22) * (1 - smooth((t - 2.58) / .26)),
      win.clientWidth * mix(.50 + .28 * (1 - smooth((t - .48) / .54)), .88, across),
      win.clientHeight * mix(.49 + .14 * (1 - smooth((t - .48) / .54)), .07, across),
      1 - .12 * press);
  },
  merge(shot, t, q) {
    entry(q('h2'), t, .12);
    entry(q('p'), t, 2.42, 28);
    entry(q('.plate'), t, .02, 30);
  },
  hosts(shot, t, q) {
    entry(q('h2'), t, .05);
    [...shot.querySelectorAll('.host-list span')].forEach((label, i) => entry(label, t, .40 + i * .19, 36));
    entry(q('.availability'), t, 1.15, 23);
  },
  end(shot, t, q) {
    entry(q('img'), t, .06, 33);
    entry(q('h2'), t, .14, 53);
    entry(q('.license'), t, .44, 27);
    entry(q('.repo'), t, .61, 22);
    entry(q('.credit'), t, .86, 22);
    pose(q('.end-light'), .83 + .17 * smooth(t / 4), 0, 0, 1 + .06 * smooth(t / 6.5));
  },
};
const square = new URLSearchParams(location.search).has('square');
if (square) {
  launch.classList.add('square');
  launch.dataset.width = 1080;
}
window.promoReady = (async () => {
  for (const shot of shots) {
    if (!shot.querySelector('.scene')) {
      const response = await fetch(shot.dataset.compositionSrc);
      if (!response.ok) throw Error(`Composition unavailable: ${shot.dataset.compositionSrc}`);
      const doc = new DOMParser().parseFromString(await response.text(), 'text/html');
      shot.append(doc.querySelector('template').content.cloneNode(true));
    }
  }
  await document.fonts.ready;
})();
function draw(time) {
  const frame = Math.min(33.999999, Math.max(0, time));
  let current;
  for (const shot of shots) {
    const local = frame - Number(shot.dataset.start);
    const active = local >= 0 && local < Number(shot.dataset.duration);
    shot.hidden = !active;
    if (active) {
      score[shot.id](shot, local, selector => shot.querySelector(selector));
      current = {shot, local};
    }
  }
  return current;
}
window.promoSeek = async (time, localCapture = false) => {
  await window.promoReady;
  const {shot, local} = draw(time);
  if (!localCapture) return;
  const video = shot.querySelector('video');
  if (!video) return;
  if (video.readyState < 2) {
    await new Promise((ok, fail) => {
      video.addEventListener('loadeddata', ok, {once:true});
      video.addEventListener('error', () => fail(video.error), {once:true});
    });
  }
  if (Math.abs(video.currentTime - local) < .001) return;
  await new Promise(ok => {
    video.addEventListener('seeked', ok, {once:true});
    video.currentTime = local;
  });
};
window.addEventListener('hf-seek', event => {
  const ready = window.promoSeek(event.detail.time);
  event.detail.waitUntil?.(ready);
});
window.promoSeek(0);
