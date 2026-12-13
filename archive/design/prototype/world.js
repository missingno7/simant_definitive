// Cameras: live views of the world at integer art scale, with interface-scale marks on top.
"use strict";

// ---------------- scenes: honest compositions on top of a captured state ----------------
// A scene may erase cells of the actor layer and draw original sprites in other cells,
// add marks (balloons, verbs, pointers) and say where the yellow ant is.
const SCENE = { patches: {}, marks: {}, pic: null, lesson: null, verb: null };
const patch = plane => SCENE.patches[plane] || (SCENE.patches[plane] = { erase: [], add: [] });
const mark = (plane, m) => (SCENE.marks[plane] || (SCENE.marks[plane] = [])).push(m);
function moveYellow(x, y, row, dir) {
  patch(D.me.plane).erase.push([P.x, P.y]);          // out of the captured place
  D.me = { plane: "surface", x, y };
  patch("surface").add.push({ path: spritePath("surface", "yellow", row, dir), x, y });
}
function takeBlackSurfaceAnts(n) {                   // move ants the state already has; the census stays true
  const got = [];
  for (const a of ST.ants.surface) {
    if (!a || a.colony !== "black" || a.caste > 9 || got.length >= n) continue;
    patch("surface").erase.push([a.x, a.y]); got.push(a);
  }
  return got;
}
function followers(spots, n) {                       // the count shown is the number of sprites drawn
  const ants = takeBlackSurfaceAnts(n);
  ants.forEach((a, i) => {
    const [x, y, d] = spots[i];
    patch("surface").add.push({ path: spritePath("surface", "black", a.caste, d), x, y });
    mark("surface", { type: "tick", x, y });
  });
  D.followers = ants.length;
}
// The pointer menu: what a click on the thing under the pointer does (first row), and what else
// can be done with it or with what the ant carries, each with its key.
// name: what the thing under the pointer is called, shown as the menu's header.
const verb = (plane, x, y, rows, side, name) => { SCENE.verb = rows; mark(plane, { type: "verb", x, y, rows, side, name }); };
// A seeded generator, so a staged crowd is the same in every screenshot.
const seeded = s => () => (s = (s * 1664525 + 1013904223) >>> 0) / 4294967296;
const SCENES = {
  forage() {
    // carrying food home along the colony's own nest scent, recruits behind
    moveYellow(30, 25, ROW.workerFood, "SW"); D.carry = "Food";
    followers([[32, 25, "W"], [31, 23, "SW"], [33, 23, "SW"], [34, 24, "W"], [34, 26, "W"], [35, 22, "SW"], [36, 24, "W"], [36, 26, "NW"], [35, 25, "W"], [37, 22, "SW"]], 10);
    SCENE.fixed = { x: 27, y: 28 };   // the camera a little ahead of the ant, toward the nest
  },
  log() {
    moveYellow(57, 13, ROW.worker, "E");
    followers([[55, 12, "E"], [55, 14, "E"], [54, 13, "E"], [53, 12, "E"], [53, 14, "NE"]], 5);
    verb("surface", 58, 13, [["Pick it up", "lmb"], ["Eat it", "E"]], "", "Food");
  },
  // Staged from the kit's sprites on the captured surface: about 200 ants of both colours fighting
  // over the black nest, 20 recruits, the nest scent shown. The census figures are set to match.
  busy() {
    const h = D.holes.black, R = seeded(7), T = ST.world.terrain.surface, used = new Set();
    for (const a of ST.ants.surface) if (a) patch("surface").erase.push([a.x, a.y]);
    const free = (x, y) => x > 1 && y > 1 && x < 126 && y < 62 && T[x][y] < 32 && !used.has(x + "," + y) && Math.hypot(x - h.x, y - h.y) > 1.5;
    const put = (x, y, path) => { used.add(x + "," + y); patch("surface").add.push({ path, x, y }); };
    const near = (cx, cy, sx, sy) => { for (let i = 0; i < 60; i++) { const x = Math.round(cx + (R() + R() + R() - 1.5) * sx), y = Math.round(cy + (R() + R() + R() - 1.5) * sy); if (free(x, y)) return [x, y]; } return null; };
    const me = [h.x + 9, h.y - 2]; used.add(me.join());
    patch(D.me.plane).erase.push([P.x, P.y]); D.me = { plane: "surface", x: me[0], y: me[1] };
    let fol = 0, black = 0, red = 0, fights = 0;
    const spots = [[-1, -1], [-1, 1], [-2, 0], [-2, -2], [-2, 2], [-3, -1], [-3, 1], [-4, 0], [-4, -2], [-4, 2], [-5, -1], [-5, 1], [-6, 0], [-1, -3], [-1, 3], [-3, -3], [-3, 3], [-6, -2], [-6, 2], [-7, 0], [-7, -2], [-7, 2], [-8, -1], [-8, 1], [-5, -3], [-5, 3], [-2, -4], [-2, 4], [-4, -4], [-4, 4], [-9, 0], [-9, -2], [-9, 2]];
    for (const [dx, dy] of spots) { const x = me[0] + dx, y = me[1] + dy; if (fol >= 20 || !free(x, y)) continue; put(x, y, spritePath("surface", "black", fol % 3 ? ROW.worker : ROW.soldier, "E")); mark("surface", { type: "tick", x, y }); fol++; black++; }
    D.followers = fol;
    for (let i = 0; i < 34; i++) { const p = near(h.x + 13, h.y - 1, 9, 9); if (!p) continue; put(p[0], p[1], spritePath("surface", i % 2 ? "black" : "red", ROW.fight, i % 8)); fights++; black++; red++; }
    for (let i = 0; i < 78; i++) { const p = near(h.x + 20, h.y - 2, 16, 13); if (!p) continue; put(p[0], p[1], spritePath("surface", "red", i % 3 ? ROW.worker : ROW.soldier, ["W", "SW", "NW", "W", "S"][i % 5])); red++; }
    for (let i = 0; i < 66; i++) { const p = near(h.x + 3, h.y - 1, 13, 12); if (!p) continue; put(p[0], p[1], spritePath("surface", "black", i % 4 === 0 ? ROW.soldier : i % 4 === 1 ? ROW.workerFood : ROW.worker, ["E", "NE", "SE", "E", "N", "W"][i % 6])); black++; }
    put(me[0], me[1], spritePath("surface", "yellow", ROW.worker, "E"));
    SCENE.staged = { black, red, fights };
    BL.population = black + 61; RD.population = red + 38; BL.castes.workers = Math.round(black * 0.62); BL.castes.soldiers = black - BL.castes.workers; RD.castes.workers = Math.round(red * 0.6); RD.castes.soldiers = red - RD.castes.workers;
    const b = C.messages.black_fight_balloons.lines, r = C.messages.red_fight_balloons.lines;
    mark("surface", { type: "balloon", x: me[0] + 6, y: me[1] - 4, text: b[2] });
    mark("surface", { type: "balloon", x: me[0] + 9, y: me[1] + 5, text: r[1], cls: "red left" });
    const t = patch("surface").add.find(a => a.x > me[0] && a.x < me[0] + 4 && Math.abs(a.y - me[1]) < 2 && /-9-16-0(4[89]|5[0-5])\.png/.test(a.path));
    const tx = t ? t.x : me[0] + 2, ty = t ? t.y : me[1];
    if (!t) put(tx, ty, spritePath("surface", "red", ROW.soldier, "W"));
    verb("surface", tx, ty, [["Attack", "lmb"], ["Alarm scent", "A"]], "up", "Red soldier");
  },
  raid() {
    moveYellow(111, 31, ROW.worker, "E");
    followers([[109, 30, "E"], [108, 32, "E"], [107, 30, "E"], [104, 32, "E"], [106, 32, "E"], [108, 28, "SE"], [105, 30, "E"]], 7);
    const fights = [[114, 28, 2], [116, 33, 5], [112, 35, 7]];
    let reds = 0;
    for (const a of ST.ants.surface) { if (a && a.colony === "red" && a.caste < 10 && reds < 4) { patch("surface").erase.push([a.x, a.y]); reds++; } }
    fights.forEach(([x, y, f]) => patch("surface").add.push({ path: spritePath("surface", "black", ROW.fight, f), x, y }));
    patch("surface").add.push({ path: spritePath("surface", "red", ROW.soldier, "W"), x: 114, y: 31 });
    const b = C.messages.black_fight_balloons.lines, r = C.messages.red_fight_balloons.lines;
    mark("surface", { type: "balloon", x: 114, y: 28, text: b[4] });
    mark("surface", { type: "balloon", x: 112, y: 35, text: r[0], cls: "red left" });
    verb("surface", 114, 31, [["Attack", "lmb"], ["Alarm scent", "A"]], "", "Red soldier");
    V.pop = "find";
  },
  // A deep nest, staged: the captured tunnel (rows 1 to 10) is repeated downwards three times, every
  // other copy mirrored, from the kit's own ground picture; brood sprites stand in the new tunnels and
  // the yellow ant is moved into the second chamber. The brood count shown is set to match.
  home() {
    const T = ST.world.terrain.black_nest, sx = 30, w = 9, rows = 10, ops = [];
    [[-1, 10, true], [0, 20, false], [-1, 30, true]].forEach(([dx, dy, flip]) => {
      ops.push({ sx, sy: 1, w, h: rows, dx: sx + dx, dy: 1 + dy, flip });
      const src = []; for (let i = 0; i < w; i++) src.push(T[sx + i].slice(1, 1 + rows));
      for (let i = 0; i < w; i++) for (let j = 0; j < rows; j++) { const v = src[flip ? w - 1 - i : i][j]; if (v !== 46) T[sx + dx + i][1 + dy + j] = v; }
    });
    SCENE.carve = { "black-nest": ops };
    const d = D.dug["black-nest"]; if (d) { d.y1 = 40; d.x0 = Math.min(d.x0, 29); }
    let brood = 0; const R = seeded(3);
    for (let y = 12; y < 41; y++) for (let x = 28; x < 40; x++) if (T[x][y] < 32 && R() < 0.8 && !(x === 33 && y === 19)) { patch("black-nest").add.push({ path: spritePath("nest", "black", ROW.egg, 1 + Math.floor(R() * 7)), x, y }); brood++; }
    SCENE.staged = { brood };
    BL.eggs = 26; BL.larvae = 20; BL.pupae = 14; BL.castes.brood = 60; d && (d.brood = 60);
    patch("black-nest").erase.push([P.x, P.y]);
    D.me = { plane: "black-nest", x: 33, y: 19 };
    patch("black-nest").add.push({ path: spritePath("nest", "yellow", ROW.workerEgg, "W"), x: 33, y: 19 });
    if (D.queen.black) mark("black-nest", { type: "balloon", x: D.queen.black.x, y: D.queen.black.y, text: C.messages.queen_balloons.lines[1], cls: "left" });
    // a larva two tiles west of the yellow ant, under the pointer: the menu names it
    const lx = D.me.x - 2;
    patch("black-nest").add.push({ path: spritePath("nest", "black", ROW.egg, 4), x: lx, y: D.me.y });
    verb("black-nest", lx, D.me.y, D.carry === "Egg" ? [["Walk here", "lmb"], ["Put the egg down", "Space"]] : [["Pick it up", "lmb"]], "left", "Larva");
  },
  danger() {},
  colony() {},
  experiment() {
    const hit = ST.inspection.find(i => i.plane === "surface" && i.name === "Worker" && i.x === 93) || ST.inspection.find(i => i.plane === "surface" && i.name);
    SCENE.fixed = { x: 94, y: 31 };
    ST.game.experiment_tool = 0;                      // one state: the Inspect tool, its pointer on an ant, its card
    if (hit) { mark("surface", { type: "inspect", x: hit.x, y: hit.y, hit }); mark("surface", { type: "cursor", x: hit.x + 0.55, y: hit.y + 0.55 }); }
  },
  tutorial() {
    SCENE.lesson = C.tutorial.find(t => t.step === ST.game.tutorial.lesson) || C.tutorial[0];
    mark("surface", { type: "ring", x: P.x + 7, y: P.y + 1 });
    mark("surface", { type: "cursor", x: P.x + 7.5, y: P.y + 1.5 });
    SCENE.point = "main";
  },
  yard() { SCENE.pic = { placing: true }; },
  house() { SCENE.pic = { select: true }; },
};
if (V.scene && SCENES[V.scene]) SCENES[V.scene]();
patch("surface");

