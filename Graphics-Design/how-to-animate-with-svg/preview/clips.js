// Kanso Assistant v3 performances: poses, then clips. All angles [yaw, pitch, roll].
import { compile, REST } from './rig.js';
const D = Math.PI / 180;
const P = {}; // raw poses
const pose = (n, base, o = {}) => (P[n] = { ...(typeof base === 'string' ? P[base] : base), ...o });
const v = (n, o) => ({ ...P[n], ...o });
// feet that travel with the body (jumps)
const airFeet = (yaw, dx, y, sp = 24, fwd = 0, toe = 22) => {
  const a = yaw * D, c = Math.cos(a), s = Math.sin(a), f = k => [160 + dx + k * c + fwd * s, y, -k * s + fwd * c];
  return { footL: f(-sp), footR: f(sp), ankL: [yaw - 6, toe, 0], ankR: [yaw + 6, toe, 0] };
};

// ---------------- standing ----------------
pose('neutral', REST);
pose('idle', REST, {
  pos: [0, 3, 0], root: [15, 0, 1.2], waist: [-4, 1, -2.2], head: [-7, 1, 1],
  handL: [80, 251, 13], handR: [240, 249, 15], poleL: [-.5, .2, -1], poleR: [.5, .2, -1],
  footL: [127, 316, 10], footR: [193, 316, -8], ankL: [2, 0, 0], ankR: [32, 0, 0],
});
pose('idle_breathe', 'idle', { pos: [1.5, 2, 0], waist: [-4, -2, -1.5], head: [-7, 3, 0], shL: [-1, -3, 0], shR: [1, -3, 0], handL: [77, 250, 14], handR: [243, 248, 16], squash: 1.012 });
pose('blink', 'idle', { eyeL: .06, eyeR: .06, head: [-7, 3, 1] });

pose('listening', 'idle', {
  pos: [5, 5, 10], root: [2, 4, 3], waist: [-10, 9, 3], head: [-16, 2, 13],
  handR: [251, 146, 24], openR: 1, poleR: [1, .7, .1], wristR: [0, 0, 12], shR: [2, -5, 2],
  handL: [84, 243, 22], poleL: [-1, .1, -.5], eyeL: 1.18, eyeR: 1.18, lookX: 2, footR: [196, 316, 4], ankR: [26, 0, 0],
});
pose('thinking', 'idle', {
  pos: [-4, 4, -4], root: [20, -2, -2], waist: [2, 2, -3], head: [10, -9, -8],
  handR: [189, 190, 62], pointR: .8, poleR: [.8, 1, .1], shR: [-5, 0, 10], wristR: [0, -10, -10],
  handL: [176, 226, 50], poleL: [-1, .6, .1], shL: [4, 1, 8],
  eyeL: .72, eyeR: .95, lookX: 6, lookY: -4,
});
pose('speaking', 'idle', {
  pos: [2, 3, 4], root: [8, 1, 0], waist: [-8, 3, 0], head: [-3, 0, -4],
  handL: [58, 212, 44], openL: 1, wristL: [0, -20, 34], poleL: [-.7, 1, -.3], handR: [240, 232, 40], openR: .8, wristR: [0, -10, -16], poleR: [.8, .8, -.4],
});
pose('speak_b', 'speaking', {
  pos: [-3, 2, 5], root: [16, 2, 1], waist: [2, 4, 3], head: [-6, 5, 5],
  handL: [78, 232, 42], openL: .8, wristL: [0, -10, 16], handR: [264, 200, 42], openR: 1, wristR: [0, -20, -34], poleR: [.7, 1, -.3],
});
pose('point_wind', 'idle', { pos: [-8, 7, 0], root: [2, 2, -3], waist: [-16, 4, -4], head: [14, 2, 2], handR: [214, 214, 52], poleR: [1, .4, 0], pointR: .4, handL: [76, 246, 6], lookX: 5 });
pose('pointing', 'idle', {
  pos: [9, 3, 4], root: [26, 0, 4], waist: [8, 0, 5], head: [6, -2, -4],
  handR: [296, 158, 36], pointR: 1, poleR: [.2, 1, -.2], shR: [7, -4, 5], handL: [98, 236, 32], poleL: [-1, .1, -.5], lookX: 6, eyeL: 1.08, eyeR: 1.08,
});
pose('success', 'idle', {
  pos: [0, -1, 6], root: [6, -3, 2], waist: [-6, -6, 4], head: [-6, -5, 6], happy: 1,
  handR: [287, 138, 40], poleR: [.8, 1, 0], shR: [3, -6, 0], handL: [92, 230, 36], poleL: [-1, .3, -.4],
  footL: [122, 316, 12], footR: [198, 316, 0],
});
pose('error_recoil', 'idle', {
  pos: [-6, 5, -16], root: [20, -7, -3], waist: [0, -9, -3], head: [-8, -8, -6], eyeL: 1.35, eyeR: 1.35, squash: 1.02,
  handL: [62, 186, 40], openL: 1, poleL: [-1, .8, 0], handR: [258, 184, 44], openR: 1, poleR: [1, .8, 0], shL: [0, -6, 0], shR: [0, -6, 0],
});
pose('error', 'idle', {
  pos: [0, 9, 0], root: [10, 5, 0], waist: [-4, 13, 0], head: [-3, 12, 5], sad: 1, eyeL: .9, eyeR: .9, lookY: 3,
  handL: [92, 254, 22], handR: [228, 254, 22], shL: [5, 7, 6], shR: [-5, 7, 6], poleL: [-.4, 0, -1], poleR: [.4, 0, -1],
});
pose('shrug', 'idle', {
  pos: [0, 1, 2], root: [8, 0, 1], waist: [-4, 2, 0], head: [-6, 3, 13], shL: [3, -10, 2], shR: [-3, -10, 2],
  handL: [48, 204, 34], openL: 1, wristL: [0, -30, 40], poleL: [-.3, 1, 0], handR: [272, 204, 34], openR: 1, wristR: [0, -30, -40], poleR: [.3, 1, 0],
  eyeL: .7, eyeR: 1.05, sad: .25,
});
pose('stretch', 'idle', {
  pos: [0, -7, 0], root: [6, -5, 0], waist: [-3, -11, 0], head: [-3, -16, 0], squash: 1.045, eyeL: .1, eyeR: .1,
  handL: [44, 112, -4], handR: [276, 112, -4], openL: .8, openR: .8, poleL: [-1, .3, -.3], poleR: [1, .3, -.3], shL: [-2, -9, 0], shR: [2, -9, 0],
  footL: [126, 308, 10], footR: [194, 308, -8], ankL: [2, 20, 0], ankR: [32, 20, 0],
});
pose('wave_ready', 'idle', { pos: [-5, 6, 2], root: [10, 3, -2], waist: [-6, 5, -4], head: [-6, 4, -4], handR: [236, 228, 34], openR: .4 });
pose('wave_up', 'idle', {
  pos: [-4, 2, 4], root: [4, 0, -2], waist: [-6, -1, -4], head: [-2, 0, 7], happy: 1,
  handR: [282, 146, 30], openR: 1, wristR: [-68, 0, 0], poleR: [.5, 1, .1], shR: [4, -7, 2], handL: [80, 247, 18],
});
pose('wave_in', 'wave_up', { handR: [268, 138, 34], wristR: [-68, 0, 24], head: [-2, 1, 5] });
pose('wave_out', 'wave_up', { handR: [298, 160, 28], wristR: [-68, 0, -20], head: [-2, 0, 9], pos: [-5, 2.5, 4] });

