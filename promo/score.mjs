import { writeFileSync } from 'node:fs';

const rate = 44100, seconds = 34, samples = rate * seconds;
const wav = Buffer.alloc(44 + samples * 4);
wav.write('RIFF', 0); wav.writeUInt32LE(wav.length - 8, 4);
wav.write('WAVEfmt ', 8); wav.writeUInt32LE(16, 16);
wav.writeUInt16LE(1, 20); wav.writeUInt16LE(2, 22);
wav.writeUInt32LE(rate, 24); wav.writeUInt32LE(rate * 4, 28);
wav.writeUInt16LE(4, 32); wav.writeUInt16LE(16, 34);
wav.write('data', 36); wav.writeUInt32LE(samples * 4, 40);

const tau = 2 * Math.PI;
const chords = [[45,52,56,59],[42,49,52,56],[38,45,49,54],[40,47,51,56]];
const cues = [[1.48,81,.12],[4.52,55,.12],[5.26,57,.10],[6.05,60,.12],
  [9.12,48,.12],[10.02,81,.08],[11.22,88,.14],[11.40,93,.065],
  [16.06,50,.13],[19.78,76,.12],[20.02,81,.09],[22.06,55,.14],
  [22.44,71,.09],[22.64,76,.09],[22.83,81,.09],[27.6,57,.17],[27.83,69,.14],[28.02,76,.12]];
const hz = midi => 440 * 2 ** ((midi - 69) / 12);
const tone = (f, t) => Math.sin(tau * f * t);
const note = (midi, t) => tone(hz(midi), t) + .18 * tone(2 * hz(midi) + .18, t);
const step = .5;
for (let i = 0; i < samples; i++) {
  const t = i / rate, bar = Math.floor(t / 4);
  const chord = chords[bar % 4], last = chords[(bar + 3) % 4];
  const cross = Math.min(1, (t % 4) / .85);
  let pad = 0;
  for (let n = 0; n < 4; n++) {
    pad += .022 * ((1 - cross) * note(last[n], t) + cross * note(chord[n], t)) *
      (.75 + .25 * tone(.21 + n * .06, t));
  }
  const key = Math.floor(t / step), local = t % step;
  const pluck = .059 * Math.min(1, local * 95) * Math.exp(-local * 9) *
    note(chord[[0, 2, 1, 3][key % 4]] + 12, local);
  const tick = .062 * Math.exp(-(t % step) * 18) * Math.min(1, local * 210) *
    Math.sin(tau * (51 * local + 4.1 * (1 - Math.exp(-local * 27))));
  let hits = 0;
  for (const [start, midi, gain] of cues) {
    const d = t - start;
    if (d >= 0 && d < 1.1) hits += gain * Math.min(1, d * 165) * Math.exp(-d * 7) * note(midi, d);
  }
  const envelope = Math.min(1, t * 2.6, (seconds - t) / 1.65);
  const stereo = .27 * tone(.29, t) * pluck;
  wav.writeInt16LE(Math.round(32767 * envelope * (pad + pluck + tick + hits + stereo)), 44 + i * 4);
  wav.writeInt16LE(Math.round(32767 * envelope * (.97 * pad + pluck + tick + .93 * hits - stereo)), 46 + i * 4);
}
writeFileSync(new URL('assets/score.wav', import.meta.url), wav);
