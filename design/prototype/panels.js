// The panels (one at a time, docked at the right; the view gives way and nothing overlaps),
// the menu and the end screens.
"use strict";

const panelHead = (title, extra = "") => `<header><h2>${title}</h2><span class="sp"></span>${extra}<button class="btn" data-close>Close<kbd>Esc</kbd></button></header>`;
function scoreBlock(compact) {
  if (GAME === "experimental") return `<div class="voice" style="font-size:18px;color:var(--muted)">${esc(C.score[17] + " " + C.score[18])}</div>`;
  const s = ST.score, hd = C.bitmapText["13000"].split("\n");       // STATUS, COLONY, ..., UNIVERSE, ...
  const comp = i => `<div class="comp"><span>${D.scoreNames[i]}</span><span class="num">${s.components[i]}</span><div class="bar"><i style="width:${s.components[i]}%"></i></div></div>`;
  return `<div class="score"><div class="tot"><span class="lbl">Score</span><span class="num">${fmt(s.total)}</span></div><div><span class="lbl">Rating so far</span><div class="rate voice">${esc(s.rating)}</div></div></div>
    <div class="rowh"><h3>What the score is made of</h3><span class="sp"></span><span class="sublbl">each part out of 100</span></div>
    <div class="comps"><h3>${cap1(hd[1])}</h3><h3>${cap1(hd[6])}</h3>${[0, 4, 1, 5, 2, 6, 3, 7].map(comp).join("")}</div>`;
}

// ---- records: two small charts, one per unit, and what the marker reads ----
function panelRecords(compact) {
  const node = el(`<div class="bay ui">${panelHead("Records")}
    <div class="scroll"><div class="rowh"><h3>${esc(C.menus[0][2][4])}${D.histN > 1 ? ` · the last ${D.histN} readings` : ""}</h3><span class="sp"></span><span class="sublbl" data-count></span></div>
      <div class="chips">${D.hist.map(s => `<button class="chip check ${HKEYS.includes(s.key) ? "on" : ""}" data-k="${s.key}"><i class="cbx">${ic("check")}</i>${swatch(s)}${s.name}</button>`).join("")}</div>
      <div class="rec"><div class="rec-plots"><div class="rp"><span class="lbl">Ants and food</span><div class="plot" data-u="n"></div></div><div class="rp"><span class="lbl">Health</span><div class="plot" data-u="%"></div></div></div>
        <div class="thennow"></div></div>
      ${scoreBlock(compact)}
    </div></div>`);
  let cross = Math.round((D.histN - 1) * 0.74);
  const draw = () => {
    const ser = D.hist.filter(s => HKEYS.includes(s.key));
    for (const u of ["n", "%"]) { const keys = ser.filter(s => (s.unit === "%") === (u === "%")).map(s => s.key), box = $(`.plot[data-u="${u}"]`, node); box.parentNode.style.display = keys.length ? "" : "none"; if (keys.length) renderPlot(box, keys, { cross, quiet: true }); }
    $("[data-count]", node).textContent = `${HKEYS.length} of 4 shown`;
    const n = D.histN, back = n - 1 - cross;
    $(".thennow", node).innerHTML = `<div class="tn-h"><span class="lbl">At the marker</span><span>${back ? `${back} readings ago` : "now"}</span></div>
      <div class="tn-r hd"><span></span><b>then</b><b>now</b></div>${ser.map(s => `<div class="tn-r"><span>${swatch(s)}${s.name}</span><b class="num">${s.v[cross]}${s.unit === "%" ? "%" : ""}</b><b class="num dimc">${s.v[n - 1]}${s.unit === "%" ? "%" : ""}</b></div>`).join("")}
      <div class="tn-f">Move the pointer over a chart to read another moment.</div>`;
  };
  node._draw = draw;
  $$(".chip", node).forEach(b => b.onclick = () => {
    const k = b.dataset.k;
    if (HKEYS.includes(k)) HKEYS = HKEYS.filter(x => x !== k); else { HKEYS.push(k); if (HKEYS.length > 4) HKEYS.shift(); }
    $$(".chip", node).forEach(x => x.classList.toggle("on", HKEYS.includes(x.dataset.k))); draw();
  });
  $$(".plot", node).forEach(plot => plot.onpointermove = e => { const r = plot.getBoundingClientRect(), W = plot.clientWidth; cross = Math.round(clamp(((e.clientX - r.left) * W / r.width - 40) / (W - 48), 0, 1) * (D.histN - 1)); draw(); });
  return node;
}

