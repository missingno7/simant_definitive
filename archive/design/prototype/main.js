// Layout: the top bar, the view (edge to edge), the one-line strip, and at most one panel docked at
// the right. Previews and the map lie on the view and fold to labelled chips; a panel takes its width
// from the view, never from another panel, and scrolls when it is short. Everything is rebuilt on resize.
"use strict";

const MAIN_OF = { field: "surface", home: "black-nest", rednest: "red-nest", property: "yard", house: "yard" };
const PRESET_OF = { "surface": "field", "black-nest": "home", "red-nest": "rednest", "yard": "property" };
const VIEWSEG = [["field", TXT.views[5], "F1", true], ["home", cap1(TXT.views[6]), "F2", SHOWN.nests], ["rednest", cap1(TXT.views[7]), "F3", SHOWN.red], ["property", TXT.views[0], "F4", SHOWN.yard]];
let GUIDE_CARD = 139;
if (V.preset === "house") YARD_MODE = "house";
if (V.ymode) YARD_MODE = V.ymode;
const hasRed = () => !!(D.dug["red-nest"] || D.queen.red || D.holes.red);
const mainSrc = () => MAIN_OF[V.preset] || "surface";
// the views that rest the pointer on a control, to show the tooltip
const TIP_OF = { forage: "exchange", danger: "relhalf" };

function buildTop(root, compact, LW) {
  const paused = V.paused || ST.options.paused, tight = LW < 1500;
  const warn = V.scene === "busy" ? LOG.slice(0, 2) : D.advice.text ? [D.advice] : [];
  const cls = a => a.who === "me" ? "me" + (a.crit || C.warnings.indexOf(a.text) === 0 ? " crit" : "") : a.who === "red" ? "red" : "";
  const line = a => `<div class="adv ${cls(a)}">${ic("warn")}<span class="voice">${esc(a.text)}</span></div>`;
  const advice = GAME === "tutorial" ? "" : warn.length
    ? `<div class="advice n${warn.length} ${cls(warn[0])}"><div class="advs">${warn.map(line).join("")}</div><button data-showme title="Take the view to where this is happening">Show me</button></div>`
    : `<div class="advice quiet"><div class="advs"><div class="adv">${ic("check")}<span class="voice">Nothing needs you right now</span></div></div></div>`;
  const log = SHOWN.messages ? `<button class="logchip ${V.bay === "log" ? "on" : ""}" data-bay="log" title="Everything the game has told you (L)">${ic("log")}${esc(C.menus[0][4][4])}${LOG.length ? `<b class="num">${LOG.length}</b>` : ""}</button>` : "";
  const rec = GAME === "tutorial" && !SHOWN.colony ? "" : `<button class="logchip ${V.bay === "history" ? "on" : ""}" data-bay="history" title="Charts of both colonies over time, and your score (R)">${ic("list")}Records</button>`;
  const cur = PRESET_OF[mainSrc()];
  const goal = GAME === "full" && tight ? `Patches ${D.yard.black + D.yard.contested}/${D.yard.yardTiles + D.yard.houseTiles} · house ${D.yard.houseHeld}/${HOUSE_GOAL}` : GAME === "tutorial" ? "Learn how to play and win" : D.goal;
  const sp = ST.options.speed;
  const speeds = tight
    ? `<button class="on" title="Speed: ${TXT.speeds.map(esc).join(", ")}. Slower with −, faster with +">${esc(TXT.speeds[sp] || TXT.speeds[1])}${ic("down")}</button>`
    : TXT.speeds.map((s, i) => `<button class="${!paused && sp === i ? "on" : ""}" title="Speed: ${esc(s)}">${esc(s)}</button>`).join("");
  root.append(el(`<header id="top" class="ui ${compact ? "compact" : ""}">
    <button class="tb-menu" data-bay="saves" title="Pauses the game: save, load, settings and keys (Esc)">${ic("menu")}<span>Menu</span></button>
    <div class="tb-game"><div class="tb-name">${esc(GAME_NAME)}</div><div class="tb-goal">${esc(goal)}</div></div>
    <div class="tb-advice">${advice}${log}${rec}</div>
    <div class="tb-right">
      <div class="seg views">${VIEWSEG.filter(v => v[3]).map(([k, name, key]) => `<button data-preset="${k}" ${k === "property" && GAME !== "full" ? `disabled title="The yard and the house belong to the Full Game"` : `title="${name} (${key})"`} class="${cur === k ? "on" : ""}">${name}</button>`).join("")}</div>
      <div class="tb-speed"><span class="lbl">Speed</span><div class="seg speed"><button data-pause class="${paused ? "on" : ""}" title="Pause (P). While paused you can still move: the world advances one step each time your ant does.">${ic("pause")}</button>${speeds}</div></div>
      <div class="tb-icons"><button data-card="128" title="The field guide: how ants live and how to play (G)">${ic("book")}<span>Guide</span></button><button title="All sound, music and effects, on or off. Each has its own switch in the menu." class="${ST.options.sound_effects ? "" : "offb"}">${ic("sound")}${tight ? "" : `<span>Sound ${ST.options.sound_effects ? "on" : "off"}</span>`}</button></div>
    </div></header>`));
}