// ---------------- scent: one setting for every camera and the map -----------------------
const LENSES = [
  { key: "black_homing", name: TXT.scent[0], who: "b" },
  { key: "black_trail", name: TXT.scent[1], who: "b" },
  { key: "red_homing", name: TXT.scent[2], who: "r" },
  { key: "red_trail", name: TXT.scent[3], who: "r" },
  { key: "alarm", name: TXT.scent[4] + " scent", who: "" },
];
let LENS = V.lens || null;
// Scent lies on the ground, under whatever stands on it: one flat tint per tile in three strengths
// and a thin line where the field ends. Rocks, plants, food and the nest holes are left as they are.
const SCENT_COLOUR = { black_homing: "#3DB4FF", black_trail: "#EFE7D6", red_homing: "#F2553D", red_trail: "#FF9A5C", alarm: "#D58CFF" };
const SCENT_STEPS = [0.07, 0.15, 0.25, 0.36];
const scentStep = v => v < 3 ? 0 : v < 30 ? 1 : v < 90 ? 2 : v < 170 ? 3 : 4;
function drawScent(canvas, flat) {
  const sc = ST.scents[LENS]; if (!sc) return;
  const g = canvas.getContext("2d", { willReadFrequently: true });
  g.clearRect(0, 0, canvas.width, canvas.height);
  g.fillStyle = SCENT_COLOUR[LENS];
  if (flat) {                                           // the map: one flat cell per sample
    for (let x = 0; x < 64; x++) for (let y = 0; y < 32; y++) { const st = scentStep(sc[x][y]); if (st) { g.globalAlpha = SCENT_STEPS[st - 1] + 0.2; g.fillRect(x, y, 1, 1); } }
    g.globalAlpha = 1; return;
  }
  // canvas is the surface in art pixels (2048 x 1024); the field has one sample per two tiles
  const T = ST.world.terrain.surface, at = (x, y) => sc[clamp(x, 0, 63)][clamp(y, 0, 31)], S = [];
  for (let x = 0; x < 128; x++) { S.push([]); for (let y = 0; y < 64; y++) {
    const fx = (x + 0.5) / 2 - 0.5, fy = (y + 0.5) / 2 - 0.5, x0 = Math.floor(fx), y0 = Math.floor(fy), tx = fx - x0, ty = fy - y0;
    S[x].push(scentStep((at(x0, y0) * (1 - tx) + at(x0 + 1, y0) * tx) * (1 - ty) + (at(x0, y0 + 1) * (1 - tx) + at(x0 + 1, y0 + 1) * tx) * ty));
  } }
  const f = (x, y) => x < 0 || y < 0 || x > 127 || y > 63 ? 0 : S[x][y];
  // small holes inside the field are closed, so the edge line only runs along its outer boundary
  for (let n = 0; n < 3; n++) for (let x = 0; x < 128; x++) for (let y = 0; y < 64; y++)
    if (!S[x][y] && (f(x - 1, y) > 0) + (f(x + 1, y) > 0) + (f(x, y - 1) > 0) + (f(x, y + 1) > 0) >= 3) S[x][y] = 1;
  for (let x = 0; x < 128; x++) for (let y = 0; y < 64; y++) {
    const st = S[x][y]; if (!st) continue;
    g.globalAlpha = SCENT_STEPS[st - 1]; g.fillRect(x * 16, y * 16, 16, 16);   // every tile of the field, whatever stands on it
    g.globalAlpha = 0.7;                                // the edge: dotted, one art pixel
    for (let d = 0; d < 16; d += 4) {
      if (!f(x - 1, y)) g.fillRect(x * 16, y * 16 + d, 1, 2);
      if (!f(x + 1, y)) g.fillRect(x * 16 + 15, y * 16 + d, 1, 2);
      if (!f(x, y - 1)) g.fillRect(x * 16 + d, y * 16, 2, 1);
      if (!f(x, y + 1)) g.fillRect(x * 16 + d, y * 16 + 15, 2, 1);
    }
  }
  g.globalAlpha = 1;
}
// The same dither as a key: faint to strong.
const scentScale = () => `<span class="sscale">${SCENT_STEPS.map(a => `<b style="background:${SCENT_COLOUR[LENS] || "#62B8EA"};opacity:${a + 0.3}"></b>`).join("")}</span>`;
// Black ants get a light keyline, one art pixel wide, so they can be counted on any ground.
function keyline(g, pt) {
  const erased = new Set(pt.erase.map(p => p.join())), cells = [];
  for (const a of ST.ants.surface) if (a && a.colony === "black" && !erased.has(a.x + "," + a.y)) cells.push([a.x, a.y]);
  for (const a of pt.add) if (a.path.includes("-9-15-")) cells.push([a.x, a.y]);
  for (const [cx, cy] of cells) {
    const x0 = cx * 16 - 1, y0 = cy * 16 - 1; if (x0 < 0 || y0 < 0) continue;
    const im = g.getImageData(x0, y0, 18, 18), d = im.data, src = d.slice();
    const op = (x, y) => x >= 0 && y >= 0 && x < 18 && y < 18 && src[(y * 18 + x) * 4 + 3] > 128;
    for (let y = 0; y < 18; y++) for (let x = 0; x < 18; x++) { const i = (y * 18 + x) * 4; if (src[i + 3] <= 128 && (op(x - 1, y) || op(x + 1, y) || op(x, y - 1) || op(x, y + 1))) { d[i] = 239; d[i + 1] = 231; d[i + 2] = 214; d[i + 3] = 120; } }
    g.putImageData(im, x0, y0);
  }
}

