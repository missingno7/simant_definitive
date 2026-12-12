// The colony's instruments: the Behavior and Caste triangles, the census, the plots, the scent list.
"use strict";

const head = (title, right = "") => `<header><span class="lbl">${title}</span><span class="sp"></span>${right}</header>`;
const groundTile = (nest) => K.url(tilePath(10, nest ? 144 : 0));
const pct = v => Math.round(v) + "%";
const spriteChip = (where, colony, row, k, dir = "E") => `<span class="schip" style="background:url('${groundTile(where === "nest")}') 0 0/${16 * k / UIS}px">${art(spritePath(where, colony, row, dir), k)}</span>`;

const TASK = { behavior: ["#62C94F", "#D09A45", "#E9A0A6"], caste: ["#C8A2F0", "#E9D9A6", "#8FA3B8"] };
const TRI = {
  behavior: { title: C.menus[0][2][2], txt: TXT.tri.behavior, corners: TXT.tri.behavior.slice(6, 9), set: () => AL.behaviorDisplay.values, auto: () => AL.automatic_mode, presets: () => AL.mode_presets.slice(1),
    icon: (i, k) => spriteChip("nest", "black", [ROW.workerFood, ROW.workerDirt, ROW.workerEgg][i], k),
    count: () => BL.population_by_mode.slice(0, 3),
    now: () => { const m = BL.population_by_mode, t = m[0] + m[1] + m[2]; return t ? [m[0] / t, m[1] / t, m[2] / t] : null; }, card: 146 },
  caste: { title: C.menus[0][2][3], txt: TXT.tri.caste, corners: TXT.tri.caste.slice(6, 9), set: () => AL.casteDisplay.values, auto: () => AL.automatic_caste, presets: () => AL.caste_presets.slice(1),
    icon: (i, k) => spriteChip("surface", "black", [ROW.newQueen, ROW.worker, ROW.soldier][i], k),
    count: () => { const c = BL.castes; return [c.males + c.newQueens, c.workers, c.soldiers]; },
    now: () => { const c = BL.castes, b = c.males + c.newQueens, t = b + c.workers + c.soldiers; return t ? [b / t, c.workers / t, c.soldiers / t] : null; }, card: 139 },
};
const TS = {};
for (const kind of ["behavior", "caste"]) {
  const T = TRI[kind]; TS[kind] = { set: T.set().map(v => v / 100), manual: !T.auto(), prev: null };
  if (V.drag === kind) { TS[kind].prev = TS[kind].set; TS[kind].set = [0.42, 0.44, 0.14]; TS[kind].manual = true; }
}
let TRIVIEWS = { behavior: [], caste: [] };
const redrawTri = kind => TRIVIEWS[kind].forEach(f => f());
const triSeg = kind => `<div class="seg small" data-triseg="${kind}"><button class="${TS[kind].manual ? "" : "on"}">${esc(TRI[kind].txt[0])}</button><button class="${TS[kind].manual ? "on" : ""}">${esc(TRI[kind].txt[1])}</button></div>`;
function presetChips(kind, big) {
  const T = TRI[kind];
  // each of the game's three stored settings is named by what it does
  return `<div class="presets big">${T.presets().map((pr, i) => {
    const t = pr[0] + pr[1] + pr[2] || 1, q = pr.map(v => v / t), top = q.indexOf(Math.max(...q)), pc = Math.round(q[top] * 100), c = T.corners[top].toLowerCase();
    const name = pc >= 99 ? `All ${c}` : pc === 50 ? `Half ${c}` : `Mostly ${c}`;
    return `<button class="preset" title="${esc(T.txt[2 + i])}: ${q.map((v, j) => `${T.corners[j]} ${Math.round(v * 100)}%`).join(", ")}"><span class="pn">${esc(name)}</span><span class="pbar">${q.map((v, j) => v > 0 ? `<i style="flex:${v};background:${TASK[kind][j]}"></i>` : "").join("")}</span></button>`;
  }).join("")}</div>`;
}
// Draws one triangle into wrap. o.big: the large one in the colony sheet; o.under: corner labels under the base.
function drawTri(wrap, kind, o = {}) {
  const T = TRI[kind], S = TS[kind], W = wrap.clientWidth, H = wrap.clientHeight; if (!W || !H) return;
  const col = TASK[kind], big = !!o.big, under = !!o.under, id = `tg-${kind}-${big ? "b" : "s"}`;
  const sideW = under ? 0 : big ? 104 : 62, botH = under ? 40 : 2, topH = under ? 4 : 4;
  const a = Math.floor(Math.min(W - 2 * sideW - 4, (H - botH - topH - 4) / 0.866)), h = a * 0.866, x0 = Math.round((W - a) / 2), y0 = topH + 2;
  const A = [x0 + a / 2, y0], B = [x0, y0 + h], Cc = [x0 + a, y0 + h], Vt = [A, B, Cc];
  const mid = (p, q) => [(p[0] + q[0]) / 2, (p[1] + q[1]) / 2], opp = [mid(B, Cc), mid(A, Cc), mid(A, B)];
  const pos = w3 => [w3[0] * A[0] + w3[1] * B[0] + w3[2] * Cc[0], w3[0] * A[1] + w3[1] * B[1] + w3[2] * Cc[1]];
  const set = S.set, p = pos(set), now = T.now(), np = now && pos(now);
  const grads = Vt.map((v, i) => `<linearGradient id="${id}-${i}" gradientUnits="userSpaceOnUse" x1="${v[0]}" y1="${v[1]}" x2="${opp[i][0]}" y2="${opp[i][1]}"><stop offset="0" stop-color="${col[i]}" stop-opacity=".62"/><stop offset=".8" stop-color="${col[i]}" stop-opacity="0"/></linearGradient>`).join("");
  const path = `M${A}L${B}L${Cc}z`;
  const grid = [1 / 3, 2 / 3].map(f => `<path d="M${A[0] + (B[0] - A[0]) * f} ${A[1] + (B[1] - A[1]) * f}L${A[0] + (Cc[0] - A[0]) * f} ${A[1] + (Cc[1] - A[1]) * f}M${B[0] + (A[0] - B[0]) * f} ${B[1] + (A[1] - B[1]) * f}L${B[0] + (Cc[0] - B[0]) * f} ${B[1]}M${Cc[0] + (A[0] - Cc[0]) * f} ${Cc[1] + (A[1] - Cc[1]) * f}L${Cc[0] + (B[0] - Cc[0]) * f} ${Cc[1]}" stroke="rgba(239,231,214,.14)" stroke-width="1" fill="none"/>`).join("");
  const kr = big ? 10 : 7.5;
  const ik = fitK(16, 16, big ? 32 : 17, big ? 32 : 17);
  const topOff = Math.round((under ? 0 : big ? 74 : 36) / 1.732 + (big ? 16 : 10));
  const lab = (i, style, cls) => `<div class="tl ${cls} ${big ? "big" : ""}" style="${style}"><span class="tn">${under ? "" : T.icon(i, ik)}<span style="color:${col[i]}">${esc(T.corners[i])}</span></span><b class="num">${pct(set[i] * 100)}</b>${now ? `<small>now ${pct(now[i] * 100)}${big ? ` · ${T.count()[i]} ants` : ""}</small>` : ""}</div>`;
  const labels = under
    ? lab(0, `right:${Math.round(W - A[0] + 10)}px;top:0`, "row") + lab(1, `left:0;top:${Math.round(B[1] + 5)}px`, "row") + lab(2, `right:0;top:${Math.round(B[1] + 5)}px`, "row")
    : lab(0, `left:${Math.round(A[0] + topOff)}px;top:0`, "") + lab(1, `right:${Math.round(W - B[0] + (big ? 12 : 8))}px;bottom:${Math.round(H - B[1] - 2)}px`, "r") + lab(2, `left:${Math.round(Cc[0] + (big ? 12 : 8))}px;bottom:${Math.round(H - B[1] - 2)}px`, "");
  wrap.innerHTML = `<svg viewBox="0 0 ${W} ${H}"><defs>${grads}</defs>
      <path d="${path}" fill="#2B261F"/>${[0, 1, 2].map(i => `<path d="${path}" fill="url(#${id}-${i})"/>`).join("")}${grid}
      <path d="${path}" fill="none" stroke="#EFE7D6" stroke-width="${big ? 2 : 1.5}" stroke-linejoin="round"/>
      ${Vt.map((c, i) => `<circle cx="${c[0]}" cy="${c[1]}" r="${big ? 4.5 : 3.5}" fill="${col[i]}" stroke="#14110E" stroke-width="1.5"/>`).join("")}
      ${np ? `<path d="M${np}L${p}" stroke="#EFE7D6" stroke-width="1" stroke-dasharray="2 3"/><circle cx="${np[0]}" cy="${np[1]}" r="${big ? 7 : 5.5}" fill="#14110E" stroke="#EFE7D6" stroke-width="2"/>` : ""}
      ${S.prev && big ? `<circle cx="${pos(S.prev)[0]}" cy="${pos(S.prev)[1]}" r="4" fill="none" stroke="#FFC21A" stroke-width="1.5" stroke-dasharray="2 2"/>` : ""}
      <g class="knob"><circle cx="${p[0]}" cy="${p[1]}" r="${kr + 4}" fill="rgba(255,194,26,.22)"/><circle cx="${p[0]}" cy="${p[1]}" r="${kr}" fill="${S.manual ? "#FFC21A" : "#B08A2A"}" stroke="#14110E" stroke-width="2"/><circle cx="${p[0]}" cy="${p[1]}" r="2" fill="#14110E"/></g>
    </svg>${labels}
    ${V.drag === kind && big ? cursorHTML(`left:${p[0] - 3}px;top:${p[1] - 2}px`).replace('class="ui"', "") : ""}`;
  const svg = $("svg", wrap), knob = $(".knob", wrap);
  knob.onpointerdown = e => {
    knob.setPointerCapture(e.pointerId); S.manual = true;
    knob.onpointermove = ev => {
      const r = svg.getBoundingClientRect(), sx = W / r.width, x = (ev.clientX - r.left) * sx, y = (ev.clientY - r.top) * sx;
      let wa = 1 - (y - y0) / h, wc = ((x - x0) - wa * a / 2) / a, wb = 1 - wa - wc;
      wa = clamp(wa, 0, 1); wb = clamp(wb, 0, 1 - wa); wc = 1 - wa - wb; S.set = [wa, wb, wc];
      $$(`[data-triseg="${kind}"] button`).forEach((b, i) => b.classList.toggle("on", i === 1));
      redrawTri(kind);
    };
    knob.onpointerup = () => knob.onpointermove = null;
  };
}
function wireTriSeg(node) {
  $$("[data-triseg]", node).forEach(seg => { const kind = seg.dataset.triseg; $$("button", seg).forEach((b, i) => b.onclick = () => { TS[kind].manual = !!i; $$(`[data-triseg="${kind}"] button`).forEach((x, j) => x.classList.toggle("on", (j % 2) === i)); redrawTri(kind); }); });
}
const triKey = `<div class="trikey"><span><i class="k-set"></i>set by you: drag it</span><span><i class="k-now"></i>what the ants are doing now</span></div>`;

