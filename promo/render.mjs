import { createServer } from 'node:http';
import { readFile } from 'node:fs/promises';
import { resolve, extname, sep } from 'node:path';
import { fileURLToPath } from 'node:url';
import { once } from 'node:events';
import { spawn } from 'node:child_process';
import { createRequire } from 'node:module';

const root = fileURLToPath(new URL('.', import.meta.url));
const require = createRequire(import.meta.url);
const { chromium } = require(process.env.PLAYWRIGHT_MODULE || 'playwright-core');
const ffmpeg = process.env.PROMO_FFMPEG || 'ffmpeg';
const fps = 30;
const mime = { '.html':'text/html', '.css':'text/css', '.js':'text/javascript', '.svg':'image/svg+xml', '.mp4':'video/mp4', '.wav':'audio/wav', '.woff2':'font/woff2', '.wasm':'application/wasm' };
const server = createServer(async (req, res) => {
  try {
    const path = resolve(root, '.' + decodeURIComponent(new URL(req.url, 'http://localhost').pathname));
    if (!path.startsWith(resolve(root) + sep)) throw Error('Invalid path');
    const data = await readFile(path);
    const type = mime[extname(path)] || 'application/octet-stream';
    const match = /^bytes=(\d+)-(\d*)$/.exec(req.headers.range || '');
    if (match) {
      const start = Number(match[1]), end = Math.min(data.length - 1, Number(match[2] || data.length - 1));
      res.writeHead(206, {'Content-Type':type, 'Content-Range':`bytes ${start}-${end}/${data.length}`, 'Content-Length':end - start + 1, 'Accept-Ranges':'bytes'});
      res.end(data.subarray(start, end + 1));
    } else {
      res.writeHead(200, {'Content-Type':type, 'Content-Length':data.length, 'Accept-Ranges':'bytes'});
      res.end(data);
    }
  } catch {
    res.writeHead(404).end();
  }
});
server.listen(0, '127.0.0.1');
await once(server, 'listening');
const url = `http://127.0.0.1:${server.address().port}`;
const browser = await chromium.launch({
  executablePath: process.env.PROMO_CHROME || undefined,
  args: ['--disable-background-networking', '--disable-gpu'],
});
function encoder(path, audio, plate) {
  const child = spawn(ffmpeg, [
    '-hide_banner', '-loglevel', 'error', '-y', '-f', 'image2pipe', '-framerate', `${fps}`,
    '-vcodec', 'mjpeg', '-i', 'pipe:0',
    ...(audio ? ['-i', resolve(root, 'assets/score.wav'), '-c:a', 'aac', '-b:a', '144k', '-shortest'] : []),
    '-c:v', 'libx264', '-threads', '4', '-preset', 'veryfast', '-crf', plate ? '15' : '18',
    '-maxrate', plate ? '5M' : '3M', '-bufsize', plate ? '10M' : '6M',
    '-pix_fmt', 'yuv420p', '-movflags', '+faststart', path,
  ], { stdio: ['pipe', 'inherit', 'inherit'] });
  const result = once(child, 'exit');
  child.stdin.on('error', () => {});
  return {
    async write(bytes) {
      if (!child.stdin.writable) throw Error('FFmpeg stopped');
      if (!child.stdin.write(bytes)) await once(child.stdin, 'drain');
    },
    async finish() {
      child.stdin.end();
      const [code] = await result;
      if (code !== 0) throw Error(`FFmpeg exit ${code}`);
    },
  };
}
async function renderFrames(name, duration, enc, frame) {
  try {
    for (let i = 0; i < duration * fps; i++) {
      await enc.write(await frame(i / fps));
      if (i % 150 === 0) console.log(name, i, '/', duration * fps);
    }
  } finally {
    await enc.finish();
  }
}
try {
  const task = process.argv[2];
  if (task === 'plates') {
    const page = await browser.newPage();
    await page.goto(url + '/plates.html');
    for (const [shot, duration] of [['apply', 7], ['merge', 6]]) {
      const enc = encoder(resolve(root, 'assets', shot + '.mp4'), false, true);
      await renderFrames(shot, duration, enc, async t => Buffer.from(await page.evaluate(([s, t]) => window.capture(s, t), [shot, t]), 'base64'));
    }
  } else {
    const square = task === 'square';
    const frameDir = task === 'review';
    const page = await browser.newPage({ viewport: { width: square ? 1080 : 1920, height:1080 } });
    page.on('pageerror', e => console.error(e));
    await page.goto(url + '/index.html' + (square ? '?square=1' : ''));
    await page.evaluate(() => window.promoReady);
    const seek = t => page.evaluate(t => window.promoSeek(t, true), t + .00001);
    if (frameDir) {
      const beats = [[2.8,'01-reveal'],[7.7,'02-pain'],[14.1,'03-apply'],[20.9,'04-merge'],[25.5,'05-hosts'],[31,'06-end']];
      for (const [t, name] of beats) {
        await seek(t);
        await page.screenshot({path: resolve(root, '.work', name + '.png')});
      }
    } else {
      const enc = encoder(resolve(root, 'out', 'liquid-glass-promo' + (square ? '-square' : '') + '.mp4'), true, false);
      const cdp = await page.context().newCDPSession(page);
      await renderFrames(task, 34, enc, async t => {
        await seek(t);
        const shot = await cdp.send('Page.captureScreenshot', {format:'jpeg', quality:93, optimizeForSpeed:true});
        return Buffer.from(shot.data, 'base64');
      });
    }
  }
} finally {
  await browser.close();
  server.close();
}
