//! Opt-in release benchmark. See docs/research/2026-12-15-render-speed.md.
use super::{render, Params};
use std::cell::Cell;
use std::path::PathBuf;
use std::sync::atomic::{AtomicBool, AtomicU64, Ordering::Relaxed};
use std::time::Instant;

pub const UNION: usize = 0;
pub const DISTANCE: usize = 1;
pub const SURFACE: usize = 2;
pub const BACKDROP: usize = 3;
pub const PREP: usize = 4;
pub const SHADE: usize = 5;
pub const UNDER: usize = 6;
pub const REGION: usize = 7;
pub const HEIGHT_BLUR: usize = 8;
pub const FROST: usize = 9;
pub const SHADOW: usize = 10;
pub const REFRACTION: usize = 11;
pub const GREEN_SAMPLE: usize = 12;
pub const DISPERSION: usize = 13;
pub const GLARE: usize = 14;
pub const COMPOSITE: usize = 15;
const STAGES: [&str; 16] = [
    "union",
    "distance",
    "surface",
    "backdrop unpack",
    "prep",
    "shade",
    "separate under",
    "region",
    "surface blur",
    "frost blur",
    "shadow/halo prep",
    "refraction math",
    "green sample",
    "red/blue samples",
    "glare",
    "composite",
];
const SAMPLE: usize = 32;
static TIMES: [AtomicU64; STAGES.len()] = [const { AtomicU64::new(0) }; STAGES.len()];
static PIXELS: AtomicU64 = AtomicU64::new(0);
static SAMPLE_PIXELS: AtomicBool = AtomicBool::new(false);
thread_local! {
    static PROFILE_FRAME: Cell<bool> = const { Cell::new(false) };
}

pub struct Timer(Option<Instant>);

impl Timer {
    pub fn frame() -> Self {
        Self(PROFILE_FRAME.get().then(Instant::now))
    }

    pub fn pixel(x: usize, y: usize) -> Self {
        let sampled = (x + 13 * y) % SAMPLE == 0 && SAMPLE_PIXELS.load(Relaxed);
        if sampled {
            PIXELS.fetch_add(1, Relaxed);
        }
        Self(sampled.then(Instant::now))
    }

    pub fn reset(&mut self) {
        if self.0.is_some() {
            self.0 = Some(Instant::now());
        }
    }

    pub fn mark(&mut self, stage: usize) {
        if let Some(start) = self.0 {
            let now = Instant::now();
            TIMES[stage].fetch_add((now - start).as_nanos() as u64, Relaxed);
            self.0 = Some(Instant::now());
        }
    }
}

const W: usize = 1920;
const H: usize = 1080;

fn backdrop() -> Vec<u8> {
    (0..W * H)
        .flat_map(|i| {
            let (x, y) = (i % W, i / W);
            // Gradient, a hard diagonal, fine lines and a checker to expose changes in sampling.
            let light = if (x + 2 * y) % 227 < 12 { 55 } else { 0 };
            let grid = if (x / 13 + y / 11) % 2 == 0 { 31 } else { 0 };
            let fine = if x % 5 == 0 { 18 } else { 0 };
            [
                (x * 148 / W + light + grid) as u8,
                (y * 135 / H + light + fine) as u8,
                ((x + y) * 157 / (W + H) + grid + fine) as u8,
                255,
            ]
        })
        .collect()
}

fn circles(shapes: &[(f32, f32, f32)]) -> Vec<u8> {
    shapes
        .iter()
        .flat_map(|&(cx, cy, radius)| {
            (0..W * H).map(move |i| {
                let (x, y) = ((i % W) as f32 + 0.5, (i / W) as f32 + 0.5);
                super::to_u8(radius + 0.5 - ((x - cx).powi(2) + (y - cy).powi(2)).sqrt())
            })
        })
        .collect()
}