// ---------------- black against red ----------------
function censusHTML(compact, withDuel) {
  const names = C.bitmapText["14002"].split("\n");   // Larvae, Workers, Soldiers, Males, New Queens, Queens
  const rows = [["Brood", "brood"], [names[1], "workers"], [names[2], "soldiers"], [names[3], "males"], [names[4], "newQueens"], [names[5], "queens"]];
  const mx = Math.max(1, ...rows.map(r => Math.max(BL.castes[r[1]], RD.castes[r[1]])));
  const warn = 30;
  const k = fitK(16, 16, 34, 34);
  const emb = (col, dir) => `<div class="emb" style="background:url('${groundTile()}') 0 0/${16 * k / UIS}px">${art(spritePath("surface", col, ROW.worker, dir), k)}</div>`;
  return `${withDuel ? `<div class="duel">
        <div class="side">${emb("black", "E")}<div><div class="lbl" style="color:var(--bone)">Black</div><div class="num pop">${fmt(BL.population)}</div></div></div>
        <div class="vs">ants</div>
        <div class="side r">${emb("red", "W")}<div><div class="lbl redc">Red</div><div class="num pop redc">${fmt(RD.population)}</div></div></div>
      </div>` : ""}
      <div class="hpair">
        <div class="cell l"><span class="num">${BL.health}</span><div class="bar"><i style="width:${BL.health}%"></i><b style="right:${warn}%" title="Warn me below this"></b></div></div>
        <span class="lbl">Health</span>
        <div class="cell"><span class="num redc">${RD.health}</span><div class="bar red"><i style="width:${RD.health}%"></i></div></div>
      </div>
      <div class="census">${rows.map(([n, key]) => `<div class="cb l"><span class="num">${BL.castes[key]}</span><div class="trk"><i style="width:${BL.castes[key] / mx * 100}%"></i></div></div><div class="cl">${esc(n)}</div><div class="cb r"><span class="num redc">${RD.castes[key]}</span><div class="trk"><i style="width:${RD.castes[key] / mx * 100}%"></i></div></div>`).join("")}</div>`;
}

