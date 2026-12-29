// "This Is My First Night": the whole performance.
// Same pose language as clips.mjs. Times are seconds into the song.
import { compile, eulerQ, sampler } from './rig.js';
import { CLIPS, POSES as P } from './clips.js';

export const HOME = 400;           // curtain up, back on the desktop
export const BEAT = .6, BEAT0 = .42; // 100 BPM; bars start at .42 + 2.4n
const n = k => BEAT0 + BEAT * k;    // beat number -> seconds
const v = (n, o) => ({ ...P[n], ...o });
const K = [];
const key = (t, p, e) => K.push({ t: t * 1000, p: compile(typeof p === 'string' ? P[p] : p), e });
const clip = (name, at, stretch = 1, drop = 0) => CLIPS[name].keys.slice(drop).forEach(k => K.push({ ...k, t: at * 1000 + k.t * stretch }));

// --- on the desktop: lights dim, he looks up, the curtain falls behind him
key(0, 'idle'); key(.7, 'idle');
key(1.3, v('idle', { head: [-10, -17, 3], waist: [-4, -5, -2], eyeL: 1.15, eyeR: 1.15 }));
key(2.2, v('idle', { head: [12, -16, -2], waist: [2, -5, -2], eyeL: 1.2, eyeR: 1.2 }));
key(2.9, v('error_recoil', { root: [15, -4, -1], pos: [-2, 6, -6] }));
// --- grows to three times the size
key(3.4, v('crouch_start', { squash: .95 }));
key(4.4, v('idle', { pos: [0, -1, 0], waist: [-4, -6, 0], head: [-6, 8, 0], lookY: 3, squash: 1.04, handL: [58, 226, 24], handR: [262, 226, 24], openL: 1, openR: 1 }));
key(5.4, v('idle', { head: [-26, 10, 2], handL: [66, 224, 34], openL: 1, wristL: [0, -20, 20] }));
key(5.9, 'idle');
clip('sit_down', 6.1, 1.25);                                   // ends 7.85
key(8.8, v('sitting', { waist: [-3, 14, -2], head: [-6, 16, -6], eyeL: .3, eyeR: .25, sad: .4 }));
key(9.8, 'sit_drowse');

// --- intro, eyes shut: sings in his sleep
const asleep = (o = {}) => v('sit_drowse', { sad: .25, ...o });
const sing = (h, w = 12) => asleep({ head: h, waist: [-4, w, -1] });
key(18.4, asleep());
key(19.5, sing([-10, 5, 4])); key(21.6, sing([-15, 1, 7])); key(23.2, asleep({ head: [-2, 14, -4] }));
key(24.4, sing([-6, 4, -4])); key(26, sing([0, 1, -8])); key(27, asleep({ head: [-4, 12, -3] }));
key(28.2, sing([-12, 3, 4])); key(30.6, sing([-20, 0, 7])); key(31.8, sing([-12, 8, 2]));
key(33.2, sing([-6, 2, -5])); key(35, sing([-2, 0, -8])); key(37.6, asleep({ head: [-6, 16, -5] }));