// ---------------- crouch and sit ----------------
pose('crouch_start', 'idle', {
  pos: [0, 9, -8], root: [18, 9, 0], waist: [0, 9, 0], head: [2, 10, 0], lookY: 3,
  handL: [84, 238, 34], handR: [238, 236, 36],
});
pose('crouch', 'idle', {
  pos: [0, 27, -28], root: [21, 20, 0], waist: [0, 16, 0], head: [-2, -16, 0],
  handL: [96, 214, 62], handR: [226, 214, 62], openL: .7, openR: .7, poleL: [-1, .6, 0], poleR: [1, .6, 0], kneeL: [-.35, 0, 1], kneeR: [.35, 0, 1],
});
const SF = { footL: [133, 307.5, 30], footR: [211, 307.5, 2], ankL: [14, -80, -6], ankR: [36, -80, 6] };
pose('sit_lower', 'crouch', {
  pos: [-2, 42, -44], root: [23, 4, 0], waist: [0, 14, 0], head: [-3, -10, 0], squash: 1.01,
  handL: [84, 226, 40], handR: [240, 226, 40], footL: [131, 313, 20], footR: [204, 313, 0], ankL: [8, -20, 0], ankR: [34, -20, 0], kneeL: [-.35, -.6, .8], kneeR: [.35, -.6, .8],
});
pose('sit_impact', 'sit_lower', { pos: [-2, 53, -46], squash: .95, waist: [0, 15, 0], head: [-3, 7, 0], ...SF, kneeL: [-.35, -1, .4], kneeR: [.35, -1, .4], ankL: [14, -64, -6], ankR: [36, -64, 6], eyeL: .35, eyeR: .35, handL: [82, 240, 30], handR: [240, 240, 30] });
pose('sitting', 'idle', {
  pos: [-2, 50, -46], root: [25, -7, 0], waist: [-4, 9, 0], head: [-14, -1, 1], ...SF, kneeL: [-.35, -1, .3], kneeR: [.35, -1, .3],
  handL: [104, 234, 50], handR: [218, 234, 50], poleL: [-1, .3, -.3], poleR: [1, .3, -.3],
});
pose('sit_breathe', 'sitting', { waist: [-4, 6, 0], head: [-14, 1, 0], shL: [-1, -3, 0], shR: [1, -3, 0] });
pose('sit_listen', 'sitting', { waist: [-10, 15, 4], head: [-20, -3, 13], handR: [251, 146, 26], openR: 1, poleR: [1, .7, .1], wristR: [0, 0, 12], shR: [2, -5, 2], eyeL: 1.18, eyeR: 1.18 });
pose('sit_talk', 'sitting', { root: [22, -5, 0], waist: [-8, 7, -2], head: [-10, 0, -5], handL: [56, 212, 44], openL: 1, wristL: [0, -20, 34], poleL: [-.7, 1, -.3] });
pose('sit_talk_b', 'sitting', { root: [27, -6, 1], waist: [2, 9, 2], head: [-18, 4, 5], handR: [264, 204, 44], openR: 1, wristR: [0, -20, -34], poleR: [.7, 1, -.3], handL: [96, 234, 50] });
pose('sit_drowse', 'sitting', { root: [25, -4, -2], waist: [-2, 20, -3], head: [2, 26, -11], eyeL: .06, eyeR: .06, sad: .5, shL: [3, 5, 4], shR: [-3, 5, 4], handL: [112, 240, 46], handR: [208, 240, 46] });

