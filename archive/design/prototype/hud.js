// What lies on and under the world in play: the one-line strip (your ant, orders, the colony at a
// glance), the previews of the other views, the map, the Experimental tool tray and the lesson.
"use strict";

// ---------------- your ant ----------------
const antRow = () => ({ "Food": ROW.workerFood, "Egg": ROW.workerEgg, "Dirt": ROW.workerDirt }[D.carry] ?? (P.casteName === "Soldier" ? ROW.soldier : /Queen/.test(P.casteName) ? ROW.newQueen : ROW.worker));
// ok; hungry: at or below the health where the ant eats what it picks up; low: the game's own warning.
const healthState = () => D.advice.crit || P.health <= 20 ? "low" : P.health <= P.warning_health ? "hungry" : "ok";
function antCard(compact) {
  const hs = healthState(), nest = D.me.plane !== "surface", k = fitK(16, 16, compact ? 34 : 40, compact ? 34 : 40);
  const carry = D.carry === "Nothing" ? "carrying nothing" : "carrying " + (D.carry === "Egg" ? "an egg" : D.carry.toLowerCase());
  const note = hs === "low" ? "Find food" : hs === "hungry" ? "eats what it picks up" : `eats below ${P.warning_health}`;
  return `<div class="antcard ${hs}" data-find="me" title="Your ant. Below ${P.warning_health} health it eats the food it picks up instead of carrying it. Click: ${esc(TXT.goto[0])} (Home)">
    <div class="ac-ring"><span class="ac-pt" style="background:url('${groundTile(nest)}') 0 0/${16 * k / UIS}px">${art(spritePath(nest ? "nest" : "surface", "yellow", antRow(), "E"), k)}</span></div>
    <div class="ac-num"><b class="num">${P.health}</b><span>health</span></div>
    <div class="ac-main">
      <div class="ac-top"><b>${esc(P.casteName || "Worker")}</b><span>${carry}</span></div>
      <div class="ac-bar"><i style="width:${P.health}%"></i><b style="left:${P.warning_health}%"></b></div>
      <div class="ac-note"><span style="margin-left:${hs === "ok" ? `calc(${P.warning_health}% - 4px)` : "0"}">${hs === "ok" ? "▴ " : ""}${note}</span></div>
    </div></div>`;
}
// An order: the word on the button, its key on a separate cap under it, and one sentence that the
// tooltip shows. A disabled order's tooltip says why.
const TIPS = {};
function ord(id, label, key, tip, o = {}) {
  TIPS[id] = { text: o.off && o.why ? `${tip} ${o.why}` : tip, key, off: !!o.off };
  return `<span class="ordw" data-ord="${id}"><button class="ord ${o.off ? "off" : ""} ${o.on ? "on" : ""}" title="${esc(TIPS[id].text)} (${key})">${label}</button><span class="okey">${key}</span></span>`;
}
const folGlyph = `<svg class="folg" viewBox="0 0 14 14"><path d="M1 5V1h4M9 1h4v4M13 9v4H9M5 13H1V9" fill="none" stroke="currentColor" stroke-width="2"/></svg>`;
function ordersHTML(compact) {
  const onSurface = D.me.plane === "surface", none = !D.followers, why = "You have no followers yet.";
  const fol = `<span class="fol ${none ? "none" : ""}" title="Ants that follow you wear this mark, in the world and on the map">${folGlyph}<b class="num">${D.followers}</b> ${D.followers === 1 ? "follower" : "followers"}</span>`;
  return `<div class="orders">${fol}<span class="olbl">Recruit</span>${ord("rec5", "+5", "1", "Call five more ants to follow you.")}${ord("rec10", "+10", "2", "Call ten more ants to follow you.")}${ord("recall", "All", "Shift 2", "Call every ant nearby to follow you.")}
    <span class="olbl">Release</span>${ord("relhalf", "Half", "3", "Send half of your followers back to their work.", { off: none, why })}${ord("relall", "All", "4", "Send all of your followers back to their work.", { off: none, why })}<span class="osep"></span>
    ${ord("alarm", compact ? "Alarm" : "Alarm scent", "A", "Lay alarm scent as you walk: black ants that smell it come to fight.", { off: !onSurface, on: !!P.drop_alarm, why: "It can only be laid on the surface." })}${SHOWN.exchange ? ord("exchange", "Exchange", "X", "Swap bodies with the ant you point at") : ""}</div>`;
}