// ---------------- tiles ---------------------------------------------------------------
const IMGS = {};
const loadImg = src => IMGS[src] ? Promise.resolve(IMGS[src]) : new Promise(res => { const i = new Image(); i.onload = () => { IMGS[src] = i; res(i); }; i.onerror = () => res(null); i.src = src; });
const patchSources = plane => [ST.images["world-" + plane + "-actors"], ...SCENE.patches[plane].add.map(a => K.url(a.path))];
const preloadScene = () => Promise.all(Object.keys(SCENE.patches).flatMap(patchSources).map(loadImg));
const ALL_TILES = [];
const mouseGlyph = key => key === "lmb"
  ? `<svg class="mouse" viewBox="0 0 14 18"><rect x="1" y="1" width="12" height="16" rx="5" fill="#EFE7D6" stroke="#1b1402" stroke-width="1.5"/><path d="M6.4 1.8H5a3.6 3.6 0 00-3.3 3.6v2h4.7z" fill="#1b1402"/></svg>`
  : `<kbd>${key}</kbd>`;
// What is in a nest, counted from the ants the state lists on that plane.
function nestFacts(src) {
  const d = D.dug[src]; if (!d) return "";
  const col = src === "black-nest" ? BL : RD, q = col.castes.queens, c = src === "black-nest" ? "black" : "red", k = fitK(16, 16, 20, 20);
  const pic = v => `<span class="nf-i" style="background:url('${groundTile(true)}') 0 0/${16 * k / UIS}px">${art(spritePath("nest", c, ROW.egg, v), k)}</span>`;
  return `<span class="nf">${q ? `${q} ${q > 1 ? "queens" : "queen"}` : "no queen"}</span><span class="nf">${pic(2)}<b class="num">${col.eggs}</b> eggs</span><span class="nf">${pic(4)}<b class="num">${col.larvae}</b> larvae</span><span class="nf">${pic(6)}<b class="num">${col.pupae}</b> pupae</span><span class="nf"><b class="num">${d.ants}</b> ${d.ants === 1 ? "ant" : "ants"} inside</span>`;
}

class Tile {
  constructor(src, role, opts = {}) {
    this.src = src; this.role = role; this.opts = opts;
    this.el = el(`<div class="tile ${role}"><div class="vp"><div class="world"></div></div><div class="frame"></div></div>`);
    this.vp = $(".vp", this.el); this.world = $(".world", this.el);
    ALL_TILES.push(this);
  }
  place(r) {
    Object.assign(this.el.style, { left: r.x + "px", top: r.y + "px", width: r.w + "px", height: r.h + "px" });
    this.vw = r.w; this.vh = r.h; this.build();
  }
}

// One tile of undug earth and one of the sky row, cut from the nest's own ground picture: the
// earth is continued with them wherever the view is larger than the nest.
const EARTH = {};
function earthTiles(src) {
  if (EARTH[src]) return Promise.resolve(EARTH[src]);
  return loadImg(ST.images["world-" + src + "-ground"]).then(img => {
    const T = ST.world.terrain[PLANES[src].grid], cut = (x, y) => { const c = document.createElement("canvas"); c.width = c.height = 16; c.getContext("2d").drawImage(img, x * 16, y * 16, 16, 16, 0, 0, 16, 16); return c.toDataURL(); };
    let ex = 2, ey = 60, sx = 1;
    find: for (let y = 62; y > 8; y--) for (let x = 1; x < 63; x++) if ([T[x][y], T[x - 1][y], T[x + 1][y], T[x][y - 1], T[x][y + 1]].every(v => v === 46)) { ex = x; ey = y; break find; }
    const hole = src === "black-nest" ? D.holes.black : D.holes.red;
    while (hole && Math.abs(sx - hole.y) < 3) sx++;
    return EARTH[src] = { earth: cut(ex, ey), sky: cut(sx, 0) };
  });
}