// ---------------- recline and lie ----------------
pose('lean_start', 'sitting', { // weight goes to the hand behind
  pos: [2, 47, -46], root: [38, -20, -4], waist: [8, 2, -4], head: [-10, 6, 0], lookX: -4,
  handL: [78, 310, -62], handLw: 1, openL: 1, poleL: [-1, -.2, -1], handR: [218, 232, 50],
});
pose('lean_back', 'sitting', { // down on the elbow
  pos: [12, 41, -40], root: [52, -42, -16], waist: [-4, 8, -4], head: [-40, 16, 2],
  handL: [64, 308, -30], handLw: 1, openL: 1, poleL: [-1, 0, -1], handR: [214, 226, 48],
  footL: [190, 308, 34], footR: [226, 311, -4], ankL: [40, -66, 0], ankR: [58, -40, 0], katPos: [-6, 0, 8], kat: [0, 0, -8],
});
pose('recline', 'lean_back', {
  pos: [24, 38, -30], root: [52, -62, -38], waist: [-4, 12, 0], head: [-40, 18, 6], handLw: .4, poleL: [-1, .2, .8], handL: [74, 262, 26],
  footL: [234, 309, 26], footR: [240, 315, -18], ankL: [66, -40, 0], ankR: [76, -8, 0], katPos: [-20, 4, 20], kat: [0, 0, -14],
});
pose('lying', REST, { // on the back, propped by the pack, turned toward the viewer
  pos: [38, 36, -14], root: [-14, -64, -77], waist: [-4, 8, 0], head: [-38, 12, 4], headPos: [0, 0, 10], shL: [2, 2, 8],
  handL: [134, 232, 40], poleL: [-1, .4, .3], handR: [208, 232, 38], poleR: [1, .4, .3],
  footL: [262, 308, 26], ankL: [78, -52, 0], footR: [246, 316, -28], ankR: [84, 0, 0],
  katPos: [-34, 6, 26], kat: [0, 0, -17],
});
pose('lying_breathe', 'lying', { waist: [-4, 4, 0], handL: [134, 231, 44], handR: [208, 231, 42] });
pose('lying_sleep', 'lying', {
  waist: [-6, 10, -3], head: [-46, 17, 12], eyeL: .06, eyeR: .06, sad: .4, handR: [214, 236, 36], openL: .5,
  footR: [249, 316, -24], shL: [3, 4, 9], shR: [-2, 3, 2],
});
pose('sleep_breathe', 'lying_sleep', { waist: [-6, 5, -3], head: [-46, 20, 11], handL: [134, 230, 47], handR: [214, 234, 43], shL: [2, 1, 10], shR: [-1, 0, 3] });
pose('wake', 'lying_sleep', { head: [-32, 24, 0], eyeL: .5, eyeR: .3, sad: 0, handR: [226, 176, 60], openR: .4, poleR: [1, .6, .2] });
pose('sleeping', 'idle', { pos: [0, 6, 0], waist: [-4, 10, -2], head: [-5, 22, -9], eyeL: .06, eyeR: .06, sad: .5, shL: [3, 5, 3], shR: [-3, 5, 3], handL: [86, 256, 12], handR: [234, 255, 12] });