// ---- the colony: Behavior and Caste, each once, and the census ----
function panelColony(compact) {
  const names = C.bitmapText["14002"].split("\n");
  const rows = [["Brood", "brood", "nest", ROW.egg], [names[1], "workers", "surface", ROW.worker], [names[2], "soldiers", "surface", ROW.soldier], [names[3], "males", "surface", ROW.male], [names[4], "newQueens", "surface", ROW.newQueen], [names[5], "queens", "nest", ROW.queenHead]];
  const mx = Math.max(1, ...rows.map(r => Math.max(BL.castes[r[1]], RD.castes[r[1]])));
  const k = fitK(16, 16, 32, 32);
  const why = { behavior: "What your ants do with their day.", caste: "What the queen's eggs grow into. Breeders are needed for new queens." };
  const tri = kind => `<div class="tbig ${V.drag === kind ? "focus" : ""}" data-kind="${kind}"><div class="bh"><h3>${esc(TRI[kind].title)}</h3><span class="sp"></span>${triSeg(kind)}</div><div class="tb-why">${why[kind]}</div><div class="tri-wrap"></div>${presetChips(kind)}</div>`;
  const node = el(`<div class="bay ui">${panelHead("Colony")}
    <div class="scroll">${triKey}<div class="tri2 ${compact ? "cols" : ""}">${tri("behavior")}${tri("caste")}</div>
      <div><div class="rowh"><h3>Census · in this patch</h3><span class="sp"></span><span class="hpop">${BLACK_SW}Black <b class="num">${fmt(BL.population)}</b></span><span class="hpop redc">${RED_SW}Red <b class="num">${fmt(RD.population)}</b></span></div>
      <div class="cgrid">${rows.map(([n, key, wh, row]) => { const none = !BL.castes[key] && !RD.castes[key]; return `<div class="cg l ${none ? "none" : ""}">${spriteChip(wh, "black", row, k, wh === "nest" ? 2 : "E")}<span class="num">${BL.castes[key]}</span><div class="trk"><i style="width:${BL.castes[key] / mx * 100}%"></i></div></div><div class="cl ${none ? "none" : ""}">${esc(n)}</div><div class="cg r ${none ? "none" : ""}"><div class="trk"><i style="width:${RD.castes[key] / mx * 100}%"></i></div><span class="num redc">${RD.castes[key]}</span>${spriteChip(wh, "red", row, k, wh === "nest" ? 2 : "W")}</div>`; }).join("")}
        <div class="cg l"><span class="num">${BL.health}</span><div class="bar"><i style="width:${BL.health}%"></i></div></div><div class="cl" title="The colony's health, 0 to 100: how well fed it is">Health, of 100</div><div class="cg r"><div class="bar red"><i style="width:${RD.health}%"></i></div><span class="num redc">${RD.health}</span></div></div></div>
    </div></div>`);
  node._draw = () => $$(".tbig", node).forEach(b => { const kind = b.dataset.kind, f = () => drawTri($(".tri-wrap", b), kind, { big: !compact, under: compact }); TRIVIEWS[kind].push(f); f(); });
  wireTriSeg(node);
  return node;
}