function layout() {
  const W = innerWidth, H = innerHeight, root = $("#app");
  // the interface scale is chosen from the screen: 100% up to 1080 lines, then 125%, 150%, 200%
  UIS = H >= 2000 ? 2 : H >= 1700 ? 1.5 : H >= 1300 ? 1.25 : 1;
  while (UIS > 1 && W / UIS < 1280) UIS -= 0.25;
  document.documentElement.style.setProperty("--S", UIS);
  const LW = W / UIS, LH = H / UIS, compact = LW < 1500 || LH < 800, wide = LW >= 2400;
  root.innerHTML = ""; ALL_TILES.length = 0;
  TRIVIEWS = { behavior: [], caste: [] };
  if (V.screen === "menu") return screenMenu(root, W, H);
  if (V.screen === "debrief") return screenDebrief(root, W, H);
  const px = v => Math.round(v * UIS), topH = px(compact ? 40 : 44);
  const lesson = GAME === "tutorial" && SCENE.lesson;
  const stripH = px(lesson ? (compact ? 96 : 104) : compact ? 56 : 64);
  buildTop(root, compact, LW);
  const main = mainSrc(), property = main === "yard";
  const panel = V.bay || (property ? "property" : null);
  const bayW = !panel ? 0 : panel === "property" ? px(compact ? 330 : 400) : compact ? px(Math.min(590, LW * 0.46)) : px(clamp(LW * 0.34, 620, 780));
  const mainW = W - bayW, mainH = H - topH - stripH;
  const kMain = clamp(Math.round(mainW / 440), 2, 6); window.MAINK = kMain;
  const mt = property ? new PicTile(YARD_MODE === "house" ? "house" : "yard", "main", { chatter: V.scene === "yard" }) : new ArtTile(main, "main", { k: kMain });
  root.append(mt.el); mt.place({ x: 0, y: topH, w: mainW, h: mainH });
  window.MAINK = mt.k;
  const hs = GAME === "experimental" ? "ok" : healthState();
  if (hs !== "ok") mt.el.append(el(`<div class="vignette ${hs}"><i></i><i></i><i></i><i></i></div>`));
  if (SCENE.point === "main") mt.el.classList.add("point");
  const pad = px(compact ? 8 : 14);
  // bottom left of the view: the one zoom control, the way back to the ant, and what a nest holds
  if (!property) {
    const facts = main !== "surface" ? nestFacts(main) : "";
    const back = mt.antInView() ? "" : `<button class="btn primary back" data-find="me" title="Take the view back to your ant">${ic("target")}Back to my ant<kbd>Home</kbd></button>`;
    mt.el.append(el(`<div class="viewfoot ui">${V.paused ? `<span class="pill solid">${ic("pause")}${esc(C.prompts[2])}</span><span class="pill">You can still move: the world advances one step each time your ant does</span>` : `<span class="zoomctl" title="Zoom (mouse wheel)"><button data-z="-1" title="Zoom out">${ic("minus")}</button><b class="num">${mt.k}×</b><button data-z="1" title="Zoom in">${ic("plus")}</button></span>${back}${facts ? `<span class="pill quiet facts">${facts}</span>` : ""}`}</div>`));
    $$("[data-z]", mt.el).forEach(b => b.onclick = () => { mt.zoom(+b.dataset.z); layout.zoomed = true; });
  }
  // top right of the view: the other views, small and live, or folded to chips; bottom right: the map
  const cards = [];
  if (!property && SHOWN.previews) {
    const list = ["surface", "black-nest", "red-nest"].filter(s => s !== main && (s !== "red-nest" || (hasRed() && SHOWN.red))).slice(0, 2);
    const open = V.foldPrev != null ? !V.foldPrev : !panel;
    if (open) {
      const pw = px(wide ? 264 : compact ? 160 : 208), ph = Math.round(pw * 0.5) + px(24);
      list.forEach((src, i) => { const c = previewCard(src, { x: mainW - pad - pw, y: topH + pad + i * (ph + px(6)), w: pw, h: ph }); root.append(c); cards.push(c); });
      const hb = el(`<button class="pv-hide ui" data-fold="prev" title="Fold the previews to two small buttons">${ic("minus")}</button>`);
      Object.assign(hb.style, { left: (mainW - pad) / UIS + "px", top: (topH + pad) / UIS + "px" }); root.append(hb);
    } else {
      const col = el(`<div class="vchips ui">${list.map(previewChip).join("")}<button class="vchip more" data-fold="prev" title="Show the two previews again">${ic("plus")}Previews</button></div>`);
      Object.assign(col.style, { right: (W - mainW + pad) / UIS + "px", top: (topH + pad) / UIS + "px" }); root.append(col); cards.push(col);
    }
  }
  if (!property && SHOWN.map) {
    let map;
    if (V.foldMap) map = el(`<button class="vchip mapchip ui" data-fold="map" title="Show the map again">${ic("plus")}${esc(C.menus[0][2][1])}</button>`);
    else map = mapCard(compact);
    root.append(map); cards.push(map);
    Object.assign(map.style, { right: (W - mainW + pad) / UIS + "px", bottom: (stripH + pad) / UIS + "px" });
    map._draw && map._draw();
  }
  // edge pointers keep clear of whatever lies on the view
  if (!property) {
    mt.avoid = cards.map(c => { const r = c.getBoundingClientRect(); return { x: r.left, y: r.top - topH, w: r.width, h: r.height }; });
    mt.pan(); flipMenus(mt);
    const vf = $(".viewfoot", mt.el), low = mt.avoid.filter(r => r.y + r.h > mainH - 60 * UIS);
    if (vf && low.length) vf.style.maxWidth = (Math.min(...low.map(r => r.x)) - 28 * UIS) / UIS + "px";
  }
  if (panel) {
    const b = panel, bay = b === "property" ? panelProperty(compact) : b === "history" ? panelRecords(compact) : b === "guide" ? panelGuide(compact, GUIDE_CARD) : b === "colony" ? panelColony(compact) : b === "log" ? panelLog(compact) : panelPause(compact);
    Object.assign(bay.style, { left: mainW / UIS + "px", top: topH / UIS + "px", width: bayW / UIS + "px", height: mainH / UIS + "px" });
    if (compact) bay.classList.add("compact");
    root.append(bay);
    bay._draw && bay._draw();
    // a panel that does not fit scrolls, and says so
    const sc = $(".scroll", bay);
    if (sc && sc.scrollHeight > sc.clientHeight + 6) sc.after(el(`<div class="morecue"><span>${ic("down")}More below: scroll</span></div>`));
  }
  const strip = lesson ? lessonDock(compact) : buildStrip({ compact, LW, panel, yard: property });
  strip.style.height = stripH / UIS + "px";
  root.append(strip);
  if (TIP_OF[VIEW] && !V.bay) showTip(root, TIP_OF[VIEW]);
  // the share of the screen that is the view, and that share less what lies on it
  let over = 0; for (const c of cards) { const r = c.getBoundingClientRect(); over += r.width * r.height; }
  window.SHARE = { main: mainW * mainH / (W * H), clear: (mainW * mainH - over) / (W * H), cover: over / (mainW * mainH) };
  if (Q.get("share")) console.log(`SHARE ${VIEW} ${W}x${H} view ${(window.SHARE.main * 100).toFixed(1)}% clear ${(window.SHARE.clear * 100).toFixed(1)}% cards cover ${(window.SHARE.cover * 100).toFixed(1)}% of the view; strip ${strip.scrollWidth > strip.clientWidth ? "OVERFLOWS" : "fits"}; top ${$("#top").scrollWidth > $("#top").clientWidth ? "OVERFLOWS" : "fits"}`);
  wire(root);
}

