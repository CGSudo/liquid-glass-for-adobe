// Generates composition/ (1920x1080) and composition-square/ (1080x1080) from one template.
import { execFileSync } from "node:child_process";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
const here = path.dirname(fileURLToPath(import.meta.url));
const T = 39; // total seconds

// music energy per 0.1s (audio-reactive glow), normalised 0..1
const pcm = execFileSync("ffmpeg", ["-v", "error", "-t", String(T), "-i", path.join(here, "composition/assets/music/bed.mp3"), "-ac", "1", "-ar", "8000", "-f", "s16le", "-"], { maxBuffer: 1 << 26 });
const rms = [];
for (let i = 0; i < T * 10; i++) {
  let s = 0, n = 0;
  for (let j = i * 800; j < (i + 1) * 800 && j * 2 + 1 < pcm.length; j++) { const v = pcm.readInt16LE(j * 2) / 32768; s += v * v; n++; }
  rms.push(Math.sqrt(s / Math.max(n, 1)));
}
const mx = Math.max(...rms);
const env = rms.map((v) => +(v / mx).toFixed(2));

const logo = `<svg class="logo" viewBox="0 0 256 256"><defs><linearGradient id="g" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#fff" stop-opacity=".92"/><stop offset=".55" stop-color="#cfe0ff" stop-opacity=".55"/><stop offset="1" stop-color="#8b7bff" stop-opacity=".45"/></linearGradient><linearGradient id="e" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#fff"/><stop offset=".5" stop-color="#fff" stop-opacity=".1"/><stop offset="1" stop-color="#6ca8ff" stop-opacity=".8"/></linearGradient></defs><path fill="url(#g)" d="M185.9 144.1C183.9 103.9 193.6 98 209.4 91.9A32 32 0 1 0 168.4 49.9C162 65.6 155.8 75.2 115.6 72.2A76 76 0 1 0 185.9 144.1Z"/><path fill="none" stroke="url(#e)" stroke-width="3" d="M185.9 144.1C183.9 103.9 193.6 98 209.4 91.9A32 32 0 1 0 168.4 49.9C162 65.6 155.8 75.2 115.6 72.2A76 76 0 1 0 185.9 144.1Z"/></svg>`;