// ---------------- the colony at a glance ----------------
function miniTri(kind) {
  const S = TS[kind], col = TASK[kind], w = 26, h = 23, A = [w / 2, 1], B = [1, h - 1], Cc = [w - 1, h - 1];
  const p = [S.set[0] * A[0] + S.set[1] * B[0] + S.set[2] * Cc[0], S.set[0] * A[1] + S.set[1] * B[1] + S.set[2] * Cc[1]];
  return `<svg class="mtri" viewBox="0 0 ${w} ${h}"><path d="M${A}L${B}L${Cc}z" fill="#2B261F" stroke="#EFE7D6" stroke-width="1.2" stroke-linejoin="round"/>${[A, B, Cc].map((c, i) => `<circle cx="${c[0]}" cy="${c[1]}" r="2.2" fill="${col[i]}"/>`).join("")}<circle cx="${p[0]}" cy="${p[1]}" r="3.4" fill="#FFC21A" stroke="#14110E" stroke-width="1.2"/></svg>`;
}
const triWords = (kind, n) => { const T = TRI[kind], S = TS[kind]; const l = T.corners.map((c, i) => [c, Math.round(S.set[i] * 100), TASK[kind][i]]).sort((a, b) => b[1] - a[1]).slice(0, n); return l.map(([c, v, col]) => `<span style="color:${col}">${esc(c)}</span> <b class="num">${v}%</b>`).join(n > 1 ? `<i class="dotsep"></i>` : ""); };
// level 1: two stacked lines (small screens); 2: mini triangles with the leading share; 3: all three shares
function colonySummary(level, open) {
  const pop = (sw, name, n, cls) => `<span class="cs-pop ${cls}">${sw}<span>${name}</span><b class="num">${fmt(n)}</b></span>`;
  const pops = `<span class="cs-pops ${level < 2 ? "stack" : ""}" title="Ants of each colony in this patch">${pop(BLACK_SW, "Black", BL.population, "")}${pop(RED_SW, "Red", RD.population, "redc")}</span>`;
  const tri = kind => `<span class="cs-tri">${miniTri(kind)}<span class="cs-w"><small>${esc(TRI[kind].title)}${TS[kind].manual ? "" : " · " + esc(TRI[kind].txt[0]).toLowerCase()}</small><span>${triWords(kind, level > 2 ? 3 : 1)}</span></span></span>`;
  const words = level < 2 ? `<span class="cs-w two"><span>${triWords("behavior", 1)}</span><span>${triWords("caste", 1)}</span></span>` : tri("behavior") + tri("caste");
  return `<button class="colsum ${open ? "open" : ""}" data-bay="colony" title="The colony: what your ants do (Behavior), what the eggs grow into (Caste) and the census (Tab)">${pops}${open ? "" : words}<span class="cs-go">${open ? "Close" : "Colony"}<kbd>Tab</kbd></span></button>`;
}

// ---------------- the strip ----------------
// o: { compact, LW, panel } - LW is the width in interface pixels
function buildStrip(o) {
  const cx = o.compact, node = el(`<footer id="strip" class="ui ${cx ? "compact" : ""}"></footer>`);
  if (GAME === "experimental") { node.innerHTML = toolTray(cx) + `<span class="sp"></span>` + colonySummary(o.LW >= 1700 ? 2 : 1, o.panel === "colony"); return node; }
  let h = antCard(cx);
  if (o.yard) h += `<button class="btn primary back" data-find="me" title="Leave the property and return to your ant">${ic("target")}Back to my ant<kbd>Home</kbd></button>`;
  else if (SHOWN.orders) h += ordersHTML(o.LW < 1500);
  h += `<span class="sp"></span>`;
  if (SHOWN.colony) h += colonySummary(o.LW >= 2100 ? 3 : o.LW >= 1560 ? 2 : 1, o.panel === "colony");
  node.innerHTML = h;
  return node;
}
// The tooltip, drawn once where a view rests the pointer on a control: one sentence and the key.
function showTip(root, id) {
  const t = TIPS[id], n = $(`[data-ord="${id}"] .ord`, root); if (!t || !n) return;
  const r = n.getBoundingClientRect(), W = innerWidth, H = innerHeight;
  const tip = el(`<div class="tip ui ${t.off ? "off" : ""}"><span>${esc(t.text)}</span><kbd>${t.key}</kbd></div>`);
  root.append(tip);
  const w = tip.getBoundingClientRect().width;
  Object.assign(tip.style, { left: clamp(r.left + r.width / 2 - w / 2, 8, W - w - 8) / UIS + "px", bottom: (H - r.top + 10 * UIS) / UIS + "px" });
  n.classList.add("hover");
  root.append(el(`<div class="tipptr ui" style="left:${(r.left + r.width * 0.55) / UIS}px;top:${(r.top + r.height * 0.5) / UIS}px">${PTR}</div>`));
}