#[test]
#[ignore = "opt-in release benchmark"]
fn render_speed() {
    let backdrop = backdrop();
    let keynote = Params {
        depth: 26.0,
        refraction: 90.0,
        frost: 6.0,
        light_intensity: 1.0,
        dispersion: 30.0,
        ..Params::default()
    };
    let merge = Params {
        merge: 90.0,
        depth: 34.0,
        refraction: 60.0,
        dispersion: 25.0,
        frost: 0.0,
        light_intensity: 1.0,
        brightness: 0.0,
        saturation: 1.15,
        bevel: 0.0,
        glare: 0.9,
        glare_focus: 0.35,
        glare_size: 30.0,
        fresnel: 0.4,
        ..Params::default()
    };
    let pair = Params {
        merge: 110.0,
        depth: 50.0,
        ..merge
    };
    let pair_override = Params {
        dome: 1.0,
        refraction: 150.0,
        tint: [0.4, 0.8, 1.0, 0.3],
        ..pair
    };
    let keynote_circles = [
        (745.4, 481.2, 110.0),
        (938.7, 488.5, 95.0),
        (1095.0, 520.2, 81.0),
        (1164.5, 674.5, 91.0),
        (976.0, 688.8, 108.0),
        (761.5, 686.4, 111.0),
    ];
    let pair_circles = [(820.0, 540.0, 260.0), (1150.0, 500.0, 120.0)];
    let cases: [(&str, Params, &[(f32, f32, f32)]); 7] = [
        ("keynote-2", keynote, &keynote_circles[..2]),
        ("keynote-4", keynote, &keynote_circles[..4]),
        ("keynote-6", keynote, &keynote_circles),
        (
            "merge-meet",
            merge,
            &[
                (880.0, 560.0, 150.0),
                (1060.0, 520.0, 110.0),
                (960.0, 420.0, 85.0),
            ],
        ),
        (
            "merge-split",
            merge,
            &[
                (640.0, 600.0, 150.0),
                (1300.0, 420.0, 110.0),
                (1000.0, 860.0, 85.0),
            ],
        ),
        ("pair-base", pair, &pair_circles),
        ("pair-override", pair_override, &pair_circles),
    ];
    let baseline = std::env::var_os("LG_PERF_BASELINE").map(PathBuf::from);
    let record = std::env::var_os("LG_PERF_RECORD").is_some();
    let runs = std::env::var("LG_PERF_RUNS")
        .ok()
        .map_or(7, |n| n.parse::<usize>().unwrap().max(1));
    let timer_cost = (0..1000)
        .map(|_| Instant::now().elapsed().as_nanos() as u64)
        .sum::<u64>()
        / 1000;
    for (name, params, shapes) in cases {
        let masks = circles(shapes);
        let mut out = vec![0; backdrop.len()];
        render(&params, &backdrop, &masks, W, H, &mut out, None);
        let mut elapsed: Vec<_> = (0..runs)
            .map(|_| {
                let start = Instant::now();
                render(&params, &backdrop, &masks, W, H, &mut out, None);
                start.elapsed().as_secs_f64() * 1000.0
            })
            .collect();
        elapsed.sort_by(f64::total_cmp);
        print!("{name} median={:.3} ms", elapsed[runs / 2]);
        if let Some(path) = &baseline {
            let file = path.join(format!("{name}.rgba"));
            if record {
                std::fs::create_dir_all(path).unwrap();
                std::fs::write(file, &out).unwrap();
            } else {
                let old = std::fs::read(file).unwrap();
                assert_eq!(old.len(), out.len());
                let (mut max, mut max_alpha, mut sum, mut active_sum, mut active_samples) =
                    (0u8, 0u8, 0u64, 0u64, 0u64);
                for (a, b) in old.chunks_exact(4).zip(out.chunks_exact(4)) {
                    max_alpha = max_alpha.max(a[3].abs_diff(b[3]));
                    for (&a_ch, &b_ch) in a.iter().zip(b) {
                        let d = a_ch.abs_diff(b_ch);
                        max = max.max(d);
                        sum += u64::from(d);
                        if a[3] != 0 || b[3] != 0 {
                            active_sum += u64::from(d);
                            active_samples += 1;
                        }
                    }
                }
                let mean = sum as f64 / out.len() as f64;
                let active_mean = active_sum as f64 / active_samples as f64;
                print!(" max={max} mean={mean:.6} active_mean={active_mean:.6} alpha_max={max_alpha} /255");
                assert!(mean <= 0.5 && active_mean <= 0.5 && max_alpha == 0);
            }
        }
        println!();

        // Frame wall and sampled pixel CPU time are different measurements.
        PROFILE_FRAME.set(true);
        for time in &TIMES {
            time.store(0, Relaxed);
        }
        for _ in 0..runs {
            render(&params, &backdrop, &masks, W, H, &mut out, None);
        }
        for (name, time) in STAGES[..REFRACTION].iter().zip(&TIMES) {
            print!(
                " {name}={:.3}",
                time.load(Relaxed) as f64 / (runs as f64 * 1e6)
            );
        }
        println!(" ms wall (stage means)");
        PROFILE_FRAME.set(false);
        PIXELS.store(0, Relaxed);
        for time in &TIMES[REFRACTION..] {
            time.store(0, Relaxed);
        }
        SAMPLE_PIXELS.store(true, Relaxed);
        for _ in 0..runs {
            render(&params, &backdrop, &masks, W, H, &mut out, None);
        }
        SAMPLE_PIXELS.store(false, Relaxed);
        let overhead = timer_cost * PIXELS.load(Relaxed);
        for (name, time) in STAGES[REFRACTION..].iter().zip(&TIMES[REFRACTION..]) {
            print!(
                " {name}={:.3}",
                time.load(Relaxed).saturating_sub(overhead) as f64 * SAMPLE as f64
                    / (runs as f64 * 1e6)
            );
        }
        println!(" ms CPU (sampled)");
    }
}