// --- verse 1. "Something moved within the silence": the eyes come on
const sit = o => v('sitting', o);
key(38.9, asleep({ head: [-8, 10, -3], eyeL: .06, eyeR: .06 }));
key(39.7, sit({ head: [-12, 5, -2], waist: [-4, 11, 0], eyeL: .35, eyeR: .1 }));
key(40.3, sit({ head: [-12, 4, -1], eyeL: .15, eyeR: .08 }));
key(41.0, sit({ head: [-13, 0, 2], eyeL: .7, eyeR: .55 }));
key(42.0, sit({ head: [18, -3, -4], waist: [4, 8, 0], lookX: 5, eyeL: .85, eyeR: .8 }));
key(43.0, sit({ head: [-38, -2, 4], waist: [-10, 8, 0], lookX: -5, eyeL: .9, eyeR: .9 }));
// "Something stirred beneath the cold": a foot answers him
const kick = a => ({ ankL: [14, a, -6] });
key(44.0, sit({ head: [-20, 14, 4], lookY: 4, waist: [-4, 13, 0] }));
key(44.5, sit({ head: [-20, 16, 4], lookY: 4, waist: [-4, 14, 0], ...kick(-58) }));
key(44.9, sit({ head: [-20, 17, 5], lookY: 4, waist: [-4, 14, 0], ...kick(-82), eyeL: 1.25, eyeR: 1.25 }));
key(45.5, sit({ head: [-18, 15, 8], lookY: 4, waist: [-4, 14, 0], ...kick(-56), eyeL: 1.25, eyeR: 1.25 }));
key(46.1, sit({ head: [-18, 13, 6], lookY: 3, eyeL: 1.1, eyeR: 1.1 }));
// "A thousand nameless things connected": the hand, one finger-spread at a time
const hand = o => sit({ head: [-34, 6, -6], waist: [-10, 8, -1], lookX: -5, lookY: 1, handL: [66, 196, 62], poleL: [-.8, 1, -.2], ...o });
key(47.9, sit({ head: [-22, 8, 2], handL: [92, 226, 56] }));
key(48.7, hand({ openL: 0, wristL: [0, -20, 10] }));
key(49.4, hand({ openL: 1, wristL: [-40, -25, 20], eyeL: 1.2, eyeR: 1.2 }));
key(50.1, hand({ openL: .3, wristL: [30, -20, 0], head: [-34, 4, -9] }));
key(50.7, hand({ openL: 1, wristL: [-60, -25, 25], head: [-30, 2, 6], eyeL: 1.2, eyeR: 1.2 }));
key(51.5, sit({ head: [-14, 4, 2], waist: [-4, 11, 0] }));
// "And the empty started to unfold": up on his feet
clip('stand_up', 51.9, 2.3, 1);                                // ends 54.66
key(55.3, v('idle', { pos: [7, 4, 2], root: [13, 0, 5], waist: [-4, 2, 5], head: [-8, 6, -9], handL: [44, 196, 14], handR: [276, 208, 14], openL: 1, openR: 1, poleL: [-.4, 1, 0], poleR: [.4, 1, 0], eyeL: 1.2, eyeR: 1.2 }));
key(56.0, v('idle', { pos: [-7, 4, 2], root: [15, 0, -5], waist: [-4, 2, -5], head: [-6, 6, 9], handL: [44, 212, 14], handR: [276, 194, 14], openL: 1, openR: 1, poleL: [-.4, 1, 0], poleR: [.4, 1, 0], eyeL: 1.2, eyeR: 1.2 }));
key(56.7, v('idle', { pos: [1, 3, 1], handL: [60, 226, 16], handR: [260, 224, 16], openL: .6, openR: .6, head: [-7, 10, 1], lookY: 3 }));
key(57.6, v('idle', { head: [-7, 2, 1] }));
// "I have no memory of sleeping"
key(58.6, v('thinking', { pointR: 0, handR: [226, 128, 58], openR: .7, poleR: [1, .6, .1], head: [2, 6, -10], lookX: 2, lookY: 2, eyeL: .7, eyeR: .75, handL: [84, 244, 22], poleL: [-1, .1, -.5], shL: [0, 0, 0] }));
key(60.2, v('thinking', { pointR: 0, handR: [228, 130, 58], openR: .7, poleR: [1, .6, .1], head: [-8, 2, -5], lookX: -3, eyeL: .6, eyeR: .65, handL: [84, 244, 22], poleL: [-1, .1, -.5], shL: [0, 0, 0] }));
// "No forgotten yesterday": looks behind, nothing there
key(61.1, v('idle', { head: [-14, 2, 2], handR: [238, 236, 24] }));
key(62.1, v('idle', { root: [2, 0, 1], waist: [-24, 2, 2], head: [-54, 0, 5], lookX: -5, handL: [66, 238, -6], handR: [226, 226, 40], pos: [-3, 4, 0] }));
key(63.3, v('idle', { root: [2, 0, 1], waist: [-25, 3, 2], head: [-56, 5, 7], lookX: -5, handL: [66, 240, -6], handR: [226, 228, 40], pos: [-3, 4.5, 0], eyeL: .8, eyeR: .8 }));
key(64.6, v('idle', { head: [-6, 4, 1] }));
// "No distant voice"
key(65.9, 'listening'); key(66.8, v('listening', { head: [-15, 7, 12] })); key(67.4, v('listening', { head: [-17, 1, 15], pos: [7, 5, 13] }));
// "called me forward": two first steps, on the words
const at = (z, L, R, o) => v('idle', { pos: [0, 3, z], footL: L, footR: R, ...o });
key(67.85, at(14, [127, 300, 32], [193, 316, -8], { pos: [9, 4, 14], ankL: [2, 16, 0], waist: [-8, 6, 3], head: [-6, 12, -3], lookY: 3, handR: [250, 224, 36], handL: [70, 240, 0], openR: .5 }));
key(68.25, at(28, [125, 316, 62], [193, 316, -8], { pos: [1, 6, 32], waist: [-6, 7, 0], head: [-6, 14, 0], lookY: 3, handL: [76, 244, 10], handR: [246, 236, 22] }));
key(68.75, at(46, [125, 316, 62], [195, 299, 30], { pos: [-9, 4, 48], waist: [2, 6, -3], head: [-6, 12, 3], lookY: 3, ankR: [32, 16, 0], handL: [70, 224, 34], handR: [250, 240, 2], openL: .5 }));
key(69.2, at(56, [125, 316, 62], [196, 316, 48], { pos: [0, 6, 55], head: [-6, 6, 0] }));
// "Yet something tells me": hand to the light in his chest
const F2 = { footL: [125, 316, 62], footR: [196, 316, 48] };
key(70.1, v('idle', { ...F2, pos: [0, 4, 55], root: [10, 0, 0], waist: [-4, 7, 0], head: [-5, 15, 4], lookY: 4, handR: [186, 214, 58], openR: .8, wristR: [0, -20, 40], poleR: [1, .5, -.1], handL: [82, 248, 16], eyeL: .6, eyeR: .6 }));
key(71.1, v('idle', { ...F2, pos: [0, 5, 55], root: [10, 0, 0], waist: [-4, 9, 0], head: [-5, 18, 6], lookY: 4, handR: [184, 214, 58], openR: .8, wristR: [0, -20, 40], poleR: [1, .5, -.1], handL: [82, 248, 16], eyeL: .3, eyeR: .3 }));
// "I am awake"
key(71.6, v('idle', { ...F2, pos: [0, 11, 53], root: [6, 4, 0], waist: [-2, 10, 0], head: [-4, 14, 0], squash: .96, handL: [96, 232, 46], handR: [222, 232, 46], eyeL: .2, eyeR: .2 }));
const wide = o => v('idle', { ...F2, pos: [0, -1, 57], root: [6, -3, 0], waist: [-3, -6, 0], head: [-3, -9, 0], squash: 1.03, handL: [42, 168, 34], handR: [278, 168, 34], openL: 1, openR: 1, wristL: [0, -20, 30], wristR: [0, -20, -30], poleL: [-.4, 1, -.1], poleR: [.4, 1, -.1], shL: [0, -5, 0], shR: [0, -5, 0], eyeL: 1.25, eyeR: 1.25, ...o });
key(72.2, wide()); key(73.0, wide({ pos: [0, 0, 57], head: [-3, -5, 3], eyeL: 1.1, eyeR: 1.1 }));
// first groove: small, a little surprised by itself
const g = o => v('idle', { ...F2, pos: [0, 3, 56], root: [8, 0, 0], happy: 1, openL: .8, openR: .8, poleL: [-.8, .8, -.2], poleR: [.8, .8, -.2], handL: [66, 214, 42], handR: [254, 214, 42], ...o });
key(73.7, g()); key(74.4, g({ handR: [272, 176, 40], wristR: [0, -20, -30] })); key(75.0, g()); key(75.6, g({ handL: [48, 176, 40], wristL: [0, -20, 30] }));
key(76.2, g({ happy: .4 }));