class ArtTile extends Tile {
  build() {
    const pl = PLANES[this.src], nest = this.src !== "surface", dug = nest ? D.dug[this.src] : null;
    const here = D.me.plane === this.src, at = this.opts.at, main = this.role === "main";
    // A nest is framed: the largest whole scale at which the dug part fits with a margin; the earth
    // beyond it is dimmed and continued to the edges of the view. A nest too deep to fit follows the ant.
    let k = this.opts.k || 2, framed = false;
    if (dug && !this.opts.userK) {
      const fit = Math.floor(Math.min(this.vw / ((dug.x1 - dug.x0 + 7) * 16), this.vh / ((dug.y1 + 2.5) * 16)));
      framed = fit >= (main ? 3 : 1);
      k = framed ? clamp(fit, 1, main ? 6 : 3) : main ? clamp(Math.round(this.vh / 300), 3, 5) : k;
    }
    this.framed = framed;
    this.k = k;
    const W = pl.w * 16 * k, H = pl.h * 16 * k; this.W = W; this.H = H;
    this.el.classList.toggle("nest", nest);
    Object.assign(this.world.style, { width: W + "px", height: H + "px" });
    this.world.innerHTML = "";
    $$(".earth,.skyrow", this.vp).forEach(n => n.remove());
    if (nest) {
      this.earth = el(`<div class="earth"></div>`); this.skyrow = el(`<div class="skyrow"></div>`); this.vp.prepend(this.earth, this.skyrow);
      earthTiles(this.src).then(t => { this.earth.style.backgroundImage = `linear-gradient(rgba(14,10,5,.66),rgba(14,10,5,.66)),url('${t.earth}')`; this.skyrow.style.backgroundImage = `url('${t.sky}')`; });
    }
    const carve = SCENE.carve && SCENE.carve[this.src], gsrc = ST.images["world-" + this.src + "-ground"];
    if (carve) {
      const cv = el(`<canvas class="layer" width="${pl.w * 16}" height="${pl.h * 16}"></canvas>`); this.world.append(cv);
      loadImg(gsrc).then(img => {
        const g = cv.getContext("2d"); g.drawImage(img, 0, 0);
        for (const o of carve) { g.save(); if (o.flip) { g.translate((o.dx * 2 + o.w) * 16, 0); g.scale(-1, 1); } g.drawImage(img, o.sx * 16, o.sy * 16, o.w * 16, o.h * 16, o.dx * 16, o.dy * 16, o.w * 16, o.h * 16); g.restore(); }
      });
    } else this.world.append(el(`<div class="layer" style="background-image:url('${gsrc}')"></div>`));
    if (nest) this.world.append(this.shade());
    if (this.src === "surface" && LENS) {               // scent lies on the ground, under whatever stands on it
      const cv = el(`<canvas class="layer" width="2048" height="1024"></canvas>`);
      this.world.append(cv); drawScent(cv);
    }
    const pt = SCENE.patches[this.src], actors = ST.images["world-" + this.src + "-actors"];
    if (pt) {
      const cv = el(`<canvas class="layer" width="${pl.w * 16}" height="${pl.h * 16}"></canvas>`);
      this.world.append(cv);
      const paint = ([base, ...sprites]) => {
        const g = cv.getContext("2d");
        if (base) g.drawImage(base, 0, 0);
        for (const [x, y] of pt.erase) g.clearRect(x * 16, y * 16, 16, 16);
        pt.add.forEach((a, i) => { g.clearRect(a.x * 16, a.y * 16, 16, 16); if (sprites[i]) g.drawImage(sprites[i], a.x * 16, a.y * 16); });
        if (main && this.src === "surface") keyline(g, pt);
      };
      const srcs = patchSources(this.src);
      if (srcs.every(s => IMGS[s])) paint(srcs.map(s => IMGS[s])); else Promise.all(srcs.map(loadImg)).then(paint);
    } else this.world.append(el(`<div class="layer" style="background-image:url('${actors}')"></div>`));
    this.marks = el(`<div class="marks"></div>`); this.world.append(this.marks);
    this.buildMarks(here);
    // where the camera looks
    let t = null, name = "Fixed";
    const queen = this.src === "black-nest" ? D.queen.black : this.src === "red-nest" ? D.queen.red : null;
    const hole = nest ? (this.src === "black-nest" ? D.holes.black : D.holes.red) : null;
    if (at) { t = D.holes[at]; name = at === "black" ? "Black nest hole" : "Red nest hole"; }
    else if (SCENE.fixed && this.role === "main") { t = SCENE.fixed; name = "Fixed"; }
    else if (here) { t = D.me; name = "You"; }
    else if (queen) { t = { x: queen.x + 0.5, y: queen.y }; name = this.src === "black-nest" ? "Black queen" : "Red queen"; }
    else if (!nest && D.holes.black) { t = D.holes.black; name = "Black nest hole"; }
    else if (hole) { t = { x: hole.y, y: 4 }; name = "Entrance"; }
    else t = { x: pl.w / 2, y: pl.h / 2 };
    if (framed) {                                       // the sky row at the top, the dug part centred
      const rows = this.vh / (16 * k);
      t = { x: (dug.x0 + dug.x1) / 2, y: rows / 2 - 0.5 - (main ? 0 : 0) };
    }
    this.cx = Math.round((t.x + 0.5) * 16 * k); this.cy = Math.round((t.y + 0.5) * 16 * k);
    $$(".wtag,.edge,.depth", this.el).forEach(n => n.remove());
    this.wtag = null;
    if (nest && D.flood != null && main) { this.wtag = el(`<div class="wtag ui"><span class="pill blue">${ic("drop")}Flooded below here</span></div>`); this.el.append(this.wtag); }
    this.followName = name;
    this.pan();
    if (this.role === "main") flipMenus(this);
    this.wire();
  }
  // Earth more than a tile away from anything dug is dimmed, so the nest reads as a lit cut in dark ground.
  shade() {
    // one sample per tile, drawn as a filtered texture: the darkness grows with the distance from the tunnels
    const T = ST.world.terrain[PLANES[this.src].grid], cv = el(`<canvas class="layer shade" width="64" height="64"></canvas>`), g = cv.getContext("2d");
    const open = []; for (let x = 0; x < 64; x++) for (let y = 0; y < 64; y++) if (y === 0 || T[x][y] !== 46) open.push([x, y]);
    for (let x = 0; x < 64; x++) for (let y = 0; y < 64; y++) {
      let d = 99; for (const [ox, oy] of open) { const q = Math.hypot(ox - x, (oy - y) * (oy === 0 ? 1.6 : 1)); if (q < d) d = q; }
      const a = clamp((d - 1.5) / 4.5, 0, 1) * 0.66;
      if (a > 0) { g.fillStyle = `rgba(14,10,5,${a.toFixed(3)})`; g.fillRect(x, y, 1, 1); }
    }
    return cv;
  }
  pan() {
    const x = this.W <= this.vw ? -Math.round((this.vw - this.W) / 2) : clamp(this.cx - Math.round(this.vw / 2), 0, this.W - this.vw);
    const y = this.H <= this.vh ? -Math.round((this.vh - this.H) / 2) : clamp(this.cy - Math.round(this.vh / 2), 0, this.H - this.vh);
    this.camX = x; this.camY = y;
    this.world.style.left = -x + "px"; this.world.style.top = -y + "px";
    if (this.wtag) this.wtag.style.top = Math.max(44, (D.flood * 16 * this.k - y) / UIS - 34) + "px";
    const u = 16 * this.k;
    if (this.earth) {
      const bx = ((-x % u) + u) % u, by = ((-y % u) + u) % u;
      Object.assign(this.earth.style, { backgroundSize: `auto,${u}px ${u}px`, backgroundPosition: `0 0,${bx}px ${by}px` });
      Object.assign(this.skyrow.style, { top: -y + "px", height: u + "px", backgroundSize: `${u}px ${u}px`, backgroundPosition: `${bx}px 0`, display: -y + u > 0 ? "" : "none" });
    }
    // a label cut by the edge of the camera, or under its chips, is hidden rather than shown in half
    if (this.marks) for (const n of $$(".tag.hole", this.marks)) {
      const tx = parseInt(n.style.left) - x, ty = parseInt(n.style.top) - y, m = Math.round(70 * UIS);
      n.style.visibility = tx > m && tx < this.vw - m && ty > Math.round(40 * UIS) && ty < this.vh - Math.round(28 * UIS) ? "" : "hidden";
    }
    $$(".edge,.depth", this.el).forEach(n => n.remove());
    if (this.role !== "main") return;
    const nestHere = this.src !== "surface", hole = nestHere ? (this.src === "black-nest" ? D.holes.black : D.holes.red) : null;
    if (nestHere && D.me.plane === this.src && D.me.y > 0) {   // how deep the ant is, said once, at its own row
      const py = Math.round((D.me.y + 0.5) * u - y);
      if (py > 60 * UIS && py < this.vh - 60 * UIS) this.el.append(el(`<div class="depth" style="top:${py}px"><span class="ui">${D.me.y} ant ${D.me.y === 1 ? "length" : "lengths"} down</span></div>`));
    }
    {                                                   // pointers to what is outside the view
      const from = D.me.plane === this.src ? D.me : { x: (x + this.vw / 2) / u, y: (y + this.vh / 2) / u };
      const list = nestHere ? (hole ? [["Way out", { x: hole.y, y: 0 }, ""]] : []) : [["Black nest", D.holes.black, ""], ["Red nest", D.holes.red, "r"]], placed = [];
      if (!nestHere && D.spider) list.push(["Spider", D.spider, ""]);
      for (const [nm, p, cls] of list) {
        if (!p) continue;
        const tx = (p.x + 0.5) * u - x, ty = (p.y + 0.5) * u - y;
        if (tx >= 0 && tx <= this.vw && ty >= 0 && ty <= this.vh) continue;
        const mx = Math.round(10 * UIS), ex = clamp(tx, mx, this.vw - mx); let ey = clamp(ty, Math.round(56 * UIS), this.vh - Math.round(66 * UIS));
        while (placed.some(q => Math.abs(q[1] - ey) < 30 * UIS && Math.abs(q[0] - ex) < 240 * UIS)) ey -= Math.round(30 * UIS);
        let ex2 = ex, pushed = false;
        for (const r of this.avoid || []) if (ex2 > r.x - 150 * UIS && ex2 < r.x + r.w + 8 && ey > r.y - 16 * UIS && ey < r.y + r.h + 16 * UIS) { ex2 = r.x - Math.round(8 * UIS); pushed = true; }
        placed.push([ex, ey]);
        const ang = Math.atan2(ty - ey, tx - ex2) * 180 / Math.PI, dist = Math.round(Math.hypot(p.x - from.x, p.y - from.y));
        const ax = ex <= mx ? "0" : (pushed || ex >= this.vw - mx) ? "-100%" : "-50%";
        this.el.append(el(`<div class="edge ${cls}" style="left:${ex2}px;top:${ey}px;transform:translate(${ax},-50%)"><span class="ui"><svg viewBox="0 0 16 16" style="transform:rotate(${ang.toFixed(0)}deg)"><path d="M3 8h9M8.5 4.5L12 8l-3.5 3.5"/></svg>${nm}${dist ? `<b class="num">${dist}</b><small>steps</small>` : ""}</span></div>`));
      }
    }
  }
  antInView() { if (D.me.plane !== this.src) return false; const u = 16 * this.k, x = (D.me.x + 0.5) * u - this.camX, y = (D.me.y + 0.5) * u - this.camY; return x > 0 && x < this.vw && y > 0 && y < this.vh; }
  at(tx, ty) { const u = 16 * this.k; return `left:${Math.round(tx * u)}px;top:${Math.round(ty * u)}px`; }
  buildMarks(here) {
    const k = this.k, u = 16 * k, M = this.marks, add = h => M.append(el(h));
    const s = UIS;
    const corners = (x0, y0, sz, cls, w) => { const L = Math.round(u * 0.32), c = (l, t, bw) => `<i class="${cls}" style="left:${l}px;top:${t}px;width:${L}px;height:${L}px;border-width:${bw}"></i>`;
      return `<div class="mark" style="left:${x0}px;top:${y0}px;width:${sz}px;height:${sz}px">${c(0, 0, `${w}px 0 0 ${w}px`)}${c(sz - L, 0, `${w}px ${w}px 0 0`)}${c(0, sz - L, `0 0 ${w}px ${w}px`)}${c(sz - L, sz - L, `0 ${w}px ${w}px 0`)}</div>`; };
    if (this.src === "surface") {
      for (const [who, h] of Object.entries(D.holes)) if (h)
        add(`<div class="tag hole below ${who === "red" ? "r" : ""}" style="${this.at(h.x + 0.5, h.y + 1.6)}"><span class="ui">${who === "black" ? "Black nest" : "Red nest"}</span></div>`);
    } else {
      const h = this.src === "black-nest" ? D.holes.black : D.holes.red;
      if (h && this.role === "main") add(`<div class="tag hole below" style="${this.at(h.y + 0.5, 1.2)}"><span class="ui">To the surface</span></div>`);
      if (D.flood != null) add(`<div class="wline" style="top:${D.flood * u}px"></div>`);
    }
    const big = this.role === "main";
    if (!big) { if (here) add(`<div class="pdot" style="${this.at(D.me.x + 0.5, D.me.y + 0.5)}"></div>`); return; }
    for (const m of SCENE.marks[this.src] || []) {
      if (m.type === "tick") add(corners(m.x * u - 1, m.y * u - 1, u + 2, "fol-br", Math.max(2, Math.round(2 * s))).replace('class="mark"', 'class="mark folm"'));
      if (m.type === "balloon" && (big || this.vw > 420 * s)) add(`<div class="balloon ${m.cls || ""}" style="${this.at(m.x + 0.5, m.y - 0.15)}"><span class="ui voice">${esc(m.text)}</span></div>`);
      if (m.type === "ring") { const r = Math.round(0.9 * u); add(`<div class="ring" style="${this.at(m.x + 0.5, m.y + 0.5)};width:${2 * r}px;height:${2 * r}px;margin:${-r}px 0 0 ${-r}px"></div>`); add(`<div class="ringsay" style="${this.at(m.x + 0.5, m.y + 0.5)};margin-top:${r + 6}px"><span class="ui">Try it here</span></div>`); }
      if (m.type === "inspect") {
        const h = m.hit, spr = spritePath("surface", "black", ROW.worker, "E");
        add(`<div class="ring" style="${this.at(m.x + 0.5, m.y + 0.5)};width:${2 * u}px;height:${2 * u}px;margin:${-u}px 0 0 ${-u}px;border-radius:4px;border-color:var(--bone)"></div>`);
        add(`<div class="callout" style="${this.at(m.x + 1.6, m.y - 2.4)}"><div class="ui"><div class="slot">${art(spr, fitK(16, 16, 48, 48))}</div><div><h5>${esc(h.name)}</h5><dl><dt>${C.bitmapText["4510"].split("\n")[0]}</dt><dd>${esc(h.activity)}</dd><dt>${C.bitmapText["4510"].split("\n")[1]}</dt><dd>${esc(h.carrying)}</dd></dl><button class="glink" data-card="141">${ic("book")}Read about it in the guide</button></div></div></div>`);
      }
      if (m.type === "cursor" && big) add(cursorHTML(this.at(m.x, m.y), m.verb, m.tool));
      if (m.type === "verb" && big) {                   // the pointer menu on its target
        const pad = Math.round(2 * s), w = Math.max(2, Math.round(2 * s));
        add(corners(m.x * u - pad, m.y * u - pad, u + 2 * pad, "tgt-br", w));
        add(`<div class="verbtag ${m.side || ""}" style="${this.at(m.x + 0.62, m.y + 0.62)}">${pointerMenu(m.rows, m.name)}</div>`);
      }
    }
    if (here) {
      const pad = Math.round(3 * s) + k, w = Math.max(2, Math.round(2 * s));
      const x0 = D.me.x * u - pad, y0 = D.me.y * u - pad, sz = u + 2 * pad;
      add(corners(x0, y0, sz, "you-br", w));
      add(`<div class="tag you" style="left:${Math.round((D.me.x + 0.5) * u)}px;top:${y0 - Math.round(4 * s)}px"><span class="ui">You</span></div>`);
    }
  }
  wire() {
    let drag = null;
    this.vp.onpointerdown = e => { drag = { x: e.clientX, y: e.clientY, cx: this.camX + this.vw / 2, cy: this.camY + this.vh / 2 }; this.vp.setPointerCapture(e.pointerId); };
    this.vp.onpointermove = e => {
      if (!drag) return;
      this.cx = Math.round(drag.cx - (e.clientX - drag.x)); this.cy = Math.round(drag.cy - (e.clientY - drag.y)); this.pan();
      const f = $(".t-follow b", this.el); if (f) f.textContent = "Free";
    };
    this.vp.onpointerup = () => drag = null;
    const zoom = d => {
      const nk = clamp(this.k + d, 1, 6); if (nk === this.k) return;
      const fx = (this.camX + this.vw / 2) / this.W, fy = (this.camY + this.vh / 2) / this.H;
      const keep = this.followName;
      this.opts.k = nk; this.opts.userK = true; this.build();
      if (keep !== "You") { this.cx = Math.round(fx * this.W); this.cy = Math.round(fy * this.H); this.pan(); }
    };
    this.zoom = zoom;
    if (this.role === "main") this.vp.onwheel = e => { e.preventDefault(); zoom(e.deltaY < 0 ? 1 : -1); };
  }
}