// ---------------- Experimental: the tool tray ----------------
function toolTray(compact) {
  const names = C.names.tools, cur = ST.game.experiment_tool, icons = [5100, 5101, 5102, 5103, 5104, 5105, 5106, 5107];
  const variants = { 1: "5001", 2: "5002", 3: "5003", 4: "5004", 5: "5005", 6: "5006" };
  const says = ["Click anything to read what it is", "Build or clear walls", "Dig or fill the ground", "Add ants of either colony", "Put food down", "Paint a scent on the ground", "Remove what you click", "Go back to playing your ant"];
  const k = fitK(16, 16, 32, 32);
  const vs = variants[cur] ? C.bitmapText[variants[cur]].split("\n") : [], sub = Math.max(0, ST.game.subtypes[cur] || 0);
  const tool = i => `<button class="tool ${i === cur ? "on" : ""}" title="${esc(says[i])} (${i + 1})"><span class="t-ic">${art(picPath(icons[i]), Math.max(2, k))}</span><span class="t-tx"><span>${esc(i === 7 ? "Return" : names[i])}</span><span class="okey">${i + 1}</span></span></button>`;
  return `<div class="tray"><span class="olbl bluec">Tools</span>${[0, 1, 2, 3, 4, 5, 6, 7].map(tool).join("")}</div>
    ${vs.length ? `<div class="trayvar"><span class="olbl">${esc(names[cur])}</span><div class="seg">${vs.map((v, i) => `<button class="${i === sub ? "on" : ""}">${esc(cap1(v))}</button>`).join("")}</div></div>` : `<div class="trayvar"><span class="traysay">${esc(says[cur])}</span></div>`}`;
}

// ---------------- the lesson, in the strip's place ----------------
const CHAPTERS = [["Your ant", 1, 9], ["Food", 10, 23], ["Followers", 24, 31], ["The yard", 32, 38], ["The colony", 39, 50], ["The raid", 51, 56]];
function lessonDock(compact) {
  const L = SCENE.lesson, at = L.step, title = t => cap1(t.lesson.replace("LESSON_", "").replace(/_/g, " ").toLowerCase());
  const ch = CHAPTERS.findIndex(c => at >= c[1] && at <= c[2]), [cn, c0, c1] = CHAPTERS[ch], total = CHAPTERS[CHAPTERS.length - 1][2];
  const next = C.tutorial.find(t => t.step === at + 1);
  const node = el(`<footer id="strip" class="ui lesson ${compact ? "compact" : ""}">${antCard(compact)}
    <div class="ld-main"><div class="ld-h"><span class="lbl bluec">Lesson ${at} of ${total}</span><span class="ld-ch">${esc(cn)}</span><span class="ld-prog" title="The six chapters of the tutorial">${CHAPTERS.map((c, i) => `<i class="${i < ch ? "d" : i === ch ? "c" : ""}" title="${esc(c[0])}">${i === ch ? `<b style="width:${(at - c0 + 1) / (c1 - c0 + 1) * 100}%"></b>` : ""}</i>`).join("")}</span></div>
      <div class="voice">${esc(lessonText(L))}</div></div>
    <div class="ld-side">${next ? `<span class="ld-next">Next: ${esc(title(next))}</span>` : ""}<span class="ld-btns"><button class="btn" title="Hear this lesson once more">${ic("back")}Again</button><button class="btn" title="Go on to the next lesson">Skip${ic("go")}</button></span></div></footer>`);
  return node;
}