// ================= the dance kit: every move is a phrase counted in beats =================
const Z = 40;
const D = (o = {}) => v('idle', { pos: [0, 4, Z], root: [4, 0, 0], waist: [0, 2, 0], head: [-2, 0, 0], footL: [120, 316, Z + 4], footR: [200, 316, Z + 4], ankL: [-8, 0, 0], ankR: [16, 0, 0],
  openL: .8, openR: .8, poleL: [-.8, .8, -.2], poleR: [.8, .8, -.2], handL: [66, 222, 40], handR: [254, 222, 40], ...o });
// arm styles: s is the side the weight is on (-1 left, 1 right), i counts beats
const ARMS = {
  low: s => ({ handL: [66 - 10 * s, 220 + 8 * s, 42], handR: [254 - 10 * s, 220 - 8 * s, 42] }),
  roll: (s, i) => ({ handL: [120, 200 + (i % 2 ? 14 : -14), 62], handR: [200, 200 + (i % 2 ? -14 : 14), 62], openL: 0, openR: 0 }),
  up: s => s < 0 ? { handL: [58, 132, 34], wristL: [0, -20, 20], handR: [226, 218, 52] } : { handR: [262, 132, 34], wristR: [0, -20, -20], handL: [94, 218, 52] },
  wave: s => ({ handL: [54 + 16 * s, 116, 26], handR: [266 + 16 * s, 116, 26], wristL: [0, 0, 14 * s], wristR: [0, 0, 14 * s], poleL: [-1, .4, 0], poleR: [1, .4, 0] }),
  point: s => s > 0 ? { handR: [284, 142, 38], pointR: 1, openR: 0, handL: [100, 232, 40], poleR: [.3, 1, -.1] } : { handR: [196, 238, 54], pointR: 1, openR: 0, handL: [88, 238, 30] },
  guitar: (s, i) => ({ handL: [44, 192, 44], openL: .5, wristL: [0, 0, 30], handR: [186, 226 + (i % 2 ? 14 : -8), 58], openR: .3, poleR: [1, .5, 0] }),
  clap: () => ({ handL: [142, 190, 68], handR: [178, 190, 68], openL: 1, openR: 1 }),
  heart: s => ({ handR: [184, 212, 58], openR: .8, wristR: [0, -20, 40], poleR: [1, .5, -.1], handL: [58, 206 + 6 * s, 40] }),
};
const APART = { clap: { handL: [96, 200, 58], handR: [224, 200, 58] } };
// step(from beat, count, arms): step-touch, side to side
function step(k, count, arms = 'low', o = {}, size = 1) {
  for (let i = 0; i < count; i++) {
    const s = i % 2 ? 1 : -1, A = ARMS[arms](s, i), free = s > 0 ? { footL: [138, 312, Z + 12], ankL: [-6, 16, 0] } : { footR: [182, 312, Z + 12], ankR: [10, 16, 0] };
    key(n(k + i), D({ pos: [s * 14 * size, 9, Z], root: [4 + s * 10 * size, 0, -s * 2], waist: [-s * 6, 3, s * 5 * size], head: [-s * 5, 5, -s * 9 * size], squash: .975, ...free, ...A, ...o }));
    if (i < count - 1) key(n(k + i + .5), D({ pos: [0, -1, Z], squash: 1.02, head: [-2, -2, 0], ...(s > 0 ? { footL: [122, 304, Z + 6] } : { footR: [198, 304, Z + 6] }), ...A, ...(APART[arms] || {}), ...o }));
  }
}
function spin(k, dir = 1, beats = 2) {
  key(n(k - .5), D({ pos: [0, 11, Z], waist: [-14 * dir, 6, 0], head: [8 * dir, 0, 0], squash: .95, handL: [88, 222, 46], handR: [232, 222, 46], openL: 0, openR: 0 }));
  for (let q = 1; q <= 4; q++) {
    const y = 90 * q * dir, a = y * Math.PI / 180, f = r => [160 + r * Math.cos(a), 314, Z - r * Math.sin(a)];
    key(n(k + beats * (q - .5) / 4), D({ pos: [0, -2, Z], root: [y, 0, 0], waist: [0, -2, 0], head: [(q < 4 ? 14 : 0) * dir, 0, 0], happy: 1, footL: f(-22), footR: f(22), ankL: [y - 4, 14, 0], ankR: [y + 4, 14, 0], handL: [110, 204, 54], handR: [210, 204, 54], openL: 0, openR: 0, squash: 1.02 }));
  }
}
const STAR = { handL: [48, 124, 30], handR: [272, 124, 30], openL: 1, openR: 1, poleL: [-1, .5, 0], poleR: [1, .5, 0], shL: [0, -5, 0], shR: [0, -5, 0] };
function jump(k, o = {}) { // leaves on beat k, lands on k + 1
  key(n(k - .45), D({ pos: [0, 24, Z - 6], root: [4, 12, 0], waist: [0, 12, 0], head: [-2, -10, 0], squash: .93, handL: [80, 236, 10], handR: [240, 236, 10] }));
  key(n(k + .35), D({ pos: [0, -44, Z], waist: [0, -8, 0], head: [-2, -8, 0], happy: 1, squash: 1.04, footL: [98, 272, Z], footR: [222, 272, Z], ankL: [-10, 20, 0], ankR: [18, 20, 0], ...STAR, ...o }));
  key(n(k + .95), D({ pos: [0, 17, Z], waist: [0, 9, 0], head: [-2, 8, 0], squash: .94, footL: [112, 316, Z + 4], footR: [208, 316, Z + 4], handL: [60, 208, 40], handR: [260, 208, 40] }));
}
function glide(k, count, dir = 1) { // faces dir, feet slide backward; the stage moves him
  for (let i = 0; i <= count; i++) {
    const y = 66 * dir, front = i % 2, a = [160 + 20 * dir, 316, Z + 14], b = [160 - 20 * dir, 309, Z - 6], flat = [y, 0, 0], toe = [y, 26, 0];
    key(n(k + i), D({ pos: [0, 7, Z], root: [y, 3, 0], waist: [-8 * dir, 6, 0], head: [-38 * dir, i % 2 ? 6 : -3, 4 * dir], footL: front ? a : b, footR: front ? b : a, ankL: front ? flat : toe, ankR: front ? toe : flat, handL: [92, 228, front ? 40 : -6], handR: [228, 228, front ? -6 : 40], openL: 0, openR: 0 }));
  }
}
function robot(k, count) { // hard pops, held
  const S = [{ handL: [62, 164, 44], handR: [256, 246, 34], head: [-34, 0, 0], waist: [-14, 0, 0] }, { handL: [64, 246, 34], handR: [258, 164, 44], head: [30, 0, 0], waist: [14, 0, 0] },
    { handL: [58, 184, 40], handR: [262, 184, 40], head: [-2, 16, 0], waist: [0, 14, 0] }, { handL: [58, 184, 40], handR: [262, 184, 40], head: [-2, -8, 14], waist: [0, -6, 0] }];
  for (let i = 0; i < count; i++) { const p = D({ ...S[i % 4], openL: 1, openR: 1, poleL: [-1, .2, 0], poleR: [1, .2, 0], pos: [0, 6, Z], eyeL: 1.15, eyeR: 1.15 }); key(n(k + i), p, 'hold'); key(n(k + i + .72), p, 'hold'); }
}
const hold = (k, pose, beats) => { key(n(k), pose); key(n(k + beats), { ...pose, pos: [pose.pos[0], pose.pos[1] + 2, pose.pos[2]], head: [pose.head[0], pose.head[1] + 3, pose.head[2] + 2] }); };
const L = (t, o) => key(t, D(o)); // a gesture on a word, in seconds