// ---------------- clip helpers ----------------
export const CLIPS = {};
const clip = (name, loop, keys, o = {}) => {
  const K = keys.map(([t, p, e]) => ({ t, p: compile(typeof p === 'string' ? P[p] : p), e, name: typeof p === 'string' ? p : null }));
  CLIPS[name] = { name, loop, dur: K[K.length - 1].t, keys: K, group: o.group, about: o.about, next: o.next, from: o.from, post: o.post,
    lag: loop ? (o.lag || {}) : (o.lag || { head: 45, headPos: 45, wristL: 50, wristR: 50, handL: 25, handR: 25, openL: 40, openR: 40 }) };
};
const blinkAt = (c, t, times, len = 170) => { for (const b of times) { const u = (t - b) / len; if (u > 0 && u < 1) { const k = u < .35 ? 1 - u / .35 : (u - .35) / .65, e = Math.max(.05, k); c.eyeL[0] *= e; c.eyeR[0] *= e; } } };
const breathe = (c, t, per, amp = 1) => {
  const b = (1 - Math.cos(t / per * 2 * Math.PI)) / 2 * amp, b2 = (1 - Math.cos((t / per) * 2 * Math.PI)) / 2;
  c.shL[1] -= 2.6 * b; c.shR[1] -= 2.6 * b; c.shL[0] -= .8 * b; c.shR[0] += .8 * b; c.pos[1] -= 1 * b; c.headPos[1] -= 1.6 * b * (b2 * .4 + .6);
  if (!c.handLw[0]) { c.handL[1] -= 1.4 * b; c.handL[0] -= 1.2 * b; } if (!c.handRw[0]) { c.handR[1] -= 1.4 * b; c.handR[0] += 1.2 * b; }
};
const wob = (t, per, ph = 0) => Math.sin((t / per + ph) * 2 * Math.PI);

// ---------------- standing clips ----------------
const S = 'standing', T = 'seated', Y = 'lying';
clip('idle_breath', true, [
  [0, 'idle'],
  [1300, v('idle', { pos: [4, 3.5, 0], root: [13, 0, 2.4], waist: [-3, 1, -4], head: [-8, 1, 3] })],
  [2300, v('idle', { pos: [3, 3.5, 0], root: [16, 0, 1.6], waist: [2, 1, -3], head: [16, -1, -2], lookX: 6 }) ],
  [3000, v('idle', { pos: [1, 3, 0], root: [16, 0, 1.2], waist: [2, 1, -2.4], head: [15, 0, -2], lookX: 6 })],
  [3700, v('idle', { pos: [-2, 3, 0], head: [-10, 2, 1] })],
  [4800, 'idle']], { group: S, about: 'Breathing, a weight shift and a glance aside', post: (c, t) => { breathe(c, t, 2400); blinkAt(c, t, [1900, 3150]); } });
clip('blink', false, [[0, 'idle'], [90, 'blink'], [130, 'blink'], [260, 'idle']], { group: S, lag: {}, about: 'Single blink with a small dip' });
clip('wave', false, [
  [0, 'idle'], [170, 'wave_ready'], [430, 'wave_up'], [600, 'wave_out'], [780, 'wave_in'], [960, 'wave_out'], [1140, 'wave_in'], [1320, 'wave_out'], [1480, 'wave_up'],
  [1720, v('idle', { pos: [1, 5, 0], handR: [246, 232, 28], openR: .3, head: [-7, 4, 1], happy: .4 })], [1980, 'idle']], { group: S, about: 'Dips, throws the arm up and waves from the wrist' });
clip('stretch', false, [
  [0, 'idle'], [320, v('crouch_start', { pos: [0, 13, -4], head: [0, 16, 0], squash: .96, eyeL: .4, eyeR: .4, handL: [88, 250, 24], handR: [232, 250, 24] })],
  [900, 'stretch', 'hold'], [1500, v('stretch', { pos: [3, -8, 0], root: [6, -6, 5], waist: [-3, -13, 7], head: [-3, -18, 5], squash: 1.055 })],
  [1850, v('stretch', { pos: [-2, -7, 0], root: [6, -5, -3], waist: [-3, -11, -5], head: [-3, -15, -3] })],
  [2160, v('idle', { pos: [0, 12, 0], waist: [-4, 11, 0], head: [-6, 12, 0], squash: .95, handL: [78, 238, 20], handR: [242, 238, 20], shL: [0, 5, 0], shR: [0, 5, 0], eyeL: .4, eyeR: .4 })],
  [2400, v('idle', { pos: [0, 1, 0], waist: [-4, -2, -2], head: [-7, -3, 1], squash: 1.015 })], [2700, 'idle']], { group: S, about: 'Winds down, reaches up on tiptoe, leans both ways, drops' });