// ---------------- previews of the other views ----------------
// A small live picture with what matters there; a click makes it the view. Not a window: no controls.
const PREVIEW_KEY = { "surface": "F1", "black-nest": "F2", "red-nest": "F3", "yard": "F4" };
function previewFacts(src) {
  if (src === "surface") return `${fmt(ST.world.surface_food)} food`;
  if (src === "yard") return `${D.yard.black + D.yard.contested} black, ${D.yard.red + D.yard.contested} red`;
  const d = D.dug[src]; return d ? `${d.brood} brood` : "";
}
const previewName = src => src === "yard" ? TXT.views[0] : PLANES[src].label;
function previewCard(src, r) {
  const card = el(`<div class="pcard" role="button" data-view="${src}" title="${esc(previewName(src))}: click to go there (${PREVIEW_KEY[src]})"></div>`);
  Object.assign(card.style, { left: r.x + "px", top: r.y + "px", width: r.w + "px", height: r.h + "px" });
  const capH = Math.round(24 * UIS);
  const t = src === "yard" ? new PicTile("yard", "preview") : new ArtTile(src, "preview", { k: 1 });
  card.append(t.el); t.place({ x: 0, y: 0, w: r.w, h: r.h - capH });
  card.append(el(`<div class="pc-fact ui">${previewFacts(src)}</div>`));
  card.append(el(`<div class="pc-cap ui"><b>${esc(previewName(src))}</b><span class="sp"></span><kbd>${PREVIEW_KEY[src]}</kbd></div>`));
  return card;
}
// Folded: one labelled chip each; the same click, the same key.
const previewChip = src => `<button class="vchip" data-view="${src}" title="Go there (${PREVIEW_KEY[src]})"><b>${esc(previewName(src))}</b><span>${previewFacts(src)}</span><kbd>${PREVIEW_KEY[src]}</kbd></button>`;

// ---------------- the map ----------------
function mapLegend() {
  const it = (g, t) => `<span>${g}${t}</span>`;
  const l = [it(`<i class="lg-you"></i>`, "You")];
  if (SHOWN.orders) l.push(it(`<i class="lg-fol"></i>`, "Followers"));
  l.push(it(`<i class="lg-nest"></i>`, "Nests"));
  if (D.spider) l.push(it(`<i class="lg-sp"></i>`, "Spider"));
  l.push(it(`<i class="lg-b"></i>`, "Black ants"), it(`<i class="lg-r"></i>`, "Red ants"), it(`<i class="lg-food"></i>`, `Food <b class="num">${fmt(ST.world.surface_food)}</b>`));
  const lens = LENS ? LENSES.find(x => x.key === LENS) : null;
  if (lens) l.push(it("", `${esc(lens.name)} scent: faint ${scentScale()} strong`));
  return `<div class="mc-leg">${l.join("")}</div>`;
}
function findList() {
  const f = (id, name, key, ok) => `<button class="srow" data-find="${id}" ${ok ? "" : "disabled"}>${name}${key ? `<span class="sp"></span><kbd>${key}</kbd>` : ""}</button>`;
  return `<div class="scents"><span class="lbl">Find</span>${f("me", "My ant", "Home", true)}${f("bq", "Black queen", "", !!D.queen.black)}${f("rq", "Red queen", "", !!D.queen.red)}${f("sp", "Spider", "", !!D.spider)}</div>`;
}
function mapCard(compact) {
  const lens = LENS ? LENSES.find(l => l.key === LENS) : null;
  const pop = V.pop === "scent" ? `<div class="pop">${scentList()}</div>` : V.pop === "find" ? `<div class="pop find">${findList()}</div>` : "";
  const node = el(`<div class="mapcard ui ${compact ? "compact" : ""}">
    <div class="mapwrap"><div class="mapslot"></div><button class="mc-hide" data-fold="map" title="Fold the map away">${ic("minus")}</button></div>
    ${mapLegend()}
    <div class="mc-f">${SHOWN.scent ? `<button class="mchip ${lens ? "on" : ""} ${V.pop === "scent" ? "open" : ""}" data-pop="scent" title="Which scent is tinted on the ground. S steps to the next one; Off is in the list."><span class="lbl bluec">Scent</span><b>${lens ? esc(lens.name) : TXT.off}</b><kbd>S</kbd></button>` : ""}<span class="sp"></span><button class="mchip ${V.pop === "find" ? "open" : ""}" data-pop="find" title="Take the view to your ant, a queen or the spider">Find${ic("down")}</button></div>${pop}</div>`);
  node._draw = () => buildMap($(".mapslot", node), Math.round(2 * UIS));
  return node;
}