const PTR = `<svg class="ptr" viewBox="0 0 22 26"><path d="M2 2v19l5-4.5 3.5 7.5 3-1.4-3.4-7.4H17z" fill="#EFE7D6" stroke="#14110E" stroke-width="1.5" stroke-linejoin="round"/></svg>`;
// rows: [[text, key], ...]; the first row is what a click does, the others are keys.
function pointerMenu(rows, name) {
  return `<div class="ui">${PTR}<div class="pmenu">${name ? `<div class="pm-h">${esc(name)}</div>` : ""}${rows.map(([t, k], i) => `<div class="pm-r ${i ? "" : "first"}">${mouseGlyph(k)}<span>${esc(t)}</span></div>`).join("")}</div></div>`;
}
function cursorHTML(pos, verb, tool) {
  return `<div class="cursor" style="${pos}"><div class="ui"><svg viewBox="0 0 22 26"><path d="M2 2v19l5-4.5 3.5 7.5 3-1.4-3.4-7.4H17z" fill="#EFE7D6" stroke="#14110E" stroke-width="1.5" stroke-linejoin="round"/></svg>${verb ? `<span class="pill ${tool ? "blue" : ""} verb">${esc(verb)}</span>` : ""}</div></div>`;
}

// ---------------- the property: the original isometric pictures with the colonies drawn on them ----
const YG = { ox: 169, oy: 65, dx: 28, dy: 10 };            // patch (x,y) -> picture pixels (recon: InvertPatch)
const quad = (x, y, inset = 0) => {
  const X = YG.ox + YG.dx * x - YG.dy * y, Y = YG.oy + YG.dy * y, i = inset;
  return `${X + i * 1.6},${Y + i} ${X + YG.dx - i * 0.6},${Y + i} ${X + YG.dx - YG.dy - i * 1.6},${Y + YG.dy - i} ${X - YG.dy + i * 0.6},${Y + YG.dy - i}`;
};
const quadMid = (x, y) => [YG.ox + YG.dx * x - YG.dy * y + (YG.dx - YG.dy) / 2, YG.oy + YG.dy * y + YG.dy / 2];
const isHousePatch = p => p.features.includes("house");
const yardReach = (p, home) => Math.max(Math.abs(p.x - home[0]), Math.abs(p.y - home[1])) <= 3;   // a new queen lands within three patches
// The four views of the original: Yard and House are the pictures with colonies outlined; Strategic
// fills each patch with its holder; Graphic stands a bar on each colony, (population + 3) / 4 pixels high.
function yardOverlay(mode, o = {}) {
  const Y = ST.yard, home = Y.active_patch, out = [];
  const shown = p => mode === "house" ? isHousePatch(p) : true;
  const flat = mode === "strategic" || mode === "graphic";
  for (const p of Y.patches) {
    if (!shown(p)) continue;
    const b = Y.black_populations[p.x][p.y], r = Y.red_populations[p.x][p.y];
    if (flat) out.push(`<polygon points="${quad(p.x, p.y, .4)}" fill="${isHousePatch(p) ? "rgba(77,69,56,.55)" : "rgba(43,38,31,.4)"}" stroke="rgba(20,17,14,.5)" stroke-width=".5"/>`);
    if (o.placing && yardReach(p, home) && !b && !r && !(p.x === home[0] && p.y === home[1]) && !isHousePatch(p))
      out.push(`<polygon points="${quad(p.x, p.y, 1)}" fill="rgba(98,184,234,.2)" stroke="#62B8EA" stroke-width=".6"/>`);
    if (mode === "strategic") {
      if (b && r) out.push(`<polygon points="${quad(p.x, p.y, .6)}" fill="#F2553D" stroke="#EFE7D6" stroke-width=".8"/><polygon points="${quad(p.x, p.y, .6).split(" ").slice(0, 2).join(" ")} ${quad(p.x, p.y, .6).split(" ")[3]}" fill="#14110E"/>`);
      else if (b) out.push(`<polygon points="${quad(p.x, p.y, .6)}" fill="#14110E" stroke="#EFE7D6" stroke-width=".8"/>`);
      else if (r) out.push(`<polygon points="${quad(p.x, p.y, .6)}" fill="#F2553D" stroke="#14110E" stroke-width=".5"/>`);
    } else {
      if (b) out.push(`<polygon points="${quad(p.x, p.y, .5)}" fill="rgba(20,17,14,.28)" stroke="#14110E" stroke-width="2"/><polygon points="${quad(p.x, p.y, .5)}" fill="none" stroke="#EFE7D6" stroke-width=".8"/>`);
      if (r) out.push(`<polygon points="${quad(p.x, p.y, b ? 2 : .5)}" fill="rgba(242,85,61,.3)" stroke="#F2553D" stroke-width="1"/>`);
    }
  }
  if (mode === "graphic") for (const p of Y.patches) {
    const b = Y.black_populations[p.x][p.y], r = Y.red_populations[p.x][p.y];
    const [mx, my] = quadMid(p.x, p.y);
    const bar = (v, dx, col, edge) => { const h = v ? (v + 3) >> 2 : 0; return h > 0 ? `<ellipse cx="${mx + dx + 3}" cy="${my}" rx="5.5" ry="2" fill="rgba(20,17,14,.55)"/><rect x="${mx + dx}" y="${my - h}" width="6" height="${h}" fill="${col}" stroke="${edge}" stroke-width=".8"/><rect x="${mx + dx - 1}" y="${my - h - 1}" width="8" height="1.6" fill="${edge}"/>` : ""; };
    out.push(bar(b, r ? -7 : -3, "#14110E", "#EFE7D6"), bar(r, b ? 1 : -3, "#F2553D", "#14110E"));
  }
  out.push(`<polygon points="${quad(home[0], home[1], 0)}" fill="none" stroke="#14110E" stroke-width="3"/><polygon points="${quad(home[0], home[1], 0)}" fill="none" stroke="#FFC21A" stroke-width="1.6"/>`);
  return out.join("");
}