const state = (n, pose, loopKeys, inMs, outMs, base, gp, about, o = {}) => {
  clip(n + '_in', false, [[0, base], [inMs * .28, v(base, o.wind || { pos: [P[base].pos[0], P[base].pos[1] + 5, P[base].pos[2]], head: [P[base].head[0], P[base].head[1] + 6, 0], eyeL: .3, eyeR: .3 })], ...(o.over ? [[inMs * .7, v(pose, o.over)]] : []), [inMs, pose]], { group: gp, about: 'Into ' + about, next: n });
  clip(n, true, loopKeys, { group: gp, about, post: o.post, lag: o.lag, from: n + '_in' });
  clip(n + '_out', false, [[0, pose], [outMs * .55, v(base, { ...(o.back || {}), pos: [P[base].pos[0], P[base].pos[1] + 4, P[base].pos[2]], head: [P[base].head[0], P[base].head[1] + 5, P[base].head[2]] })], [outMs, base]], { group: gp, about: 'Back from ' + about });
};
state('listen', 'listening', [
  [0, 'listening'], [900, v('listening', { head: [-15, 7, 11], pos: [6, 6, 12] })], [1200, v('listening', { head: [-16, 1, 14] })], [2100, v('listening', { head: [-13, 3, 16], pos: [7, 5, 11], lookX: 4 })], [3200, 'listening']],
520, 420, 'idle', S, 'leaning in, hand to the ear, small nods', { over: { pos: [8, 6, 14], head: [-17, 4, 16] }, post: (c, t) => { breathe(c, t, 3200, .7); blinkAt(c, t, [1500]); } });
state('think', 'thinking', [
  [0, 'thinking'], [1000, v('thinking', { head: [13, -11, -10], lookX: 7, lookY: -5, pos: [-5, 4, -4] })], [1350, v('thinking', { head: [4, -3, -4], lookX: -5, lookY: -3 })], [2500, v('thinking', { head: [0, 0, -2], lookX: -6, lookY: 1, eyeL: .6, eyeR: .7, waist: [0, 4, -2] })], [3000, v('thinking', { head: [8, -8, -8], lookX: 5 })], [3600, 'thinking']],
560, 420, 'idle', S, 'one arm folded, finger tapping the chin, eyes searching', { post: (c, t) => {
  breathe(c, t, 3600, .5); blinkAt(c, t, [1180, 2720]);
  for (const b of [500, 760, 1900, 2160]) { const u = (t - b) / 220; if (u > 0 && u < 1) { const k = Math.sin(u * Math.PI); c.handR[2] += 7 * k; c.handR[1] += 4 * k; } } } });
state('speak', 'speaking', [
  [0, 'speaking'], [260, v('speaking', { head: [-4, 7, -3], handL: [60, 220, 46], pos: [2, 5, 5] })], [560, v('speaking', { head: [-2, -2, -5], handL: [52, 206, 42], handR: [242, 228, 42] })],
  [900, v('speak_b', { head: [-8, 7, 3], pos: [-2, 5, 5], handR: [258, 210, 46] })], [1200, 'speak_b'], [1500, v('speak_b', { head: [-6, 9, 4], handR: [266, 210, 44], pos: [-3, 4, 6] })], [1760, v('speak_b', { head: [-5, 0, 6], handR: [268, 196, 40] })],
  [2150, v('speaking', { head: [0, 5, 0], root: [12, 2, 0], handL: [66, 206, 54], handR: [254, 206, 54], openR: 1, wristR: [0, -20, -30], pos: [0, 5, 8] })], [2500, v('speaking', { head: [0, -3, 0], root: [11, 0, 0], handL: [54, 206, 46], handR: [266, 206, 46], openR: 1, wristR: [0, -20, -36] })], [3000, 'speaking']],
420, 400, 'idle', S, 'open-handed gestures that trade sides, with nods', { post: (c, t) => blinkAt(c, t, [820, 2300]) });
clip('point', false, [
  [0, 'idle'], [260, 'point_wind'], [490, v('pointing', { pos: [14, 5, 6], root: [30, 2, 6], handR: [300, 160, 36], head: [10, 0, -5] })], [660, v('pointing', { pos: [8, 2.5, 4] })], [820, 'pointing', 'hold'],
  [1040, v('pointing', { head: [-20, 0, 3], lookX: -3 })], [1420, v('pointing', { head: [-20, 4, 4], lookX: -3 })], [1660, v('idle', { pos: [2, 6, 0], handR: [246, 226, 32], head: [-8, 5, 1] })], [1920, 'idle']], { group: S, about: 'Winds up, snaps to the target, checks back with you', lag: { head: 0, wristR: 30, handL: 60 } });