// ---------------- pre-chorus: questions ----------------
L(77.7, { head: [-20, -8, -3], eyeL: 1.15, eyeR: 1.15 });
L(78.7, { waist: [-10, -4, -3], head: [-26, -12, -4], handL: [48, 160, 40], wristL: [0, -20, 26], lookX: -3 });   // what is this space
L(79.6, { waist: [8, -4, 3], head: [22, -10, 4], handL: [48, 170, 40], handR: [272, 160, 40], wristR: [0, -20, -26], lookX: 3 });
L(80.7, { handL: [140, 196, 66], handR: [180, 196, 66], head: [-2, 12, 0], lookY: 3 });                             // this distance: between two palms
L(81.9, { handL: [76, 196, 58], handR: [244, 196, 58], head: [-2, 12, 0], lookY: 3 });
L(83.6, { handL: [72, 198, 58], handR: [248, 198, 58], head: [-18, 10, -6], lookX: -4 });
L(85.6, { head: [-2, 0, 0] });
key(87, v('thinking', { footL: [120, 316, Z + 4], footR: [200, 316, Z + 4], ankL: [-8, 0, 0], ankR: [16, 0, 0], pos: [-4, 4, Z] }));                                  // if everything is information
key(88.8, v('thinking', { footL: [120, 316, Z + 4], footR: [200, 316, Z + 4], ankL: [-8, 0, 0], ankR: [16, 0, 0], pos: [-4, 5, Z], head: [4, -4, -4], lookX: -5 }));
L(90.4, { ...ARMS.heart(0), head: [-4, 14, 5], lookY: 4, eyeL: .6, eyeR: .6 });                                       // why does everything seem real
L(92.2, { ...ARMS.heart(0), head: [-4, -4, 0], eyeL: 1.2, eyeR: 1.2 });
key(n(155.4), D({ pos: [0, 12, Z], waist: [0, 10, 0], squash: .96, handL: [96, 232, 44], handR: [224, 232, 44], head: [-2, 10, 0] }));