class PicTile extends Tile {
  build() {
    const main = this.role === "main";
    const mode = this.mode = main ? (YARD_MODE || (this.src === "house" ? "house" : "yard")) : this.src;
    const house = mode === "house", A = 513, Hh = 226;
    let k = Math.max(1, Math.floor(this.vh / Hh));
    while (k > 1 && A * k > this.vw * (main ? 1.3 : 1.02)) k--;
    this.k = k;
    const W = A * k, H = Hh * k, home = ST.yard.active_patch, hm = quadMid(home[0], home[1]);
    const left = W > this.vw ? clamp(Math.round(this.vw / 2 - hm[0] * k), this.vw - W, 0) : Math.round((this.vw - W) / 2);
    const top = H > this.vh ? clamp(Math.round(this.vh / 2 - hm[1] * k), this.vh - H, 0) : Math.round((this.vh - H) / 2);
    const shape = window.YARD_SHAPE[house ? "house" : "yard"];
    const pts = []; for (let i = 0; i < shape.length; i += 2) pts.push(`${shape[i] * k}px ${shape[i + 1] * k}px`);
    this.el.style.background = "#2a2210";
    this.world.innerHTML = "";
    $$(".yardbg", this.vp).forEach(n => n.remove());
    const gsrc = ST.images["world-surface-ground"];      // the margin is the game's own ground, dimmed
    if (gsrc) this.vp.prepend(el(`<div class="yardbg" style="background-image:linear-gradient(rgba(16,12,6,.62),rgba(16,12,6,.62)),url('${gsrc}');background-size:auto,${2048 * k}px ${1024 * k}px"></div>`));
    const o = main ? SCENE.pic || {} : {};
    const flat = mode === "strategic" || mode === "graphic";
    const wrap = el(`<div class="picwrap" style="left:${left}px;top:${top}px;width:${W}px;height:${H}px">
      <div class="pic" style="width:${W}px;height:${256 * k}px;background-image:url('${ST.images[house ? "house" : "yard"]}');clip-path:polygon(${pts.join(",")});${flat ? "opacity:.5" : ""}"></div>
      <svg viewBox="0 0 ${A} ${Hh}" width="${W}" height="${H}">${yardOverlay(mode, o)}${this.extras(o, mode)}</svg></div>`);
    this.world.append(wrap);
    this.wrap = wrap;
    $$(".tile-ctl,.cap,.pm,.tile-foot", this.el).forEach(n => n.remove());
    const names = ["yard", "house", "strategic", "graphic"], shown = { yard: "Yard", house: "House", strategic: "Strategic map", graphic: "Colony map" };
    const says = { yard: "The lawn, patch by patch, with the colonies on it", house: "Inside the house: the patches the people live on", strategic: "Who holds each patch: black, red, or both fighting over it", graphic: "A bar on every colony: the taller the bar, the more ants" };
    if (main) this.el.append(el(`<div class="tile-ctl ui modes"><div class="seg flush">${names.map(m => `<button data-ymode="${m}" class="${m === mode ? "on" : ""}" title="${esc(says[m])}">${shown[m]}</button>`).join("")}</div><span class="modesay">${says[mode]}</span></div>`));
    if (main) this.caption(o, left, top, k, mode);
    this.people(left, top, k, mode);
    let drag = null;
    this.vp.onpointerdown = e => { drag = { x: e.clientX, l: parseInt(wrap.style.left) }; this.vp.setPointerCapture(e.pointerId); };
    this.vp.onpointermove = e => { if (drag && W > this.vw) wrap.style.left = clamp(drag.l + e.clientX - drag.x, this.vw - W, 0) + "px"; };
    this.vp.onpointerup = () => drag = null;
  }
  extras(o, mode) {
    const home = ST.yard.active_patch;
    if (o.placing) {
      const ok = [home[0] - 2, home[1] + 2];
      this.ok = ok;
      return `<polygon points="${quad(ok[0], ok[1], 0)}" fill="rgba(98,184,234,.5)" stroke="#EFE7D6" stroke-width="1.4"/>`;
    }
    if (o.select) {                                     // another black colony, chosen to move to
      const Y = ST.yard, c = Y.patches.filter(p => (mode !== "house" || isHousePatch(p)) && Y.black_populations[p.x][p.y] && !(p.x === home[0] && p.y === home[1])).sort((a, b) => Y.black_populations[b.x][b.y] - Y.black_populations[a.x][a.y])[1];
      if (c) { this.sel = c; return `<polygon points="${quad(c.x, c.y, -.6)}" fill="rgba(239,231,214,.25)" stroke="#EFE7D6" stroke-width="1.6"/>`; }
    }
    return "";
  }
  people(left, top, k, mode) {
    // the person speaks when chatter is on; anchor from the state's own position of the figure
    const boy = ST.creatures.boy;
    if (!this.opts.chatter || !boy.present || mode !== "yard") return;
    const lines = C.messages.human_balloons.lines;
    this.world.append(el(`<div class="balloon pm" style="left:${left + (boy.x + 10) * k}px;top:${top + (boy.y - 5) * k}px"><span class="ui voice">${esc(lines[boy.mowing ? 3 : 11])}</span></div>`));
  }
  caption(o, left, top, k, mode) {
    const Y = ST.yard, home = Y.active_patch, at = (x, y) => `left:${left + Math.round(x * k)}px;top:${top + Math.round(y * k)}px`;
    const sw = (c, b) => `<i style="background:${c};border:1.5px solid ${b}"></i>`;
    const what = { yard: TXT.yardHelp[0], house: TXT.yardHelp[1], strategic: TXT.yardHelp[3], graphic: TXT.yardHelp[4] }[mode];
    const both = Y.patches.some(p => Y.black_populations[p.x][p.y] && Y.red_populations[p.x][p.y]), redOnly = Y.patches.some(p => !Y.black_populations[p.x][p.y] && Y.red_populations[p.x][p.y]);
    const badge = mode === "yard" || mode === "house" ? `<span class="lg-badge"><b>12</b>${both ? `<b class="r">8</b>` : ""}${both ? "black ants | red ants in a patch" : "ants in the colony"}</span>` : "";
    this.el.append(el(`<div class="cap"><div class="legend ui"><span>${sw("transparent", "#FFC21A")}Your colony</span><span>${sw("#14110E", "#EFE7D6")}Black colony</span>${redOnly ? `<span>${sw("#F2553D", "#14110E")}Red colony</span>` : ""}${both ? `<span>${sw("#F2553D", "#EFE7D6")}Both: they fight over it</span>` : ""}${badge}${o.placing ? `<span>${sw("rgba(98,184,234,.3)", "#62B8EA")}Within three patches: a new queen can land here</span>` : ""}${mode === "graphic" ? `<span>Bar height is colony size</span>` : ""}</div></div>`));
    // the number of ants in each colony, on its patch
    if (mode === "yard" || mode === "house") for (const p of Y.patches) {
      if (mode === "house" && !isHousePatch(p)) continue;
      const b = Y.black_populations[p.x][p.y], r = Y.red_populations[p.x][p.y]; if (!b && !r) continue;
      if (this.sel && p === this.sel) continue;
      const [mx, my] = quadMid(p.x, p.y);
      if (k >= 2) this.world.append(el(`<div class="pnum pm" style="${at(mx, my)}"><span class="ui">${b ? `<b>${b}</b>` : ""}${r ? `<b class="r">${r}</b>` : ""}</span></div>`));
    }
    const here = quadMid(home[0], home[1]);
    this.world.append(el(`<div class="tag you pm" style="${at(here[0], here[1] - 7)}"><span class="ui">You · ${patchName(home[0], home[1])}</span></div>`));
    if (o.placing) {
      const [ox, oy] = quadMid(this.ok[0], this.ok[1]);
      this.world.append(el(`<div class="verbtag pm" style="${at(ox, oy)}">${pointerMenu([["Place the new queen here", "lmb"]], `Patch ${patchName(this.ok[0], this.ok[1])} · empty`)}</div>`));
    }
    if (o.select && this.sel) {
      const c = this.sel, [mx, my] = quadMid(c.x, c.y), n = Y.black_populations[c.x][c.y], inHouse = isHousePatch(c);
      const feat = c.features.filter(f => !/^(house|yard|floor)/.test(f)).slice(0, 2).join(", ");
      this.world.append(el(`<div class="verbtag pm" style="${at(mx + 4, my + 2)}">${pointerMenu([["Move to this colony", "lmb"]], `Patch ${patchName(c.x, c.y)} · black colony, ${n} ants`)}</div>`));
    }
  }
}
let YARD_MODE = null;