function wire(root) {
  const again = () => layout();
  $$("[data-preset]", root).forEach(b => b.onclick = () => { V.preset = b.dataset.preset; V.bay = null; YARD_MODE = null; again(); });
  $$("[data-view]", root).forEach(b => b.onclick = () => { V.preset = PRESET_OF[b.dataset.view]; again(); });
  $$("[data-bay]", root).forEach(b => b.onclick = () => { V.bay = V.bay === b.dataset.bay ? null : b.dataset.bay; V.paused = V.bay === "saves"; again(); });
  $$("[data-close]", root).forEach(b => b.onclick = () => { if (V.bay === "saves") V.paused = false; V.bay = null; again(); });
  $$("[data-card]", root).forEach(b => b.onclick = () => { GUIDE_CARD = +b.dataset.card; if (!C.cards[GUIDE_CARD]) return; V.bay = "guide"; again(); });
  $$("[data-lens]", root).forEach(b => b.onclick = () => { LENS = b.dataset.lens || null; V.pop = null; again(); });
  $$("[data-pop]", root).forEach(b => b.onclick = () => { V.pop = V.pop === b.dataset.pop ? null : b.dataset.pop; again(); });
  $$("[data-fold]", root).forEach(b => b.onclick = e => { e.stopPropagation(); if (b.dataset.fold === "map") V.foldMap = !V.foldMap; else V.foldPrev = !(V.foldPrev != null ? V.foldPrev : !!V.bay); again(); });
  $$("[data-pause]", root).forEach(b => b.onclick = () => { V.paused = !V.paused; again(); });
  $$("[data-showme]", root).forEach(b => b.onclick = () => { V.bay = D.advice.who === "colony" ? "colony" : null; V.preset = D.advice.who === "red" ? "field" : PRESET_OF[D.me.plane]; again(); });
  $$("[data-find]", root).forEach(b => b.onclick = () => { const f = b.dataset.find; V.preset = f === "me" ? PRESET_OF[D.me.plane] : f === "bq" ? "home" : f === "rq" ? "rednest" : "field"; V.bay = null; V.pop = null; again(); });
  $$("[data-ymode]", root).forEach(b => b.onclick = () => { YARD_MODE = b.dataset.ymode; again(); });
  $$("[data-log]", root).forEach(b => b.onclick = () => { LOG_SEL = +b.dataset.log; again(); });
}
addEventListener("keydown", e => {
  const f = { F1: "field", F2: "home", F3: "rednest", F4: "property" }[e.key], k = e.key.toLowerCase();
  const panel = { tab: "colony", r: "history", l: "log", g: "guide" }[k];
  if (f === "property" && GAME !== "full") return;
  if (f) { e.preventDefault(); V.preset = f; V.bay = null; layout(); }
  else if (panel) { e.preventDefault(); V.bay = V.bay === panel ? null : panel; V.paused = false; layout(); }
  else if (k === "p") { V.paused = !V.paused; layout(); }
  else if (k === "home") { V.preset = PRESET_OF[D.me.plane]; layout(); }
  else if (k === "s") { const keys = [null, ...LENSES.map(l => l.key)]; LENS = keys[(keys.indexOf(LENS) + 1) % keys.length]; layout(); }
  else if (k === "escape") { V.bay = V.bay ? null : "saves"; V.paused = V.bay === "saves"; layout(); }
});
let lastSize = "";
function relayout() { const k = innerWidth + "x" + innerHeight; if (k !== lastSize) { lastSize = k; layout(); } }
addEventListener("resize", relayout);
document.fonts.ready.then(() => { lastSize = ""; relayout(); });
preloadScene().then(() => { lastSize = ""; relayout(); });
relayout();
let checks = 0; const iv = setInterval(() => { relayout(); if (++checks > 20) clearInterval(iv); }, 100);