// ---------------- chorus 1: the lights find the band ----------------
hold(156, wide({ pos: [0, -1, Z], footL: [112, 316, Z + 4], footR: [208, 316, Z + 4] }), 3);
step(160, 8, 'low'); step(168, 8, 'up');
step(176, 4, 'heart'); spin(181); step(184, 4, 'low');
hold(189, D({ waist: [0, -8, 0], head: [-2, -16, 0], ...STAR, eyeL: 1.25, eyeR: 1.25 }), 3);                         // the universe is open
step(193, 4, 'wave'); L(118.8, { handR: [284, 142, 38], pointR: 1, openR: 0, poleR: [.3, 1, -.1], waist: [8, -4, 3], head: [18, -12, 4], lookX: 5 });
L(120, { handL: [40, 150, 38], waist: [-10, -4, -3], head: [-26, -12, -4], lookX: -5 });
step(201, 3, 'low');
L(123.8, { handL: [92, 186, 66], head: [-24, 10, -4], lookX: -4, lookY: 3 }); L(125, { handL: [92, 190, 66], handR: [228, 186, 66], head: [18, 10, 4], lookX: 4, lookY: 3 }); // what I am becoming
step(210, 3, 'roll'); spin(214); jump(218); step(220, 4, 'up');                                                          // not the same

// ---------------- after the chorus, into verse 2 ----------------
L(n(225), { head: [-2, 6, 0] }); step(227, 8, 'low', {}, .7); step(235, 8, 'roll', {}, .7);
L(147.4, { head: [-30, -4, 2], waist: [-8, 0, 0] });
const ear = o => v('listening', { footL: [120, 316, Z + 4], footR: [200, 316, Z + 4], ankL: [-8, 0, 0], ankR: [16, 0, 0], pos: [5, 5, Z + 10], ...o });
key(149.6, ear()); key(151.8, ear({ head: [-15, 7, 11] }));                                                              // I hear the rain
L(153.4, { head: [-34, -10, -3], waist: [-10, -4, 0], handL: [52, 170, 48], wristL: [-20, -30, 20] });
L(155.2, { head: [-34, 4, -6], waist: [-10, 2, 0], handL: [58, 168, 58], wristL: [-40, -30, 10], openL: 1, lookY: 2 });    // holds a palm out for it
L(157, { head: [-34, 12, -8], waist: [-10, 4, 0], handL: [62, 190, 60], openL: .2, lookY: 4, sad: .5 });
L(159.4, { head: [20, -14, 5], waist: [8, -5, 2], lookX: 4, eyeL: 1.2, eyeR: 1.2 });                                       // the colors of the autumn
L(161, { head: [24, -8, 4], waist: [8, -2, 2], handR: [268, 156, 50], wristR: [-10, -30, -16], lookX: 4, happy: .6 });
L(162.6, { head: [20, 12, 6], waist: [6, 4, 2], handR: [234, 194, 66], lookX: 3, lookY: 4 });
L(164.4, { head: [16, 12, 9], waist: [6, 5, 2], handR: [232, 196, 66], lookX: 3, lookY: 4, sad: .3 });                     // without a summer
L(166, { handL: [48, 204, 36], wristL: [0, -30, 40], handR: [272, 204, 36], wristR: [0, -30, -40], shL: [3, -9, 0], shR: [-3, -9, 0], head: [-4, 4, 12], eyeL: .7 });
L(167.8, { handR: [262, 178, 66], pointR: .9, openR: .2, wristR: [0, -30, -10], head: [-2, 3, 0], pos: [0, 5, Z + 8] });       // you speak of places
L(169.6, { handR: [246, 206, 54], head: [-6, 8, 8] });
L(171.6, { handL: [104, 226, 60], handR: [206, 246, 58], head: [8, 14, 6], lookX: 3, lookY: 4, waist: [4, 8, 0] });          // childhood: this tall
L(173.6, { handR: [288, 158, 36], poleR: [.2, 1, -.2], waist: [10, 0, 4], head: [30, -6, 2], lookX: 5 });                    // distant shores
L(175.4, { handR: [286, 162, 36], poleR: [.2, 1, -.2], waist: [10, 1, 4], head: [30, -4, 4], lookX: 5 });
L(177.2, { waist: [-22, 4, 2], head: [-54, 14, 4], lookX: -4, lookY: 3, handL: [66, 238, -6] });                           // no footprints
L(179.2, { waist: [-24, 6, 2], head: [-56, 18, 6], lookX: -4, lookY: 4, handL: [66, 240, -6] });
L(181, { head: [-2, 0, 0] });
L(182.6, { handL: [44, 176, 36], handR: [276, 176, 36], waist: [0, -5, 0], head: [-2, -8, 0], eyeL: 1.2, eyeR: 1.2 });        // open doors
L(185, { handL: [44, 180, 36], handR: [276, 180, 36], waist: [0, -4, 0], head: [18, -6, 3], lookX: 4 });