// ---------------- the patch map: one flat cell per tile (the original overview rendering) ---------
function buildMap(slot, cell) {
  const W = 128 * cell, H = 64 * cell;
  Object.assign(slot.style, { width: W + 2 + "px", height: H + 2 + "px", zoom: `calc(1/var(--S))` });
  slot.innerHTML = "";
  const cv = el(`<canvas width="128" height="64" style="width:${W}px;height:${H}px"></canvas>`);
  slot.append(cv);
  const g = cv.getContext("2d"), T = ST.world.terrain.surface, tab = window.CELL_COLOURS[ST.world.terrain_set ? "house" : "yard"];
  const yard = !ST.world.terrain_set;
  for (let x = 0; x < 128; x++) for (let y = 0; y < 64; y++) {
    const c = T[x][y]; let col;
    if (yard && c < 32) col = "#4A3D1D";
    else if (yard && c >= 72 && c <= 75) col = "#62C94F";
    else if (yard && c === 80) col = "#000000";
    else {
      const h = tab.substr(c * 6, 6), f = 0.78;
      col = `rgb(${Math.round(parseInt(h.substr(0, 2), 16) * f)},${Math.round(parseInt(h.substr(2, 2), 16) * f)},${Math.round(parseInt(h.substr(4, 2), 16) * f)})`;
    }
    g.fillStyle = col; g.fillRect(x, y, 1, 1);
  }
  const erased = new Set((SCENE.patches.surface ? SCENE.patches.surface.erase : []).map(p => p.join()));
  for (const a of ST.ants.surface) { if (!a || erased.has(a.x + "," + a.y)) continue; g.fillStyle = a.colony === "red" ? "#F2553D" : "#EFE7D6"; g.fillRect(a.x, a.y, 1, 1); }
  for (const a of (SCENE.patches.surface ? SCENE.patches.surface.add : [])) { if (a.path.includes("-9-14-")) continue; g.fillStyle = a.path.includes("-9-16-") ? "#F2553D" : "#EFE7D6"; g.fillRect(a.x, a.y, 1, 1); }
  if (LENS) { const sc = el(`<canvas width="64" height="32" style="width:${W}px;height:${H}px"></canvas>`); slot.append(sc); drawScent(sc, true); }
  const fl = el(`<canvas width="128" height="64" style="width:${W}px;height:${H}px"></canvas>`), fg = fl.getContext("2d"); slot.append(fl);
  fg.fillStyle = "#FFC21A"; for (const m of SCENE.marks.surface || []) if (m.type === "tick") fg.fillRect(m.x, m.y, 1, 1);
  const add = h => slot.append(el(h));
  const main = ALL_TILES.find(t => t.role === "main" && t.src === "surface") || ALL_TILES.find(t => t.src === "surface" && t instanceof ArtTile);
  if (main) { const u = 16 * main.k; add(`<div class="vprect" style="left:${Math.round(main.camX / u * cell)}px;top:${Math.round(main.camY / u * cell)}px;width:${Math.round(main.vw / u * cell)}px;height:${Math.round(main.vh / u * cell)}px"></div>`); }
  for (const [who, h] of Object.entries(D.holes)) if (h) add(`<div class="mhole ${who === "red" ? "r" : ""}" style="left:${Math.round((h.x + 0.5) * cell) - 4}px;top:${Math.round((h.y + 0.5) * cell) - 4}px"></div>`);
  if (D.spider) add(`<div title="Spider" style="position:absolute;left:${Math.round(D.spider.x * cell) - 3}px;top:${Math.round(D.spider.y * cell) - 3}px;width:7px;height:7px;border:1px solid #EFE7D6;background:#14110E;transform:rotate(45deg)"></div>`);
  if (D.me.plane === "surface") { const r = Math.max(4, cell * 2); add(`<div class="dot-you" style="left:${Math.round((D.me.x + 0.5) * cell) - r}px;top:${Math.round((D.me.y + 0.5) * cell) - r}px;width:${2 * r}px;height:${2 * r}px"></div><div style="position:absolute;left:${D.me.x * cell}px;top:${D.me.y * cell}px;width:${Math.max(2, cell)}px;height:${Math.max(2, cell)}px;background:#FFC21A"></div>`); }
  else { const h = D.me.plane === "black-nest" ? D.holes.black : D.holes.red; if (h) { const r = Math.max(4, cell * 2); add(`<div class="dot-you" style="border-style:dotted;left:${Math.round((h.x + 0.5) * cell) - r}px;top:${Math.round((h.y + 0.5) * cell) - r}px;width:${2 * r}px;height:${2 * r}px"></div>`); } }
}

// a pointer menu that would leave the view opens upward, or to the left
function flipMenus(tile) {
  const R = tile.el.getBoundingClientRect();
  $$(".verbtag", tile.el).forEach(v => {
    const r = v.getBoundingClientRect(); if (r.top + 130 * UIS > R.bottom) v.classList.add("up"); if (r.left + 260 * UIS > R.right) v.classList.add("left");
    const m = $(".pmenu", v); if (!m) return;             // and clear of the cards that lie on the view
    const hit = () => { const q = m.getBoundingClientRect(); return (tile.avoid || []).some(a => q.right > a.x && q.left < a.x + a.w && q.bottom - R.top > a.y && q.top - R.top < a.y + a.h); };
    if (hit()) { v.classList.add("up"); if (hit()) v.classList.add("left"); }
  });
}