// ---- messages ----
let LOG_SEL = V.scene === "log" ? 3 : 0;
function panelLog(compact) {
  const who = { me: `<i class="sw-y"></i>You`, colony: `${BLACK_SW}Colony`, red: `${RED_SW}Red`, none: "" };
  const facts = e => e.who === "red" ? [["Red ants on the surface", ST.ants.surface.filter(a => a && a.colony === "red").length], ["Black " + C.bitmapText["14002"].split("\n")[2].toLowerCase(), BL.castes.soldiers]]
    : e.who === "me" ? [["Your health", P.health], ["Eats below", P.warning_health]] : [["Colony health", BL.health], ["Food in the nest", BL.food]];
  const acts = e => `<button class="btn primary" data-showme>${ic("target")}Show me</button>${e.who === "colony" ? `<button class="btn" data-bay="colony">Set behavior</button>` : ""}<button class="btn" data-card="${e.who === "red" ? 145 : e.who === "me" ? 141 : 146}">${ic("book")}Guide</button>`;
  const row = (e, i) => {
    const sel = i === LOG_SEL, d = e.detail, pa = d && d.picture && ART[d.picture];
    return `<div class="lrow ${sel ? "sel" : ""} ${e.who}" data-log="${i}"><span class="ln num">${i + 1}</span><span class="lw">${who[e.who]}</span><span class="voice">${esc(e.text)}</span><span class="lago">${e.ago}</span>
      ${sel ? `<div class="ldet">${pa ? `<div class="lpic2">${art(d.picture, fitK(pa.width, pa.height, 120, 90))}</div>` : ""}<div class="lfacts">${d ? `<p>${esc(d.text)}</p>` : ""}${facts(e).map(([n, v]) => `<div><span>${n}</span><b class="num">${v}</b></div>`).join("")}</div>
        <div class="lact">${acts(e)}<span class="sp"></span><span class="sublbl">${compact ? "" : `Pin ${i + 1} on the line above`}</span></div></div>` : ""}</div>`;
  };
  const warn = LOG.filter(e => C.warnings.includes(e.text)).length;
  const node = el(`<div class="bay ui">${panelHead(esc(C.menus[0][4][4]), `<div class="seg small"><button class="on">All ${LOG.length}</button><button>Warnings ${warn}</button></div>`)}
    <div class="scroll">${D.histN > 2 ? `<div class="logplot plot"></div>` : ""}<div class="loglist">${LOG.map(row).join("") || `<div class="voice" style="color:var(--muted);font-size:18px">Nothing has been said yet.</div>`}</div></div>
    <div class="bayfoot"><div class="set" style="min-height:0;gap:10px"><i class="sw ${ST.options.feedback ? "on" : ""}"></i><span>Advice from the colony</span></div><span class="sp"></span><button class="btn">Clear the list</button></div></div>`);
  node._draw = () => { const p = $(".logplot", node); if (p) renderPlot(p, ["black_population", "red_population"], { pins: logPins(LOG_SEL) }); };
  return node;
}

// ---- field guide ----
function cardBody(id, openGloss) {
  const card = C.cards[id]; let text = card.text.trim();
  const gl = card.links.filter(l => l.kind === "glossary" && l.start != null).sort((a, b) => a.start - b.start);
  let html = "", at = 0, first = true, opened = null;
  for (const l of gl) {
    if (l.start < at) continue;
    const m = /^[A-Za-z]+/.exec(text.slice(l.start)); if (!m) continue;
    const open = openGloss && first; if (open) opened = l.target; first = false;
    html += esc(text.slice(at, l.start)) + `<a class="${open ? "open" : ""}" data-gloss="${l.target}">${esc(m[0])}</a>`; at = l.start + m[0].length;
  }
  html += esc(text.slice(at));
  return { card, html, opened };
}
function panelGuide(compact, id = 139) {
  const { card, html, opened } = cardBody(id, true);
  const picture = card.pictures.find(p => p.path && !p.text && p.record !== 21004) || card.pictures.find(p => p.path && p.record !== 21004 && p.record !== 400);
  const a = picture && ART[picture.path];
  const m = BL.population_by_mode, cs = BL.castes, cn = C.bitmapText["14002"].split("\n");
  const live = id === 139 ? [[cn[1], cs.workers], [cn[2], cs.soldiers], [cn[3], cs.males], [cn[4], cs.newQueens], [cn[5], cs.queens]]
    : id === 146 ? TRI.behavior.corners.map((n, i) => [n, m[i]]) : null;
  const liveHTML = live ? `<div class="live"><span class="lbl">In your colony now</span>${live.map(([n, v]) => `<div><span class="num">${v}</span><span>${esc(n)}</span></div>`).join("")}</div>` : "";
  const links = card.links.filter(l => l.kind === "card" && l.target !== 128);
  const g = opened && C.glossary[opened], gi = g ? g.indexOf(" - ") : -1;
  const node = el(`<div class="bay ui">${panelHead("Field guide", `<button class="btn" data-card="128">${ic("list")}Contents</button><button class="btn" title="Every word the guide explains">Glossary</button>`)}
    <div class="scroll"><div class="guide">
      <div class="crumbs"><a data-card="128">${esc(C.cards[128].title)}</a><span>›</span><span>${esc(card.title)}</span><span class="sp"></span><span class="from">You asked for help on your ant (key 0)</span></div>
      <h1>${esc(card.title)}</h1>
      ${a ? `<figure class="plate wide">${art(picture.path, fitK(a.width, a.height, compact ? 520 : 700, compact ? 200 : 300))}</figure>` : ""}
      <div class="txt">${html}</div>
      ${g ? `<div class="gloss"><b>${esc(g.slice(0, gi))}</b>${esc(g.slice(gi))}</div>` : ""}
      ${liveHTML}
      ${links.length ? `<h3>Read next</h3><div class="links">${links.map(l => `<button data-card="${l.target}">${esc(l.title)}${ic("go")}</button>`).join("")}</div>` : ""}
    </div></div></div>`);
  $$("[data-gloss]", node).forEach(x => x.onclick = () => { const t = C.glossary[x.dataset.gloss], i = t.indexOf(" - "); let gb = $(".gloss", node); if (gb) gb.innerHTML = `<b>${esc(t.slice(0, i))}</b>${esc(t.slice(i))}`; $$("[data-gloss]", node).forEach(y => y.classList.toggle("open", y === x)); });
  return node;
}