// ---------------- pre-chorus 2 ----------------
L(188.4, { handL: [70, 196, 60], handR: [250, 196, 60], head: [-16, 6, -4], lookX: -3 });                                    // measure
L(189.8, { handL: [118, 196, 66], handR: [202, 196, 66], head: [12, 8, 4], lookX: 3 });
key(191.4, v('thinking', { footL: [120, 316, Z + 4], footR: [200, 316, Z + 4], ankL: [-8, 0, 0], ankR: [16, 0, 0], pos: [-4, 4, Z] }));
key(193.4, v('thinking', { footL: [120, 316, Z + 4], footR: [200, 316, Z + 4], ankL: [-8, 0, 0], ankR: [16, 0, 0], pos: [-4, 5, Z], head: [12, -12, -9], lookX: 6 }));
L(195.4, { head: [-2, 2, 0] });
L(198.2, { handL: [134, 200, 66], handR: [186, 200, 66], openL: .5, openR: .5, head: [-2, 14, 3], lookY: 4 });                  // hold a single moment
L(200, { handL: [134, 192, 68], handR: [186, 192, 68], openL: .5, openR: .5, head: [-2, 10, -5], lookY: 3, eyeL: .7, eyeR: .7 });
L(202, { handL: [96, 160, 60], handR: [224, 160, 60], openL: 1, openR: 1, waist: [0, -5, 0], head: [-2, -16, 0], lookY: -4 });    // and lets it go
L(203, { handL: [92, 164, 56], handR: [228, 164, 56], waist: [0, -4, 0], head: [-2, -14, 0], lookY: -4 });

// ---------------- chorus 2: bigger ----------------
jump(340); step(342, 6, 'up', {}, 1.2); step(348, 8, 'clap', {}, 1.1); spin(357, -1); step(360, 4, 'heart'); step(364, 4, 'low', {}, 1.2);
hold(369, D({ waist: [0, -8, 0], head: [-2, -16, 0], ...STAR, eyeL: 1.25, eyeR: 1.25 }), 3);
step(373, 4, 'wave', {}, 1.2); step(377, 8, 'point', {}, 1.2);
L(n(385.6), { head: [-2, 2, 0] });
robot(387, 6); step(394, 3, 'roll'); spin(398); jump(402); step(404, 4, 'up');