// ---------------- the property: what stands beside the yard ----------------
function panelProperty(compact) {
  const Y = ST.yard, home = Y.active_patch, q = BL.queen_and_eggs, canFly = ST.available["yard.mating_flight"] !== false;
  const cols = Y.patches.filter(p => Y.black_populations[p.x][p.y]).sort((a, b) => Y.black_populations[b.x][b.y] - Y.black_populations[a.x][a.y]);
  const mx = Math.max(1, ...cols.map(p => Y.black_populations[p.x][p.y]));
  const pic = SCENE.pic || {}, byHand = !!pic.placing;
  const main = ALL_TILES.find(t => t instanceof PicTile && t.role === "main");
  const sel = pic.select && main && main.sel, hov = pic.placing && main && main.ok ? { x: main.ok[0], y: main.ok[1] } : null;
  const row = p => { const n = Y.black_populations[p.x][p.y], me = p.x === home[0] && p.y === home[1];
    return `<div class="prow ${me ? "me" : ""} ${sel === p ? "sel" : ""}"><b class="num">${patchName(p.x, p.y)}</b><span class="pw">${isHousePatch(p) ? "house" : "yard"}</span><div class="trk"><i style="width:${n / mx * 100}%"></i></div><span class="num">${n}</span>${me ? `<span class="here">You</span>` : `<button class="hbtn" title="Move to this colony">Go${ic("go")}</button>`}</div>`; };
  let card = "";
  if (sel) { const n = Y.black_populations[sel.x][sel.y], inH = isHousePatch(sel);
    card = `<div class="patchcard"><div class="pc-h"><b>Patch ${patchName(sel.x, sel.y)}</b><span>${inH ? "in the house" : "in the yard"}</span></div>
      <div class="pc-r">${BLACK_SW}<span>Black colony</span><b class="num">${n}</b><span>ants</span></div>
      <button class="btn primary">${ic("arrow")}Move to this colony</button>
      <div class="voice">${esc((inH ? C.messages.transfer_to_house : C.messages.transfer_to_yard).text)}</div></div>`; }
  else if (hov) card = `<div class="patchcard"><div class="pc-h"><b>Patch ${patchName(hov.x, hov.y)}</b><span>in the yard</span></div>
      <div class="pc-r"><span>No colony here. ${Math.max(Math.abs(hov.x - home[0]), Math.abs(hov.y - home[1]))} patches from yours, within reach.</span></div>
      <button class="btn primary">${ic("queen")}Place the new queen here</button></div>`;
  const reds = D.yard.red + D.yard.contested;
  return el(`<div class="bay ui prop ${compact ? "compact" : ""}"><header><h2>Property</h2><span class="sp"></span><span class="hpop" title="Patches that hold a black colony, of ${Y.patches.length}">${BLACK_SW}<b class="num">${D.yard.black + D.yard.contested}</b> black</span><span class="hpop redc" title="Patches that hold a red colony">${RED_SW}<b class="num">${reds}</b> red</span></header>
    <div class="scroll">${card}
      <div class="towin"><h3>To win the Full Game</h3>
        <div class="tw"><b class="num redc">${reds}</b><span>red ${reds === 1 ? "colony" : "colonies"} left. Every one has to go.</span></div>
        <div class="tw"><b class="num">${D.yard.houseHeld}</b><span>of ${HOUSE_GOAL} house patches hold a black colony. At ${HOUSE_GOAL} the people leave.</span></div>
        <div class="pips">${Array.from({ length: HOUSE_GOAL }, (_, i) => `<i class="${i < D.yard.houseHeld ? "on" : ""}"></i>`).join("")}</div></div>
      <div><h3>New queens</h3>
        <div class="qline"><b class="num">${q.stored_queens}</b><span>waiting to be placed. Each lands within three patches of your colony.</span></div>
        <div class="qline2"><span>Placing</span><div class="seg small"><button class="${byHand ? "" : "on"}" title="The game places each new queen">${cap1(TXT.yard[6])}</button><button class="${byHand ? "on" : ""}" title="You choose the patch for each new queen">${cap1(TXT.yard[7])}</button></div><span class="sp"></span><button class="btn ${canFly ? "primary" : ""}" ${canFly ? "" : "disabled"} title="${esc(TXT.yardHelp[5])}">${ic("flight")}Mating flight<kbd>M</kbd></button></div>
        <div class="why">${canFly ? "A mating flight sends your males and new queens out to start colonies in other patches." : esc(C.prompts[5])}</div></div>
      <div><div class="rowh"><h3>Colony strength</h3><span class="sp"></span><span class="sublbl">${cols.length} black ${cols.length === 1 ? "colony" : "colonies"}</span></div>${cols.map(row).join("")}</div>
    </div></div>`);
}