// ---- paused: saving and loading first; settings and the one key reference after them ----
function thumb(stateName, kind, w, h) {
  const s = K.state(stateName);
  if (kind === "yard") return `background-image:url('${s.images.yard}');background-position:-${218 - w / 2}px -${77 - h / 2}px`;
  const key = s.player.planeName === "surface" ? "world-surface" : "world-" + s.player.planeName;
  const x = clamp(s.player.x * 16 + 8 - w / 2, 0, 2048), y = clamp(s.player.y * 16 + 8 - h / 2, 0, 1024);
  return `background-image:url('${s.images[key]}');background-position:-${Math.round(x)}px -${Math.round(y)}px`;
}
const SAVES = [
  { state: "brood", kind: "world", when: "Today, 20:14" },
  { state: "house", kind: "yard", when: "Yesterday, 22:40" },
  { state: "fight", kind: "world", when: "9 December, 18:05" },
];
function saveLine(sv) {
  const s = K.state(sv.state), bl = s.yard.patches.filter(p => p.holder === "black" || p.holder === "contested");
  const name = C.names.games[s.game.type], house = bl.filter(p => p.features.includes("house")).length;
  const sub = s.game.type === 2 ? `${bl.length} of ${s.yard.patches.length} patches, ${house} in the house` : `Black ${s.colonies.black.population} ants, red ${s.colonies.red.population}`;
  return { name, sub, rating: s.game.type === 3 ? "" : s.score.rating, score: s.game.type === 3 ? null : s.score.total, patches: bl.length, house, total: s.yard.patches.length };
}
const KEYREF = [
  ["Your ant", [["lmb", "Do what the pointer says"], ["E", "Eat"], ["Space", "Pick up or drop"], ["Home", "Back to your ant"], ["A", "Alarm scent"], ["X", "Exchange"], ["0", "Help on your ant"]]],
  ["Followers", [["1", "Recruit 5"], ["2", "Recruit 10"], ["Shift 2", "Recruit all"], ["3", "Release half"], ["4", "Release all"]]],
  ["Looking", [["F1", TXT.views[5]], ["F2", cap1(TXT.views[6])], ["F3", cap1(TXT.views[7])], ["F4", TXT.views[0]], ["Wheel", "Zoom"], ["S", "Next scent"]]],
  ["Colony and time", [["Tab", "Colony"], ["R", "Records"], ["L", "Messages"], ["G", "Field guide"], ["M", "Mating flight"], ["P", "Pause"], ["− +", "Slower, faster"]]],
];
function panelPause(compact) {
  const opt = C.menus[0][4], O = ST.options;            // AutoTrack, Music, Sound Effects, Events, Messages, Silly
  const vals = [O.auto_center, O.music, O.sound_effects, O.event_dialogs, O.feedback, O.silly_sounds];
  const label = [opt[0], opt[1], opt[2], opt[3], opt[4], "Ant chatter"];
  const hint = ["The view follows your ant", "", "", "Story moments show their picture", "Advice from the colony", `${opt[5]}: ants, eggs and the spider speak their minds`];
  const mine = `${esc(GAME_NAME)} · ${GAME === "full" ? `${D.yard.black + D.yard.contested} black colonies` : `black ${BL.population} ants, red ${RD.population}`}`;
  const tw = compact ? 80 : 96, th = compact ? 45 : 54;
  const row = (sv, i) => { const L = saveLine(sv); return `<div class="save ${i === 0 ? "sel" : ""}"><div class="thumb" style="width:${tw}px;height:${th}px;${thumb(sv.state, sv.kind, tw, th)}"></div><div class="sv-t"><div class="t1">${esc(L.name)}<span class="when">${sv.when}</span></div><div class="t2">${L.sub}</div><div class="t2">${L.score == null ? esc(C.score[17]) : `<span class="voice">${esc(L.rating)}</span> · ${compact ? "" : "score "}<b class="num">${fmt(L.score)}</b>`}</div></div>
    ${i === 0 ? "" : `<div class="sv-b"><button class="btn">Save over</button><button class="btn">Load</button></div>`}
    ${i === 0 ? `<div class="confirm">${ic("warn")}<span>Replace this save with the game you are playing?</span><span class="sp"></span><button class="btn">Keep it</button><button class="btn primary">Replace</button></div>` : ""}</div>`; };
  const mk = window.MAINK || 3;
  const settings = `<h3>Settings</h3>
      <div class="sets">${label.map((o, i) => `<div class="set"><span>${esc(o)}${hint[i] && !compact ? `<small>${hint[i]}</small>` : ""}</span><i class="sw ${vals[i] ? "on" : ""}"></i></div>`).join("")}
        <div class="set wide"><span>World scale${compact ? "" : "<small>Screen pixels per art pixel</small>"}</span><div class="seg small">${[2, 3, 4, 5, 6].map(v => `<button class="${v === mk ? "on" : ""}">${v}×</button>`).join("")}</div></div>
        <div class="set wide"><span>Interface scale${compact ? "" : "<small>Chosen from your screen; text and controls only</small>"}</span><div class="seg small">${[100, 125, 150, 200].map(p => `<button class="${Math.round(UIS * 100) === p ? "on" : ""}">${p}%</button>`).join("")}</div></div>
      </div>
      <h3>Keys</h3>
      <div class="keyref">${KEYREF.map(([t, l]) => `<div><span class="lbl">${t}</span>${l.map(([k, n]) => `<div class="kr">${mouseGlyph(k)}<span>${esc(n)}</span></div>`).join("")}</div>`).join("")}</div>`;
  return el(`<div class="bay ui pause"><header><h2>${esc(C.prompts[2])}</h2><span class="sp"></span><button class="btn primary" data-close>${ic("play")}Resume<kbd>P</kbd></button></header>
    <div class="scroll">
      <h3>Save or load</h3>
      <div class="saves"><div class="save new"><div class="thumb" style="width:${tw}px;height:${compact ? 36 : 44}px">${ic("plus")}</div><div class="sv-t"><div class="t1">Save as a new game</div><div class="t2">${mine}</div></div><div class="sv-b"><button class="btn">${ic("save")}Save</button></div></div>
      ${SAVES.map(row).join("")}</div>
      ${settings}
    </div>
    <div class="bayfoot"><button class="btn">New game</button><button class="btn" data-card="128">${ic("book")}Field guide</button><span class="sp"></span><button class="btn">Leave to the menu</button></div></div>`);
}