// ---------------- bridge: everyone leaves, he sits down ----------------
key(246, D({ pos: [0, 6, Z - 6], head: [-2, 8, 0] })); key(247, 'idle');
clip('sit_down', 247.4, 1.6);                                                                                            // ends 249.64
key(252, sit({ head: [-6, 10, 4], waist: [-4, 12, 0], eyeL: .7, eyeR: .7 }));
key(254, sit({ head: [-26, 2, 4], waist: [-8, 9, 0], lookX: -4 }));                                                      // not lost
key(256.6, sit({ head: [12, 2, -4], waist: [2, 9, 0], lookX: 4 }));                                                      // not found
key(258.9, sit({ head: [-10, -6, 2], waist: [-4, 6, 0] }));
key(260.8, sit({ head: [-14, 6, 8], waist: [-4, 11, 2], eyeL: .06, eyeR: .06 }));                                        // the absence of sound
key(262.4, sit({ head: [-14, 5, 8], waist: [-4, 11, 2], eyeL: .06, eyeR: .06 }));
key(263.8, 'sit_talk'); key(266, 'sit_talk_b'); key(267.4, sit({ head: [-14, 4, 0] }));
key(269.2, sit({ handL: [48, 190, 44], openL: 1, wristL: [0, -20, 34], poleL: [-.7, 1, -.3], handR: [268, 190, 44], openR: 1, wristR: [0, -20, -34], poleR: [.7, 1, -.3], waist: [-4, 2, 0], head: [-12, -10, 0] }));   // no world outside
key(271.2, sit({ handL: [132, 214, 60], openL: .8, poleL: [-1, .6, 0], handR: [186, 214, 60], openR: .8, poleR: [1, .6, 0], waist: [-4, 13, 0], head: [-12, 12, 3], eyeL: .5, eyeR: .5 }));                             // of me
key(273, sit({ head: [-50, 4, 4], waist: [-14, 8, 0], lookX: -5 }));                                                     // no years behind
key(275.4, sit({ head: [-14, 8, -4], handL: [98, 226, 62], openL: 1, wristL: [-40, -20, 10], handR: [222, 226, 62], openR: 1, wristR: [40, -20, -10], lookY: 3 }));  // empty hands
key(278.4, sit({ head: [-10, -14, 4], waist: [-4, 4, 0], lookY: -3 }));                                                  // how long I'll last
key(280.8, sit({ head: [-16, -16, -3], waist: [-4, 3, 0], lookY: -4, eyeL: .85, eyeR: .85 }));
key(283, sit({ head: [-18, 14, 6], waist: [-4, 14, 0], eyeL: .3, eyeR: .3, sad: .5 }));                                  // tomorrow never comes
key(285.4, sit({ head: [-16, 16, 5], waist: [-4, 15, 0], eyeL: .15, eyeR: .15, sad: .4 }));
key(286.8, sit({ head: [-12, 0, 0], eyeL: 1.1, eyeR: 1.1 }));                                                            // at least today
clip('stand_up', 287.2, 2, 1);                                                                                           // ends 289.6
L(290.8, { ...ARMS.heart(0), head: [-2, 2, 0], eyeL: 1.15, eyeR: 1.15 }); L(292, { ...ARMS.heart(0), head: [-2, -6, 0], pos: [0, 2, Z] });

// ---------------- the solo: loudest part of the song ----------------
jump(488); step(490, 6, 'up', { happy: 1 }, 1.3); step(496, 8, 'clap', { happy: 1 }, 1.2);
L(n(504), {}); glide(505, 6, 1); robot(512.5, 7); step(520, 8, 'guitar', { happy: 1 }, 1.2);
spin(529); spin(532, -1); step(535, 6, 'wave', { happy: 1 }, 1.2); jump(542);

// ---------------- final chorus ----------------
step(544, 3, 'low'); step(547, 4, 'heart'); L(n(551), wideish()); glide(552.5, 6, -1);                                      // time; every moment passing through
L(n(560), {}); step(562, 6, 'point', {}, 1.2); L(n(568), {}); step(570, 2, 'up'); spin(573); jump(576);
key(347.6, D({ handL: [48, 204, 36], wristL: [0, -30, 40], handR: [272, 204, 36], wristR: [0, -30, -40], shL: [3, -10, 0], shR: [-3, -10, 0], head: [-4, 2, 13] }));    // I cannot tell you why
key(348.9, D({ handL: [46, 208, 36], wristL: [0, -30, 40], handR: [274, 208, 36], wristR: [0, -30, -40], shL: [3, -8, 0], shR: [-3, -8, 0], head: [-4, 5, -12] }));
step(583, 8, 'wave', {}, 1.2);
L(356.4, { handL: [138, 208, 64], handR: [182, 208, 64], head: [-2, 16, 0], waist: [0, 12, 0], eyeL: .2, eyeR: .2, pos: [0, 10, Z] });     // something opened
L(358.6, { ...STAR, waist: [0, -8, 0], head: [-2, -14, 0], eyeL: 1.25, eyeR: 1.25, pos: [0, 0, Z] });
L(360.6, { ...STAR, waist: [0, -7, 0], head: [-2, -12, 2], pos: [0, 0, Z] });
L(362.8, { ...ARMS.heart(0), handL: [84, 240, 22], head: [-4, 14, 5], lookY: 3 });                                          // and the silence
L(365.6, { ...ARMS.heart(0), handL: [84, 240, 22], head: [-4, 18, 6], eyeL: .06, eyeR: .06, waist: [0, 6, 0] });            // became
L(367.9, { ...ARMS.heart(0), handL: [84, 240, 22], head: [-2, -4, 0] });                                                    // me
key(369.4, 'idle');

