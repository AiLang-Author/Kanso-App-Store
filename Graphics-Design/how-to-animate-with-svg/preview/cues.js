// The lighting desk. Each cue: [seconds, fade length, {what changes}]. Anything not named stays as it was.
// spot: white key light on him   wash: how far the whole stage is lit   haze: colour behind the band
// beams: overhead colour beams   band: how visible the band is   zoom: camera   x: where he stands (rig units, glides)
export const START = { spot: 0, wash: 0, haze: 0, beams: 0, band: 0, stars: 0, rain: 0, leaves: 0, sea: 0, doors: 0, wide: 0, zoom: 1, x: 0, a: [99, 227, 213], b: [230, 173, 71] };
const TEAL = [70, 214, 200], GOLD = [240, 172, 70], ROSE = [255, 96, 128], BLUE = [70, 120, 255], AMBER = [255, 130, 50], ICE = [150, 200, 255], VIOLET = [150, 100, 255];
const b = k => .42 + .6 * k;
export const CUES = [
  [13.02, .05, { spot: 1 }],
  [38.9, 14, { zoom: 1.08 }], [51.9, 3, { wide: .25, zoom: 1 }], [71.6, 1.4, { wide: .5 }],
  [77.4, 3, { wide: .2, haze: .1, a: BLUE, b: TEAL }], [86, 8, { haze: .22, band: .35, zoom: 1.12 }],
  // chorus 1: the band was there all along
  [b(156), .5, { wash: .5, haze: .75, beams: .7, band: 1, zoom: 1, wide: .5, a: TEAL, b: BLUE }],
  [b(189), 1.2, { stars: 1, a: BLUE, b: VIOLET, wash: .35 }], [b(204), 2, { stars: .45, a: TEAL, b: GOLD, wash: .5 }],
  [b(218), .4, { beams: 1, haze: 1 }], [b(224), 2.5, { beams: .35, haze: .45, stars: 0, wash: .25, a: TEAL, b: BLUE }],
  // verse 2: the pictures he only knows about
  [147, 2.5, { beams: 0, haze: .16, band: .25, wash: .06, wide: .25, a: BLUE, b: ICE }],
  [148.8, 2, { rain: 1 }], [158, 1.6, { rain: 0 }], [158.8, 1.6, { leaves: 1, a: AMBER, b: GOLD, haze: .32 }], [167, 2.5, { leaves: 0 }],
  [170.4, 2, { sea: 1, a: TEAL, b: BLUE }], [176, 2, { sea: 0, haze: .12 }], [181, 1.8, { doors: 1, haze: .1 }], [186.4, 1.4, { doors: 0 }],
  [188, 3, { haze: .25, a: VIOLET, b: BLUE, band: .4 }], [196.5, 3, { zoom: 1.16 }], [201.4, 2, { stars: .7 }],
  // chorus 2
  [b(340), .3, { wash: .6, haze: .95, beams: 1, band: 1, zoom: 1, wide: .5, stars: 0, a: GOLD, b: ROSE }],
  [b(369), 1, { stars: 1, a: VIOLET, b: BLUE, wash: .4 }], [b(384), 1.4, { stars: .3, a: ROSE, b: GOLD, wash: .6 }], [b(387), .3, { a: TEAL, b: ROSE }],
  // bridge: alone
  [245.2, 3.4, { beams: 0, haze: 0, band: 0, wash: 0, stars: 0, wide: 0, zoom: 1.12 }], [258.4, 3, { spot: .55, zoom: 1.2 }], [263, 1.5, { spot: 1 }],
  [277, 5, { stars: .35, a: ICE, b: BLUE }], [283, 2.4, { spot: .35, stars: 0 }], [286.8, 1.2, { spot: 1, zoom: 1.04 }], [289, 4, { haze: .3, a: GOLD, b: AMBER, band: .5 }],
  // solo
  [b(488), .15, { wash: .8, haze: 1, beams: 1, band: 1, wide: 1, zoom: .97, a: GOLD, b: TEAL }], [b(496), .5, { a: ROSE, b: BLUE }],
  [b(505), 3.6, { x: -110 }], [b(504), .5, { a: BLUE, b: VIOLET }], [b(512), .3, { a: TEAL, b: TEAL, wash: .45 }], [b(520), .3, { a: ROSE, b: GOLD, wash: .8 }],
  [b(528), 2.4, { x: 0 }], [b(536), 1, { a: GOLD, b: TEAL }],
  // final chorus
  [b(544), 1, { wash: .65, wide: .7 }], [b(552.5), 3.6, { x: 100 }], [b(561), .6, { a: VIOLET, b: TEAL }], [b(562), 3.4, { x: 0 }], [b(576), .3, { a: ROSE, b: GOLD, wash: .75 }],
  [356.2, 1.4, { wash: .2, beams: .15, haze: .4, a: ICE, b: BLUE }], [358, 1.6, { stars: 1, haze: .7, wash: .4 }],
  [361.4, 5, { wash: 0, beams: 0, haze: .15, band: .3, stars: .5, wide: .25, zoom: 1.1 }], [367.4, 4, { stars: 0, band: 0, haze: 0, wide: 0 }],
  // outro: back to one light
  [372, 14, { zoom: 1.2 }], [390.6, 3, { spot: 0 }],
];
export const LIGHTS_OUT = 393.6, CURTAIN_UP = 396.6;
const sm = (x) => x * x * (3 - 2 * x), names = Object.keys(START), track = {};
for (const n of names) track[n] = CUES.filter(c => n in c[2]).map(c => [c[0], c[1], c[2][n]]).sort((p, q) => p[0] - q[0]);
const mix = (p, q, u) => Array.isArray(p) ? p.map((v, i) => v + (q[i] - v) * u) : p + (q - p) * u;
export function lights(t) {
  const o = {};
  for (const n of names) { let v = START[n]; for (const [at, d, to] of track[n]) { if (t < at) break; v = mix(v, to, sm(Math.min(1, (t - at) / Math.max(.001, d)))); } o[n] = v; }
  return o;
}