// ---------------- a world behind the menu and the end screens ----------------
function backdrop(stateName, kind, W, H, focus) {
  const s = K.state(stateName), k = Math.max(2, Math.round(H / 400));
  if (kind === "yard") { const kk = Math.max(2, Math.ceil(W / 513)); return `<div class="backdrop px" style="background-image:url('${s.images.yard}');background-size:${513 * kk}px auto;background-position:50% 40%"></div>`; }
  const fx = focus ? focus.x : 64, fy = focus ? focus.y : 32;
  const x = clamp(Math.round((fx + 0.5) * 16 * k - W * 0.6), 0, Math.max(0, 2048 * k - W)), y = clamp(Math.round((fy + 0.5) * 16 * k - H / 2), 0, Math.max(0, 1024 * k - H));
  const layer = n => `<div class="px" style="position:absolute;inset:0;background:url('${s.images[n]}') -${x}px -${y}px/${2048 * k}px ${1024 * k}px"></div>`;
  return `<div class="backdrop">${layer("world-surface-ground")}${layer("world-surface-actors")}</div>`;
}

// ---------------- menu ----------------
function screenMenu(root, W, H) {
  const LW = W / UIS, LH = H / UIS, compact = LW < 1600 || LH < 860;
  const k = Math.max(1, Math.min(Math.floor(W * 0.34 / 512), Math.floor(H * 0.56 / 372)));
  const gp = [[5, 25], [175, 25], [101, 94], [5, 163]], gk = fitK(63, 63, compact ? 63 : 126, compact ? 63 : 126);
  const keys = ["T", "Q", "F", "E"], bt = C.bitmapText["2500"].split("\n");   // SELECT A GAME, name, line, name, line ...
  const voice = [bt[2], bt[4], bt[6], bt[8]];
  const more = ["56 short lessons in six chapters", "One patch of yard, one red queen to kill", `${D.yard.yardTiles + D.yard.houseTiles} patches: ${D.yard.yardTiles} of yard, ${D.yard.houseTiles} of house`, "No goal and no score"];
  const card = i => `<button class="gcard ${i === 0 ? "hot" : ""}"><div class="gpic" style="zoom:calc(1/var(--S));width:${63 * gk}px;height:${63 * gk}px;background-image:url('${K.url(picPath(2500))}');background-size:${320 * gk}px ${256 * gk}px;background-position:-${(gp[i][0] + 1) * gk}px -${(gp[i][1] + 1) * gk}px"></div>
    <div class="gtxt"><div class="gt">${esc(C.names.games[i])}<kbd>${keys[i]}</kbd></div><div class="gs voice">${esc(voice[i])}</div><div class="gd">${more[i]}</div></div></button>`;
  const sv = SAVES[1], L = saveLine(sv);
  const tw = compact ? 176 : 256, th = compact ? 99 : 144;
  const stat = (n, v) => `<div><span class="lbl">${n}</span><b>${v}</b></div>`;
  root.append(el(`<div class="menu ${compact ? "compact" : ""}">${backdrop("quick-late", "world", W, H, D.holes.black)}<div class="shade"></div>
    <div class="m-left">
      <div class="m-logo"><i class="fade"></i><div class="px" style="width:${510 * k}px;height:${171 * k}px;background:url('${K.url(picPath(2000))}') -${k}px -${k}px/${512 * k}px ${172 * k}px"></div>
      <div class="px" style="width:${510 * k}px;height:${199 * k}px;background:url('${K.url(picPath(2001))}') -${k}px 0/${512 * k}px ${200 * k}px"></div></div>
      <div class="m-links ui"><button>${ic("save")}Load a game<kbd>L</kbd></button><button>${ic("book")}Field guide<kbd>G</kbd></button><button>${ic("gear")}Settings<kbd>S</kbd></button><button>Credits</button><button>Quit<kbd>Esc</kbd></button></div>
      <div class="m-by ui">${esc(C.bitmapText["3001"].replace("\n", " · "))}</div>
    </div>
    <div class="m-right ui">
      <h3>Continue</h3>
      <div class="cont"><div class="thumb" style="width:${tw}px;height:${th}px;${thumb(sv.state, "yard", tw, th)}"></div>
        <div class="c-main"><div class="t1">${esc(L.name)}</div><div class="t2">You are a worker in the black nest · saved ${sv.when.toLowerCase()}</div>
          <div class="c-stats">${stat("Patches held", `${L.patches} of ${L.total}`)}${stat("In the house", `${L.house} of ${HOUSE_GOAL} needed`)}${stat("Score", fmt(L.score))}${stat("Rating", `<span class="voice">${esc(L.rating)}</span>`)}</div></div>
        <button class="btn primary big">${ic("play")}Continue<kbd>Enter</kbd></button></div>
      <h3>${esc(cap1(bt[0]))}</h3>
      <div class="games">${[0, 1, 2, 3].map(card).join("")}</div>
    </div></div>`));
}