// ---------------- plots ----------------
const niceMax = v => { if (v <= 5) return 5; const p = Math.pow(10, Math.floor(Math.log10(v))); for (const m of [1, 2, 2.5, 5, 10]) if (v <= m * p) return m * p; return 10 * p; };
// Draws the chosen series into box. opts: cross (sample index or null), pins (numbered events).
function renderPlot(box, keys, opts = {}) {
  const W = box.clientWidth, H = box.clientHeight; if (!W || !H) return;
  const ser = D.hist.filter(s => keys.includes(s.key)), n = D.histN;
  if (n < 2) { box.innerHTML = `<div class="empty">Nothing recorded yet.</div>`; return; }
  const allPct = ser.length > 0 && ser.every(s => s.unit === "%");
  const padL = 40, padR = !allPct && ser.some(s => s.unit === "%") ? 44 : 8, padT = opts.pins ? 22 : 8, padB = 22;
  const pw = W - padL - padR, ph = H - padT - padB;
  const cmax = niceMax(Math.max(1, ...ser.filter(s => s.unit !== "%").flatMap(s => s.v)));
  const X = i => padL + (n > 1 ? i / (n - 1) : 0.5) * pw, Yc = v => padT + ph - v / cmax * ph, Yp = v => padT + ph - v / 100 * ph;
  let g = "";
  for (let i = 0; i <= 4; i++) { const y = padT + ph * i / 4; g += `<path d="M${padL} ${y}h${pw}" stroke="#3B342B" stroke-width="1" ${i < 4 ? 'stroke-dasharray="1 3"' : ""}/>`; }
  g += `<text x="${padL - 6}" y="${padT + 5}" text-anchor="end">${allPct ? "100%" : fmt(cmax)}</text><text x="${padL - 6}" y="${padT + ph / 2 + 5}" text-anchor="end">${allPct ? "50%" : fmt(cmax / 2)}</text><text x="${padL - 6}" y="${padT + ph + 5}" text-anchor="end">0</text>`;
  if (padR > 8) g += `<text x="${W - padR + 6}" y="${padT + 4}">100%</text><text x="${W - padR + 6}" y="${padT + ph / 2 + 4}">50%</text><text x="${W - padR + 6}" y="${padT + ph + 4}">0%</text>`;
  g += `<text class="ax" x="${padL}" y="${H - 3}">earlier</text><text class="ax" x="${padL + pw}" y="${H - 3}" text-anchor="end">now</text>`;
  for (const s of ser) {
    const st = lineStyle(s), Y = s.unit === "%" ? Yp : Yc;
    g += `<path d="${s.v.map((v, i) => (i ? "L" : "M") + X(i).toFixed(1) + " " + Y(v).toFixed(1)).join("")}" fill="none" stroke="${st.col}" stroke-width="${st.w}" stroke-dasharray="${st.dash}" stroke-linejoin="round" stroke-linecap="${st.dash.startsWith("1.5") ? "round" : "butt"}"/>`;
  }
  for (const m of opts.pins || []) { const x = X(Math.round(m.at * (n - 1))); g += `<path d="M${x} ${padT - 4}v${ph + 4}" stroke="${m.sel ? "#EFE7D6" : "#70685C"}" stroke-width="1"/><circle cx="${x}" cy="${padT - 10}" r="7.5" fill="${m.sel ? "#EFE7D6" : "#2B261F"}" stroke="${m.sel ? "#EFE7D6" : "#70685C"}"/><text x="${x}" y="${padT - 6}" text-anchor="middle" style="font:600 12px Plex;fill:${m.sel ? "#17130E" : "#EFE7D6"}">${m.n}</text>`; }
  const ci = opts.cross;
  if (ci != null && n) {
    const x = X(ci);
    g += `<path d="M${x} ${padT}v${ph}" stroke="#EFE7D6" stroke-width="1"/>`;
    for (const s of ser) { const st = lineStyle(s), Y = s.unit === "%" ? Yp : Yc; g += `<circle cx="${x}" cy="${Y(s.v[ci])}" r="3.5" fill="#14110E" stroke="${st.col}" stroke-width="2"/>`; }
  }
  box.innerHTML = `<svg viewBox="0 0 ${W} ${H}">${g}</svg>`;
  if (ci != null && n && !opts.quiet) {
    const x = X(ci), left = x > W * 0.6;
    box.append(el(`<div class="readout" style="${left ? `right:${W - x + 10}px` : `left:${x + 10}px`};top:${padT + 4}px"><div class="t">${ci === n - 1 ? "Now" : `${n - 1 - ci} readings ago`}</div>${ser.map(s => `<div class="r"><span>${swatch(s).replace("<svg", '<svg style="width:18px;height:8px;margin-right:6px"')}${s.name}</span><span class="num">${s.v[ci]}${s.unit === "%" ? "%" : ""}</span></div>`).join("")}</div>`));
  }
}
let HKEYS = ["black_population", "red_population", "black_health", "black_eaten"];
const logPins = sel => LOG.length > 1 ? LOG.map((e, i) => ({ at: e.at, n: i + 1, sel: i === sel })).filter((p, i, l) => p.sel || !l.some((q, j) => j < i && Math.abs(q.at - p.at) < 0.06)) : null;
// ---------------- the map: where things are, which scent is shown, where to jump ----------------
function yardMini(cw, ch) {
  const sh = ch, W = 12 * cw + 16 * sh, H = 16 * ch, Y = ST.yard, home = Y.active_patch;
  let g = "";
  for (const p of Y.patches) {
    const x = 16 * sh + p.x * cw - p.y * sh, y = p.y * ch, b = Y.black_populations[p.x][p.y], r = Y.red_populations[p.x][p.y];
    const fill = b && r ? "#F2553D" : b ? "#EFE7D6" : r ? "#F2553D" : isHousePatch(p) ? "#5d5445" : "#3B342B";
    g += `<path d="M${x} ${y}h${cw - 1}l${-sh} ${ch - 1}h${-(cw - 1)}z" fill="${fill}"/>`;
    if (b && r) g += `<path d="M${x} ${y}h${(cw - 1) / 2}l${-sh} ${ch - 1}h${-(cw - 1) / 2}z" fill="#EFE7D6"/>`;
  }
  const hx = 16 * sh + home[0] * cw - home[1] * sh, hy = home[1] * ch;
  g += `<path d="M${hx - 1} ${hy - 1}h${cw + 1}l${-sh} ${ch + 1}h${-(cw + 1)}z" fill="none" stroke="#FFC21A" stroke-width="1.5"/>`;
  return `<svg viewBox="-1 -1 ${W + 2} ${H + 2}" width="${W + 2}" height="${H + 2}">${g}</svg>`;
}
function scentList() {
  const row = (key, name, who) => `<button class="srow ${(LENS || "") === key ? "on" : ""}" data-lens="${key}"><i class="radio"></i>${who === "b" ? BLACK_SW : who === "r" ? RED_SW : ""}${esc(name)}</button>`;
  return `<div class="scents"><span class="lbl bluec">Scent</span>${row("", TXT.off, "")}${LENSES.map(l => row(l.key, l.name, l.who)).join("")}</div>`;
}
function finders() {
  const f = (id, name, ok, title) => `<button class="hbtn" data-find="${id}" ${ok ? "" : "disabled"} title="${esc(title)}">${name}</button>`;
  return `<span class="lbl dimc">Find</span>${f("bq", "Black queen", !!D.queen.black, TXT.goto[2])}${f("rq", "Red queen", !!D.queen.red, TXT.goto[3])}${f("sp", "Spider", !!D.spider, TXT.goto[1])}`;
}
function mapFacts() {
  const sp = D.spider;
  return `<div class="mfacts"><span><i class="fdot"></i>Food on the surface <b class="num">${fmt(ST.world.surface_food)}</b></span><span>Rain <b class="num ${D.raining ? "bluec" : ""}">${D.raining ? "now" : "none"}</b></span></div>`;
}