const spin = (yaw, y, o = {}) => v('idle', { pos: [0, y, 0], root: [yaw, 0, 0], waist: [0, -2, 0], head: [6, 2, 0], happy: 1, kneeL: [-.3, 0, 1], kneeR: [.3, 0, 1], handL: [92, 214, 46], handR: [228, 214, 46], poleL: [-1, .4, 0], poleR: [1, .4, 0], ...airFeet(yaw, 0, 316 + y - 17, 22, 2, 14), ...o });
clip('success', false, [
  [0, 'idle'], [240, v('crouch', { pos: [0, 22, -4], root: [2, 12, 0], waist: [-14, 14, 0], head: [6, -10, 0], squash: .93, handL: [70, 236, -6], handR: [246, 236, 0], openL: 0, openR: 0 })],
  [370, spin(30, -4, { squash: 1.0, ...airFeet(30, 0, 303, 24, 0, 30) })], [450, spin(120, -9)], [530, spin(210, -12)], [610, spin(300, -9)], [690, spin(366, -3, { ...airFeet(366, 0, 306, 32, 0, 12) })],
  [780, v('success', { pos: [0, 19, 4], root: [366, 9, 0], waist: [-4, 12, 0], head: [-4, 6, 0], squash: .93, handR: [246, 214, 44], handL: [84, 226, 44], ankL: [2, 0, 0], ankR: [392, 0, 0] })],
  [970, v('success', { pos: [0, -5, 6], root: [366, -4, 3], squash: 1.04, ankR: [392, 0, 0], footL: [122, 314, 12], footR: [198, 314, 0] })], [1120, v('success', { pos: [0, 1, 6], root: [366, -3, 2], ankR: [392, 0, 0] })], [1250, v('success', { root: [366, -3, 2], ankR: [392, 0, 0], pos: [0, -2, 6], handR: [287, 131, 42] })],
  [1380, v('success', { root: [366, -3, 2], ankR: [392, 0, 0], handR: [286, 146, 42] })], [1510, v('success', { root: [366, -3, 2], ankR: [392, 0, 0], pos: [0, -2, 6], handR: [287, 131, 42] })], [1760, v('success', { root: [366, -3, 2], ankR: [392, 0, 0] })],
  [2000, v('idle', { pos: [0, 6, 0], root: [374, 1, 1], head: [-7, 5, 1], happy: .5, handR: [246, 230, 28], ankR: [392, 0, 0], footL: [125, 316, 10], footR: [195, 316, -4] })], [2250, v('idle', { root: [375, 0, 1.2], ankR: [392, 0, 0] })]],
{ group: S, about: 'Loads, spins in the air, lands and pumps a fist', lag: { head: 30 } });
clip('error', false, [
  [0, 'idle'], [150, 'error_recoil'], [330, v('error_recoil', { pos: [-5, 6, -14], head: [-8, -4, -5] })], [560, v('error', { head: [20, 5, 2], pos: [0, 6, -4], eyeL: .7, eyeR: .7, sad: .6 })], [740, v('error', { head: [-26, 6, 2], pos: [0, 7, -3], eyeL: .7, eyeR: .7, sad: .8 })], [920, v('error', { head: [17, 8, 3], eyeL: .7, eyeR: .7 })], [1090, v('error', { head: [-14, 9, 3] })],
  [1350, 'error'], [1900, v('error', { pos: [0, 10, 0], head: [-3, 15, 5], shL: [5, 8.5, 6], shR: [-5, 8.5, 6] })], [2150, v('idle', { pos: [0, 5, 0], waist: [-4, 3, -2], head: [-7, -5, 1], eyeL: .3, eyeR: .3, sad: .3 })], [2450, 'idle']], { group: S, about: 'Jolts back, shakes its head, deflates, recovers', lag: { handL: 40, handR: 40 } });
clip('shrug', false, [
  [0, 'idle'], [180, v('crouch_start', { pos: [0, 8, 0], root: [12, 4, 0], waist: [-4, 7, 0], head: [-6, 7, 3], handL: [92, 236, 36], handR: [230, 236, 36], shL: [0, 4, 0], shR: [0, 4, 0] })], [430, v('shrug', { shL: [3, -12, 2], shR: [-3, -12, 2], pos: [0, -1, 2] })], [600, 'shrug'], [1050, v('shrug', { head: [-2, 4, 10], handL: [46, 208, 34], handR: [274, 208, 34] })], [1300, v('idle', { pos: [0, 7, 0], shL: [0, 3, 0], shR: [0, 3, 0], head: [-7, 4, 1] })], [1560, 'idle']], { group: S, about: 'Shoulders to the ears, palms out, head tips' });

// ---------------- seated clips ----------------
clip('sit_down', false, [
  [0, 'idle'], [200, v('idle', { pos: [0, 0, 1], root: [18, -2, 0], head: [22, 14, 2], lookY: 3, lookX: 3, squash: 1.012 })], [430, 'crouch_start'], [640, 'crouch'], [820, 'sit_lower'], [920, 'sit_impact'],
  [1080, v('sitting', { pos: [-2, 47, -46], waist: [-4, 5, 0], head: [-14, -6, 1], squash: 1.02 })], [1220, v('sitting', { waist: [-4, 11, 0], head: [-14, 2, 1], squash: .99 })], [1400, 'sitting']], { group: T, about: 'Checks behind, reaches forward for balance, drops and bounces', lag: { head: 30, handL: 20, handR: 20 } });