function build(dir, W, H, u, vw) {
  const px = (n) => `calc(${n} * var(--u))`;
  const quote = [["I want you to focus on"], ["creating your designs,", "hl"], ["not on figuring out", ""], ["how to build an effect."]]
    .map(([t, c], li) => `<div class="ql">${t.split(" ").map((w) => `<span class="w ${c === "hl" ? "hl" : ""}" data-l="${li}">${w}</span>`).join(" ")}</div>`).join("");
  const rows = [["Liquid merge", "Photoshop + Illustrator"], ["Per-layer overrides", ""], ["Layer picker", "After Effects"], ["~10x faster rendering", ""]]
    .map(([a, b], i) => `<div class="row" id="r${i}"><span>${a}</span><em>${b}</em></div>`).join("");
  const html = `<!doctype html>
<html lang="en"><head><meta charset="UTF-8"/><meta name="viewport" content="width=${W}, height=${H}"/>
<script src="https://cdn.jsdelivr.net/npm/gsap@3.15.0/dist/gsap.min.js"></script>
<style>
@font-face{font-family:Geist;src:url(assets/fonts/Geist-Variable.woff2) format("woff2");font-weight:100 900}
@font-face{font-family:GeistMono;src:url(assets/fonts/GeistMono-Variable.woff2) format("woff2");font-weight:100 900}
:root{--u:${u}px;--ink:#101216;--blue:#0057ff;--sky:#6ca8ff;--fg:#fff}
*{margin:0;padding:0;box-sizing:border-box}
html,body{width:${W}px;height:${H}px;overflow:hidden;background:var(--ink)}
#root{position:relative;width:${W}px;height:${H}px;font-family:Geist,sans-serif;color:var(--fg);overflow:hidden}
.scene{position:absolute;inset:0;display:flex;flex-direction:column;align-items:center;justify-content:center;text-align:center;padding:0 ${px(110)};background:var(--ink);overflow:hidden}
.glow{position:absolute;width:${px(1500)};height:${px(1500)};left:50%;top:50%;margin:${px(-750)} 0 0 ${px(-750)};border-radius:50%;background:radial-gradient(circle,rgba(0,87,255,.55),rgba(0,87,255,0) 62%);opacity:.4}
.c{position:relative;z-index:2;display:flex;flex-direction:column;align-items:center;max-width:100%}
.big{font-weight:800;letter-spacing:-.04em;line-height:1.02;font-size:${px(128)}}
.mono{font-family:GeistMono,monospace;letter-spacing:.02em}
.lab{font-family:GeistMono,monospace;font-size:max(28px,${px(30)});letter-spacing:.14em;text-transform:uppercase;color:var(--sky)}
#s1{background:linear-gradient(160deg,#fbfdff,#dfe9fb);color:var(--ink)}
#s1 .lab{color:var(--blue);margin-bottom:${px(36)}}
#s1 .big{font-size:${px(116)}}
#s4,#s5{opacity:0}
#again{position:absolute;z-index:3;left:0;right:0;top:50%;transform:translateY(-50%);font-size:${px(132)};font-weight:800;letter-spacing:-.04em;line-height:1.05;padding:0 ${px(110)};text-align:center;opacity:0}
#again b{color:var(--blue)}
.q{font-weight:700;letter-spacing:-.03em;line-height:1.12;font-size:${px(84)}}
.ql{display:block}.w{display:inline-block;opacity:0}.hl{color:var(--sky)}
.qm{font-size:${px(260)};line-height:.6;color:#3d86ff;font-weight:800;height:${px(110)};margin-bottom:${px(10)}}
.cite{margin-top:${px(44)};font-size:max(28px,${px(34)});color:rgba(255,255,255,.62)}
.logo{width:${px(230)};height:${px(230)};filter:drop-shadow(0 0 ${px(40)} rgba(108,168,255,.55))}
.glass{background:linear-gradient(180deg,#fff,#6ca8ff 80%);-webkit-background-clip:text;background-clip:text;color:transparent;font-size:${px(210)};padding:0 .06em}
.ln{opacity:0}
.frame{position:relative;width:${vw}px;border-radius:${px(34)};overflow:hidden;box-shadow:0 ${px(40)} ${px(120)} rgba(0,87,255,.45),0 0 0 ${px(2)} rgba(255,255,255,.28)}
.frame video{display:block;width:100%;height:auto}
.cap{margin-top:${px(34)};font-size:${px(52)};font-weight:700;letter-spacing:-.02em}
.cap em{font-style:normal;color:var(--sky)}
.fine{margin-top:${px(12)};font-size:max(28px,${px(26)});color:rgba(255,255,255,.55)}
.row{display:flex;flex-direction:column;align-items:center;margin:${px(14)} 0;opacity:0}
.row span{font-size:${px(78)};font-weight:760;letter-spacing:-.035em;line-height:1.05}
.row em{font-style:normal;font-family:GeistMono,monospace;font-size:max(28px,${px(28)});color:var(--sky);margin-top:${px(6)}}
.chips{display:flex;gap:${px(18)};flex-wrap:wrap;justify-content:center;margin-top:${px(44)}}
.chip{font-size:max(30px,${px(44)});font-weight:650;padding:${px(14)} ${px(30)};border-radius:999px;background:rgba(255,255,255,.1);box-shadow:inset 0 0 0 ${px(2)} rgba(255,255,255,.3);opacity:0}
.sub{font-size:max(28px,${px(36)});color:rgba(255,255,255,.7);margin-top:${px(24)}}
#s8 .logo{width:${px(180)};height:${px(180)}}
.title{font-size:${px(112)};font-weight:800;letter-spacing:-.04em;line-height:1.05;margin-top:${px(20)}}
.url{font-size:max(28px,${px(40)});color:var(--sky);margin-top:${px(34)}}
.by{font-size:max(28px,${px(36)});color:rgba(255,255,255,.75);margin-top:${px(40)}}
.by b{color:#fff;font-weight:700}
</style></head><body>
<div id="root" data-composition-id="main" data-start="0" data-duration="${T}" data-width="${W}" data-height="${H}">

<section id="s1" class="scene clip" data-start="0" data-duration="5.5" data-track-index="1" style="z-index:1">
  <div class="c"><p class="lab" id="l1">Glassy looks, in Photoshop</p>
    <h1 class="big" id="a1">Layer tricks.</h1><h1 class="big ln" id="a2">Masks.</h1><h1 class="big ln" id="a3">Hand-painted highlights.</h1></div>
  <h1 id="again">Then <b>all of it again.</b></h1>
</section>

<section id="s2" class="scene clip" data-start="5.5" data-duration="6" data-track-index="1" style="z-index:2">
  <div class="glow" data-layout-allow-overflow></div>
  <div class="c"><div class="qm" id="qm">&ldquo;</div><div class="q">${quote}</div><p class="cite ln mono" id="cite">My creative director</p></div>
</section>

<section id="s3" class="scene clip" data-start="11.5" data-duration="3.5" data-track-index="1" style="z-index:3">
  <div class="glow" data-layout-allow-overflow></div>
  <div class="c">${logo}<h2 class="big ln" id="t1" style="font-size:${px(104)};margin-top:${px(20)}">Select a shape.</h2><h2 class="big ln" id="t2" style="font-size:${px(104)}">One click.</h2><h2 class="big glass ln" id="t3">Glass.</h2></div>
</section>

<section id="s4" class="scene" style="z-index:4">
  <div class="glow" data-layout-allow-overflow></div>
  <div class="c"><div class="frame" id="f4"><video id="v4" muted playsinline src="assets/video/apply.mp4" data-start="15" data-duration="6.3" data-media-start="0"></video></div>
  <p class="cap ln" id="c4">Select a shape &rarr; <em>Make Glass</em></p><p class="fine ln mono" id="n4">Engine test render, not a Photoshop screenshot</p></div>
</section>

<section id="s5" class="scene" style="z-index:5">
  <div class="glow" data-layout-allow-overflow></div>
  <div class="c"><div class="frame" id="f5"><video id="v5" muted playsinline src="assets/video/merge.mp4" data-start="21" data-duration="5.3" data-media-start="0"></video></div>
  <p class="cap ln" id="c5"><em>Liquid merge.</em> New in 0.9.0</p><p class="fine ln mono" id="n5">Photoshop + Illustrator &middot; engine test render</p></div>
</section>

<section id="s6" class="scene clip" data-start="26" data-duration="4.5" data-track-index="1" style="z-index:6">
  <div class="glow" data-layout-allow-overflow></div>
  <div class="c"><p class="lab ln" id="l6" style="margin-bottom:${px(30)}">New in 0.9.0</p>${rows}</div>
</section>

<section id="s7" class="scene clip" data-start="30.5" data-duration="4.5" data-track-index="1" style="z-index:7">
  <div class="glow" data-layout-allow-overflow></div>
  <div class="c"><h2 class="big ln" id="p1">Free.</h2><h2 class="big ln" id="p2" style="color:var(--sky)">Open source.</h2>
  <div class="chips"><span class="chip" id="h1">Photoshop</span><span class="chip" id="h2">Illustrator</span><span class="chip" id="h3">After Effects</span></div>
  <p class="sub ln" id="p3">Windows, tested &middot; macOS in progress &middot; Premiere Pro planned</p></div>
</section>

<section id="s8" class="scene clip" data-start="35" data-duration="4" data-track-index="1" style="z-index:8">
  <div class="glow" data-layout-allow-overflow></div>
  <div class="c">${logo}<h1 class="title ln" id="e1">Liquid Glass for Adobe</h1><p class="url mono ln" id="e2">github.com/CGSudo/liquid-glass-for-adobe</p><p class="by ln" id="e3">by <b>CG Sudo</b> &middot; <span class="mono">linkedin.com/in/cgsudo</span></p></div>
</section>

<audio id="mus" src="assets/music/bed.mp3" data-start="0" data-duration="${T}" data-track-index="2" data-volume="0.55" data-fade-in="0.6" data-fade-out="2.2"></audio>
<audio id="x1" src="assets/sfx/impactSoft_medium_001.wav" data-start="11.5" data-duration="0.18" data-track-index="3" data-volume="0.5"></audio>
<audio id="x2" src="assets/sfx/click3.wav" data-start="12.5" data-duration="0.08" data-track-index="4" data-volume="0.8"></audio>
<audio id="x3" src="assets/sfx/impactGlass_medium_000.wav" data-start="13" data-duration="0.54" data-track-index="5" data-volume="0.7"></audio>
<audio id="x4" src="assets/sfx/impactSoft_medium_001.wav" data-start="15" data-duration="0.18" data-track-index="6" data-volume="0.45"></audio>
<audio id="x5" src="assets/sfx/impactGlass_medium_000.wav" data-start="35.5" data-duration="0.54" data-track-index="7" data-volume="0.6"></audio>
</div>
<script>
const env=${JSON.stringify(env)};
const tl=gsap.timeline({paused:true});
const IN=(sel,t,o={})=>tl.fromTo(sel,{opacity:0,y:o.y??${Math.round(40 * u)},filter:"blur(12px)"},{opacity:1,y:0,filter:"blur(0px)",duration:o.d??0.4,ease:"power4.out"},t);
// scene cross-fades (next scene fades in over the previous one)
["#s2","#s3","#s4","#s5","#s6","#s7"].forEach((s,i)=>tl.fromTo(s,{opacity:0},{opacity:1,duration:0.3,ease:"power2.out"},[5.5,11.5,15,21,26,30.5][i]));
tl.fromTo("#s8",{opacity:0},{opacity:1,duration:0.3},35);
// S1 hook (beat grid: 0.5s)
IN("#a2",0.5);IN("#a3",1.0);
tl.to(["#l1","#a1","#a2","#a3"],{opacity:0,y:-${Math.round(40 * u)},filter:"blur(10px)",duration:0.3,ease:"power2.in"},2.5);
tl.fromTo("#again",{opacity:0,scale:0.9,filter:"blur(14px)"},{opacity:1,scale:1,filter:"blur(0px)",duration:0.5,ease:"back.out(1.6)"},3.0);
// S2 quote
tl.fromTo("#qm",{opacity:0,scale:.6},{opacity:1,scale:1,duration:.5,ease:"back.out(2)"},5.8);
document.querySelectorAll("#s2 .w").forEach((w,i)=>tl.fromTo(w,{opacity:0,y:${Math.round(34 * u)}},{opacity:1,y:0,duration:.35,ease:"power3.out"},6.0+i*0.2));
IN("#cite",9.5);
// S3 beat-locked: 12.5 / 13.0 / 13.5
tl.fromTo("#s3 .logo",{opacity:0,scale:.55,rotation:-14},{opacity:1,scale:1,rotation:0,duration:.7,ease:"back.out(1.8)"},11.6);
IN("#t1",12.0);IN("#t2",12.5);
tl.fromTo("#t3",{opacity:0,scale:.7,filter:"blur(20px)"},{opacity:1,scale:1,filter:"blur(0px)",duration:.55,ease:"back.out(1.7)"},13.0); // beat-locked: 13.0s
// S4 apply footage
tl.fromTo("#f4",{opacity:0,scale:.94,y:${Math.round(30 * u)}},{opacity:1,scale:1,y:0,duration:.5,ease:"power3.out"},15.0);
IN("#c4",15.5);IN("#n4",16.0);
tl.set("#s4",{opacity:0},21.0);tl.set("#s5",{opacity:0},26.0);
// S5 merge footage
tl.fromTo("#f5",{opacity:0,scale:.94,y:${Math.round(30 * u)}},{opacity:1,scale:1,y:0,duration:.5,ease:"power3.out"},21.0);
IN("#c5",21.5);IN("#n5",22.0);
// S6 list: rows snap to the beat grid
IN("#l6",26.0);["#r0","#r1","#r2","#r3"].forEach((r,i)=>IN(r,26.5+i*0.5)); // beat-grid
// S7
IN("#p1",30.5);IN("#p2",31.0);["#h1","#h2","#h3"].forEach((c,i)=>IN(c,31.5+i*0.25,{y:${Math.round(20 * u)}}));IN("#p3",32.5);
// S8 end card
tl.fromTo("#s8 .logo",{opacity:0,scale:.6},{opacity:1,scale:1,duration:.6,ease:"back.out(1.8)"},35.3);
IN("#e1",35.5);IN("#e2",36.2);IN("#e3",36.8);
// audio-reactive glow: music energy (per 0.1s) drives the blue halo
document.querySelectorAll(".glow").forEach((g)=>{const s=g.closest(".scene"),t0=parseFloat(s.dataset.start);const d=parseFloat(s.dataset.duration);
  for(let k=0;k<d*10;k++){const e=env[Math.min(env.length-1,Math.round(t0*10)+k)]||0;tl.to(g,{opacity:0.3+0.4*e,duration:0.1,ease:"none"},t0+k*0.1);}});
window.__timelines=window.__timelines||{};window.__timelines["main"]=tl;tl.seek(0);
</script></body></html>`;
  fs.mkdirSync(path.join(here, dir), { recursive: true });
  fs.writeFileSync(path.join(here, dir, "index.html"), html);
}
build("composition", 1920, 1080, 1, 1100);
build("composition-square", 1080, 1080, 0.58, 880);