// ---------------- the end of a game: victory and defeat ----------------
function screenDebrief(root, W, H) {
  const won = V.won, compact = W / UIS < 1600;
  const s = ST.score, full = GAME === "full";
  const picId = won ? 16200 : 9100, a = ART[picPath(picId)];
  const k = Math.max(1, Math.min(Math.floor((W * (compact ? 0.4 : 0.46)) / a.width), Math.floor((H * 0.74) / a.height)));
  const sw = Math.max(Math.round(W * (compact ? 0.4 : 0.44)), a.width * k + Math.round(64 * UIS));
  const say = won ? (full ? C.endGame.full_game_won.text : C.endGame.defeated_reds.text) : (full ? C.endGame.no_black_breeders.text : C.endGame.defeated_by_reds.text);
  const how = won ? sentence(C.endGame.humans_driven_out.text) : BL.castes.queens === 0 ? sentence(C.messages.black_queen_died.text) : "";
  const keys = full ? ["black_population", "black_expired", "black_eaten"] : ["black_population", "red_population", "black_eaten"];   // counts only: one axis
  // staged: the lost game's state has an empty history (its patch was already dead), so the defeat
  // view draws a decline in its place to show where the chart goes
  if (!won && D.histN > 2 && D.hist.filter(x => keys.includes(x.key)).every(x => Math.max(...x.v) === 0)) {
    const n = D.histN, f = { black_population: t => 46 * Math.pow(1 - t, 1.6) + (t < 0.5 ? 6 * Math.sin(t * 19) : 0), black_expired: t => 30 * t * t, black_eaten: t => 22 * Math.sqrt(t), red_population: t => 20 + 40 * t };
    for (const x of D.hist) if (f[x.key]) x.v = x.v.map((_, i) => Math.max(0, Math.round(f[x.key](i / (n - 1)))));
  }
  const plotIt = D.histN > 2;
  const sign = won && full ? `<img class="px sign" src="${K.url(picPath(1260))}" style="width:${54 * k}px;height:${37 * k}px;right:${4 * k}px;bottom:${4 * k}px">` : "";
  const comp = i => `<div class="comp"><span>${D.scoreNames[i]}</span><span class="num">${s.components[i]}</span><div class="bar"><i style="width:${s.components[i]}%"></i></div></div>`;
  const node = el(`<div class="debrief ${won ? "won" : "lost"}">${backdrop(Q.get("state") || V.state, full ? "yard" : "world", W, H, D.holes.black)}<div class="shade"></div>
    <div class="d-card" style="grid-template-columns:${sw}px 1fr">
    <div class="stage"><figure class="matte"><div class="frame2" style="position:relative"><img class="px" src="${K.url(picPath(picId))}" style="width:${a.width * k}px;height:${a.height * k}px;display:block">${sign}</div>
      ${how ? `<figcaption class="voice ui" style="max-width:${a.width * k / UIS}px">${esc(how)}</figcaption>` : ""}</figure></div>
    <div class="rep ui ${compact ? "compact" : ""}">
      <div class="out lbl" style="color:${won ? "var(--bone)" : "var(--red)"}">${esc(GAME_NAME)} · ${won ? "won" : "lost"}</div>
      <div><span class="lbl">${esc(cap1(C.bitmapText["16100"].split("\n")[2]))}</span><div class="rating">${esc(s.rating)}</div></div>
      <div class="say voice">${esc(sentence(say))}</div>
      <div class="dsrow"><div><span class="lbl">Final score</span><span class="num big">${fmt(s.total)}</span></div>
        <div><span class="lbl">Colonies started</span><span class="num mid">${s.black.colonies_started}</span></div><div><span class="lbl">Eggs laid</span><span class="num mid">${s.black_eggs_laid}</span></div><div><span class="lbl">Tunnel dug</span><span class="num mid">${s.black.tiles_dug}</span></div><div><span class="lbl">Ants lost</span><span class="num mid">${s.black.ants_eaten + s.black.ants_expired + s.black.ants_killed}</span></div></div>
      <div><div class="rowh" style="margin-bottom:6px"><span class="lbl">What the score is made of</span><span class="sp"></span><span class="sublbl">each part out of 100</span></div><div class="comps">${[0, 1, 2, 3, 4, 5, 6, 7].map(comp).join("")}</div></div>
      ${plotIt ? `<div><h3 class="lbl" style="margin-bottom:6px">The game as it went, the last ${D.histN} readings in your patch</h3>
        <div class="dplot plot"></div>
        <div class="chips" style="margin-top:8px">${D.hist.filter(x => keys.includes(x.key)).map(x => `<span class="chip on">${swatch(x)}${x.name}</span>`).join("")}</div></div>` : ""}
      <div class="acts">${won ? `<button class="btn primary big">${full ? "Look at the property" : "Look at the patch"}<kbd>Enter</kbd></button><button class="btn big">Play again</button>` : `<button class="btn primary big">Try again<kbd>Enter</kbd></button><button class="btn big">${full ? "Look at the property" : "Look at the patch"}</button>`}<button class="btn big">Choose another game</button></div>
    </div></div></div>`);
  root.append(node);
  if (plotIt) renderPlot($(".dplot", node), keys, {});
}