clip('stand_up', false, [
  [0, 'sitting'], [240, v('sitting', { root: [25, -16, 0], waist: [-4, 0, 0], head: [-14, 2, 0], handL: [86, 236, 30], handR: [236, 236, 30] })],
  [470, v('crouch', { pos: [-1, 48, -40], root: [23, 14, 0], waist: [0, 22, 0], head: [-4, -20, 0], kneeL: [-.4, -.7, .8], kneeR: [.4, -.7, .8], footL: [132, 316, 14], footR: [198, 316, -4], ankL: [6, -6, 0], ankR: [34, -6, 0] })],
  [660, v('crouch', { pos: [0, 28, -20] })], [860, v('idle', { pos: [0, -1, 2], root: [15, -2, 1], waist: [-4, -4, -2], head: [-7, 5, 1], squash: 1.03, handL: [74, 240, 16], handR: [246, 238, 18] })],
  [1010, v('idle', { pos: [0, 5.5, 0], squash: .985, head: [-7, 3, 1] })], [1200, 'idle']], { group: T, about: 'Rocks back, swings weight over the feet, pushes up', lag: { head: 30 } });
clip('sit_idle', true, [[0, 'sitting'], [1300, v('sitting', { head: [-10, 0, 3], waist: [-3, 9, 1], ankL: [20, -84, -6] })], [2300, v('sitting', { head: [-28, -3, -3], lookX: -5, waist: [-8, 9, -1], ankL: [6, -78, -6] })], [3000, v('sitting', { head: [-27, -2, -3], lookX: -5, waist: [-8, 9, -1] })], [4000, 'sitting']], { group: T, about: 'Breathing, a toe tapping, a look around', post: (c, t) => { breathe(c, t, 2000); blinkAt(c, t, [1850, 3150]); } });
clip('sit_speak', true, [
  [0, 'sitting'], [260, v('sit_talk', { head: [-11, 6, -4] })], [600, 'sit_talk'], [900, v('sit_talk', { head: [-10, 6, -4], handL: [60, 220, 46] })], [1300, 'sit_talk_b'], [1560, v('sit_talk_b', { head: [-18, 8, 4], handR: [262, 212, 46] })], [1860, v('sit_talk_b', { head: [-16, 0, 6] })], [2400, 'sitting']], { group: T, about: 'Seated gestures that trade hands', post: (c, t) => blinkAt(c, t, [1050]) });
state('sit_listen', 'sit_listen', [[0, 'sit_listen'], [900, v('sit_listen', { head: [-19, 3, 11] })], [1200, v('sit_listen', { head: [-20, -4, 14] })], [2100, v('sit_listen', { head: [-16, -2, 16], waist: [-9, 16, 4] })], [3200, 'sit_listen']], 480, 420, 'sitting', T, 'seated, hand to the ear', { post: (c, t) => { breathe(c, t, 3200, .7); blinkAt(c, t, [1500]); } });
clip('doze', false, [
  [0, 'sitting'], [700, v('sitting', { waist: [-3, 14, -2], head: [-6, 16, -6], eyeL: .3, eyeR: .25, sad: .4 })], [1050, v('sit_drowse', { head: [2, 30, -10] })], [1200, v('sitting', { waist: [-4, 5, 0], head: [-12, -8, 3], eyeL: 1.1, eyeR: .8, shL: [0, -4, 0], shR: [0, -4, 0] })],
  [1500, v('sitting', { head: [-12, 2, 2], eyeL: .6, eyeR: .5 })], [2100, v('sit_drowse', { waist: [-2, 16, -3], head: [0, 18, -8], eyeL: .2, eyeR: .15 })], [2700, 'sit_drowse']], { group: T, about: 'Nods off, catches itself, loses the fight', next: 'doze_loop', lag: { handL: 30, handR: 30 } });
clip('doze_loop', true, [[0, 'sit_drowse'], [1500, v('sit_drowse', { waist: [-2, 16, -3], head: [1, 22, -12], shL: [2, 1, 4], shR: [-2, 1, 4] })], [2200, v('sit_drowse', { waist: [-2, 19, -3], head: [2, 27, -10] })], [3200, 'sit_drowse']], { group: T, about: 'Slumped, breathing slowly' });
clip('doze_wake', false, [[0, 'sit_drowse'], [150, v('sit_drowse', { head: [2, 30, -10] })], [310, v('sitting', { pos: [-2, 46, -46], waist: [-4, 0, 0], head: [-12, -10, 4], eyeL: 1.3, eyeR: 1.3, shL: [0, -7, 0], shR: [0, -7, 0], handL: [90, 224, 48], handR: [232, 224, 48], openL: .7, openR: .7, squash: 1.02 })], [520, v('sitting', { head: [16, 0, 0], eyeL: 1.15, eyeR: 1.15 })], [720, v('sitting', { head: [-34, 0, 0], eyeL: 1.1, eyeR: 1.1 })], [1050, 'sitting']], { group: T, about: 'Startles awake and looks around' });