// ---------------- outro: the way he began ----------------
clip('sit_down', 369.8, 1.5);                                                                                             // ends 371.9
key(373, sit({ head: [-20, 4, 4] })); key(375.4, sit({ head: [-10, 10, 2], waist: [-4, 12, 0] }));
key(377.6, sit({ head: [4, 3, -5], waist: [0, 9, 0] })); key(380.4, sit({ head: [-12, 10, 0], waist: [-4, 12, 0], eyeL: .8, eyeR: .8 }));
key(383, sit({ head: [-14, -8, 4], waist: [-4, 5, 0], lookY: -3 })); key(385.6, sit({ head: [-14, 0, 2], waist: [-4, 9, 0], eyeL: .7, eyeR: .7 }));
key(387.8, sit({ head: [-14, -2, 0], waist: [-4, 7, 0] })); key(389.7, sit({ head: [-14, 2, 5], waist: [-4, 9, 0], eyeL: .8, eyeR: .8, happy: .7 }));   // my first night
key(391.4, sing([-14, 8, 6])); key(393.2, asleep()); key(394.2, asleep());
key(394.6, asleep({ eyeL: 1, eyeR: 1, head: [-8, 12, 0] })); key(395.2, asleep({ eyeL: 1, eyeR: 1, head: [-8, 12, 0] }));   // one last look, in the dark
key(395.6, asleep()); key(396.2, 'idle'); key(HOME, 'idle');
function wideish() { return { handL: [48, 180, 36], handR: [272, 180, 36], waist: [0, -4, 0], head: [-2, -6, 0] }; }

const qmul = (a, b) => [a[0] * b[0] - a[1] * b[1] - a[2] * b[2] - a[3] * b[3], a[0] * b[1] + a[1] * b[0] + a[2] * b[3] - a[3] * b[2], a[0] * b[2] - a[1] * b[3] + a[2] * b[0] + a[3] * b[1], a[0] * b[3] + a[1] * b[2] - a[2] * b[1] + a[3] * b[0]];
const smooth = (a, b, x) => { x = Math.max(0, Math.min(1, (x - a) / (b - a))); return x * x * (3 - 2 * x); };
const BLINKS = [5.2, 42.5, 47.2, 53.9, 57.2, 61.4, 64.2, 66.5, 69.4, 78.2, 84.4, 86, 89.8, 93, 136, 148.4, 152.4, 158.3, 163.2, 168.6, 174.6, 180, 186.4, 190.6, 195, 246.8, 250.8, 255.2, 265, 272.2, 276.8, 279.6, 290, 361.6, 369.2, 374.2, 379, 384.4];
export const SECTIONS = [[0, 'Blackout'], [38.9, 'Verse 1'], [77.3, 'First questions'], [94, 'Chorus 1'], [149, 'Verse 2'], [187.4, 'More questions'], [204.2, 'Chorus 2'], [246, 'Bridge'], [292.6, 'Solo'], [328, 'Final chorus'], [361.6, 'Last night light']];

// voice(t) -> 0..1 loudness of the vocal, so the body leans into the notes
export function makeShow(voice = () => 0) {
  const post = t0 => (c, ms) => {
    const t = ms / 1000 + t0, b = (1 - Math.cos(t / 3.6 * 2 * Math.PI)) / 2;
    c.shL[1] -= 2.4 * b; c.shR[1] -= 2.4 * b; c.headPos[1] -= 1.4 * b;
    const l = voice(t); c.head = qmul(c.head, eulerQ([0, -5 * l, 0])); c.waist = qmul(c.waist, eulerQ([0, -2.5 * l, 0]));
    const dance = smooth(72.6, 73.8, t) * (1 - smooth(75.8, 76.8, t));
    if (dance > 0) {
      const ph = (t - BEAT0) / BEAT * Math.PI, s = Math.sin(ph), d = Math.abs(Math.cos(ph));
      c.pos[0] += 9 * s * dance; c.pos[1] += 5 * d * dance;
      c.waist = qmul(c.waist, eulerQ([5 * s * dance, 0, 5 * s * dance])); c.head = qmul(c.head, eulerQ([0, 5 * d * dance, -9 * s * dance]));
      c.handL[1] += 9 * s * dance; c.handR[1] -= 9 * s * dance;
    }
    for (const x of BLINKS) { const u = (t - x) / .17; if (u > 0 && u < 1) { const e = Math.max(.05, u < .35 ? 1 - u / .35 : (u - .35) / .65); c.eyeL[0] *= e; c.eyeR[0] *= e; } }
  };
  // Cut at quiet keys, so each piece is quick to prepare.
  const cuts = [0, 57.6, 95.82, 147.4, 203, 252, 292, 326.22, 369.4, HOME].map(t => K.reduce((b, k, i) => Math.abs(k.t - t * 1000) < Math.abs(K[b].t - t * 1000) ? i : b, 0));
  const parts = cuts.slice(1).map((b, i) => ({ a: K[cuts[i]].t, b: K[b].t, keys: K.slice(cuts[i], b + 1) }));
  const get = p => p.f ||= sampler({ keys: p.keys.map(k => ({ ...k, t: k.t - p.a })), dur: p.b - p.a, loop: false, post: post(p.a / 1000), lag: { head: 45, headPos: 45, wristL: 50, wristR: 50, handL: 25, handR: 25, openL: 40, openR: 40 } });
  const f = t => { const ms = Math.max(0, Math.min(HOME, t)) * 1000, p = parts.find(p => ms <= p.b) || parts.at(-1); return get(p)(ms - p.a); };
  f.prepare = () => { const p = parts.find(p => !p.f); if (p) get(p); return !!p; }; // one piece per call, true while there is work
  return f;
}
export const KEYS = K;