// ---------------- lying clips ----------------
clip('lie_down', false, [[0, 'sitting'], [320, 'lean_start'], [420, v('lean_start', { pos: [3, 46, -46], root: [40, -23, -5] })], [760, 'lean_back'], [1060, 'recline'], [1300, v('lying', { waist: [-4, 13, 0], head: [-32, 18, 4] })], [1430, v('lying', { waist: [-4, 6, 0], head: [-40, 10, 5] })], [1650, 'lying']], { group: Y, about: 'Plants a hand behind, lowers onto the elbow, settles', lag: { head: 30 } });
clip('lying_idle', true, [[0, 'lying'], [1700, v('lying', { head: [-28, 14, 2], lookX: 4 })], [2600, v('lying', { head: [-29, 14, 2], lookX: 3 })], [3600, 'lying']], { group: Y, about: 'Resting awake, eyes open', post: (c, t) => { breathe(c, t, 3600, .8); blinkAt(c, t, [1000, 2700]); } });
clip('fall_asleep', false, [[0, 'lying'], [500, v('lying', { eyeL: .25, eyeR: .2, head: [-36, 14, 5], sad: .2 })], [800, v('lying', { eyeL: .7, eyeR: .55, head: [-39, 13, 6] })], [1400, v('lying_sleep', { eyeL: .12, eyeR: .1, waist: [-5, 4, -2], head: [-42, 11, 8], shL: [2, -2, 9], shR: [0, -3, 2] })], [2100, 'lying_sleep']], { group: Y, about: 'Eyelids fight, one deep breath, head rolls', next: 'sleep_breath' });
clip('sleep_breath', true, [[0, 'lying_sleep'], [1500, 'sleep_breathe'], [1900, v('sleep_breathe', { waist: [-6, 5.4, -3] })], [3600, 'lying_sleep']], { group: Y, about: 'Slow sleep breathing, chest and hands rise' });
clip('wake_up', false, [[0, 'lying_sleep'], [300, v('lying_sleep', { eyeL: .25, eyeR: .12, head: [-42, 18, 9] })], [420, v('lying_sleep', { head: [-42, 18, 9] })], [760, 'wake'], [980, v('wake', { handR: [222, 176, 62], eyeL: .15, eyeR: .1 })], [1200, v('wake', { eyeL: 1.1, eyeR: 1, head: [-34, 14, 4], handR: [220, 200, 56] })], [1550, 'lying']], { group: Y, about: 'Flickers, rubs the visor, focuses' });
clip('get_up', false, [[0, 'lying'], [260, v('lying', { waist: [-4, 18, 0], head: [-22, 20, 2], eyeL: .7, eyeR: .7 })], [560, 'recline'], [840, 'lean_back'], [1120, 'lean_start'], [1360, v('sitting', { root: [23, 2, 0], waist: [-4, 14, 0], head: [-14, 4, 0] })], [1620, 'sitting']], { group: Y, about: 'Curls up, pushes off the elbow, rocks to sitting', lag: { head: 20 } });

export const POSES = P;

// ---------------- state graph: which state each clip starts and ends in ----------------
export const STATES = { stand: 'idle_breath', listen: 'listen', think: 'think', speak: 'speak', sit: 'sit_idle', sit_listen: 'sit_listen', drowse: 'doze_loop', lie: 'lying_idle', sleep: 'sleep_breath' };
const LINK = { sit_down: 'stand sit', stand_up: 'sit stand', doze: 'sit drowse', doze_wake: 'drowse sit', lie_down: 'sit lie', get_up: 'lie sit', fall_asleep: 'lie sleep', wake_up: 'sleep lie', sit_speak: 'sit sit' };
for (const s of ['listen', 'think', 'speak']) { LINK[s + '_in'] = 'stand ' + s; LINK[s + '_out'] = s + ' stand'; }
LINK.sit_listen_in = 'sit sit_listen'; LINK.sit_listen_out = 'sit_listen sit';
for (const n in CLIPS) {
  const own = Object.keys(STATES).find(s => STATES[s] === n);
  const [a, b] = (LINK[n] || (own ? own + ' ' + own : 'stand stand')).split(' ');
  CLIPS[n].from = a; CLIPS[n].to = b;
}
