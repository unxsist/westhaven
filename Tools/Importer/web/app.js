// The page of the importer. It shows what shop.py knows (GET /state, which waits until something changes) and sends what somebody does.
import { draw } from './draw.js';
import { WORDS } from './words.js';
import { load, stage, turning } from './turn.js';

const $ = s => document.querySelector(s), KEY = document.querySelector('meta[name=key]').content;
const esc = s => String(s ?? '').replace(/[&<>"']/g, c => `&#${c.charCodeAt(0)};`);
let lang = localStorage.lang || (navigator.language.toLowerCase().startsWith('nl') ? 'nl' : 'en'), T = WORDS[lang];
let S = null, turn = -1, opened = null, uploads = [], seenDone = 0, askedFor = new Set(), stopTurning = null, card = null, dockNow = '', known = new Set();
const send = (path, what = {}) => fetch(path, { method: 'POST', headers: { 'X-Key': KEY, 'Content-Type': 'application/json' }, body: JSON.stringify(what) });
const nameOf = r => r ? r[lang] || r.en : T.something, ride = id => S.rides.find(r => r.id === id);
const the = (id, own) => { const r = ride(id) || own; if (!r) return T.thing; const n = nameOf(r); return r.group === 'own' ? n : r[lang + '_the'] ? r[lang + '_the'] : lang === 'nl' ? 'de ' + n.charAt(0).toLowerCase() + n.slice(1) : 'the ' + n.charAt(0).toLowerCase() + n.slice(1); };
const cap = s => s.charAt(0).toUpperCase() + s.slice(1);
const pic = r => r.here && r.card ? `<img class="sticker" alt="" src="ride/${r.id}/card.png?${r.version}">` : draw(r.look, r.paint, r.paint2);

// ---------------------------------------------------------------- the landscape
const PARTS = ['air', 'big', 'help', 'cars', 'water'];
const FLY = new Set(['heli', 'rescue', 'bomber']), rowOf = (g, which, more = '') => `<div class="row ${more}">${S.rides.filter(r => r.group === g && which(r)).map(spot).join('')}</div>`;
function land() {
  const own = S.rides.filter(r => r.group === 'own');
  const clouds = [[27, 4, 12], [63, 13, 8], [86, 74, 10], [9, 78, 9], [47, 71, 10]].map(([x, y, w]) => `<i class="cloud" style="--x:${x}vw;--y:${y}%;--w:${w}vw"><svg viewBox="0 0 120 52"><path d="M20 48C4 48 1 28 18 26C18 10 40 6 47 17C56 2 84 4 85 23C102 18 118 27 112 40C110 46 104 48 98 48Z" fill="#fff" opacity=".78"/></svg></i>`).join('');
  $('#land').innerHTML = (own.length ? `<section class="part own"><h2>${T.groups.own}</h2><div class="row">${own.map(spot).join('')}</div></section>` : '') + PARTS.map(g => `<section class="part ${g}">${g === 'air' ? clouds : ''}<h2>${T.groups[g]}</h2>${g === 'help' ? rowOf(g, r => FLY.has(r.look), 'sky') + rowOf(g, r => !FLY.has(r.look)) : rowOf(g, () => true)}</section>`).join('') + '<div class="end"></div>';
  for (const r of S.rides) known.add(mark(r));
}
// Dropped and not finished yet: then there is nothing to fetch any more.
const busy = r => !r.here && S.drops.some(d => ['opening', 'ready', 'making'].includes(d.state) && (d.now === r.id || d.rides?.some(x => x[0] === r.id)));
const going = r => r.game === 'new' && S.round.state === 'busy' && S.round.rides.includes(r.id);
const mark = r => [r.id, r.version || '', r.card ? 1 : 0, r.game, busy(r) ? 1 : 0, going(r) ? 1 : 0].join('.');
function spot(r) {
  const inside = r.here, state = going(r) ? T.onway : r.game === 'new' ? T.fresh : r.game === 'out' ? T.leaving : busy(r) ? T.making : '';
  return `<button class="spot${inside ? ' here' : ''}${known.size && inside && !known.has(mark(r)) ? ' new' : ''}${opened === r.id ? ' open' : ''}" data-id="${r.id}" data-mark="${mark(r)}" style="--tilt:${((r.id.length * 37) % 9 - 4) * .8}deg" aria-label="${esc(nameOf(r))}, ${inside ? T.here : T.missing}">
    <span class="art">${pic(r)}</span>${state ? `<span class="flag">${state}</span>` : ''}${inside || r.gone || busy(r) ? '' : `<span class="get">${T.get}</span>`}<span class="name">${esc(nameOf(r))}<span class="maker">${r.maker ? esc(r.maker) : '&nbsp;'}</span></span></button>`;
}
function refresh() {
  const all = document.querySelectorAll('.spot'), own = S.rides.filter(r => r.group === 'own').length;
  if (all.length !== S.rides.length || document.querySelectorAll('.own .spot').length !== own) return land();
  for (const el of all) { const r = ride(el.dataset.id); if (r && el.dataset.mark !== mark(r)) { const box = document.createElement('div'); box.innerHTML = spot(r); el.replaceWith(box.firstElementChild); known.add(mark(r)); } else if (r) el.classList.toggle('open', opened === r.id); }
}
function words() {
  document.documentElement.lang = lang; T = WORDS[lang]; document.title = 'Westhaven: ' + T.title.toLowerCase();
  for (const el of document.querySelectorAll('[data-t]')) el.textContent = T[el.dataset.t];
  $('#lang').textContent = T.other; $('#lang').lang = lang === 'nl' ? 'en' : 'nl'; $('#shut').setAttribute('aria-label', T.close);
}

// ---------------------------------------------------------------- the beach at the bottom: one thing at a time
const CRATE = '<svg class="crate" viewBox="0 0 120 112" aria-hidden="true"><path class="arrow" d="M52 2H68V34H86L60 62L34 34H52Z" fill="#e2261c"/><path d="M8 52L24 44H96L112 52V102C112 106 109 108 106 108H14C11 108 8 106 8 102Z" fill="#073b4f"/><path d="M8 58H112V102C112 106 109 108 106 108H14C11 108 8 106 8 102Z" fill="#05202e"/><path d="M24 74H96M24 90H96" stroke="#ffc917" stroke-width="5" stroke-linecap="round"/></svg>';
const ISLE = '<svg class="isle" viewBox="0 0 150 90" aria-hidden="true"><path d="M4 84C20 56 48 50 76 50C112 50 136 62 148 84Z" fill="#fff0b8"/><path d="M34 62C48 46 104 44 122 62C104 56 52 56 34 62Z" fill="#6fb267"/><path d="M84 54C82 38 86 24 92 14" stroke="#8d5c34" stroke-width="6" fill="none" stroke-linecap="round"/><path d="M92 16C76 4 62 10 58 20C70 14 82 14 92 16ZM92 16C108 2 124 8 128 20C114 13 102 13 92 16ZM92 16C84 20 74 30 74 42C82 32 88 24 92 16ZM92 16C102 22 110 32 110 42C102 32 96 24 92 16Z" fill="#2f8a4e"/></svg>';
function needs() { const p = S.pc; return ['blender', 'unreal', 'studio', 'art'].filter(k => p && k in p && !p[k]); }
function jobs() {
  const list = [...uploads.map(u => ({ up: true, name: u.name, part: u.part, look: 'van', key: u.key, words: u.words, id: u.id })), ...S.drops.filter(d => d.state !== 'done').map(d => ({ ...d }))];
  if (list.every(d => d.state === 'ask')) return '';
  const order = d => d.state === 'trouble' || d.state === 'ask' || d.key ? 0 : ['making', 'opening'].includes(d.state) ? 1 : d.up && d.part ? 2 : 3;
  list.sort((a, b) => order(a) - order(b));
  const most = Math.max(6, list.filter(d => order(d) < 2).length), rest = list.length - most;      // a whole folder at once: the ones that wait are only counted
  return list.slice(0, rest > 0 ? most : undefined).map(d => {
    const asks = d.state === 'ask', id = d.now || d.rides?.[0]?.[0], r = ride(id) || d.own, look = r ? r.look : asks && d.kind_guess || 'van', paint = r ? r.paint : asks && d.paint_guess || '#8fa7b3', step = d.state === 'waiting' ? 'wait' : d.up ? 'upload' : d.state === 'ready' ? 'ready' : d.note || 'open';
    const note = T.notes[step], text = asks ? (d.ask === 'replace' ? cap(T.replaceHead(the(d.names?.[0] || id))) : T.askNow) : cap(typeof note === 'function' ? note(the(id, d.own)) : note), bad = d.state === 'trouble' || d.up && d.key, trouble = bad ? T.trouble[d.key] || T.trouble.strange : '';
    const svg = draw(look, paint, r?.paint2);
    return `<div class="job${bad ? ' bad' : ''}" style="--part:${asks ? 1 : bad || d.state === 'ready' ? 0 : d.part || 0}"><div class="fill"><div class="ghost">${svg}</div><div class="full">${svg}</div></div><b>${r ? esc(nameOf(r)) : esc(d.name_guess || short(d.name)) || T.something}</b><span>${bad ? (typeof trouble === 'function' ? trouble(d.words || {}) : trouble) : text}
      ${asks ? `<span class="acts"><button class="go" data-do="ask" data-n="${d.n}">${T.askButton}</button></span>` : ''}${bad ? `<span class="acts">${AGAIN.has(d.key) ? `<button class="plain" data-do="${d.up ? 'reload' : 'again'}" data-n="${d.n ?? d.id}">${T.retry}</button>` : ''}<button class="plain" data-do="${d.up ? 'unload' : 'forget'}" data-n="${d.n ?? d.id}">${T.forget}</button></span>` : ''}</span></div>`;
  }).join('') + (rest > 0 ? `<p class="rest">${T.rest(rest)}</p>` : '');
}
const AGAIN = new Set(['disk', 'space', 'helper', 'internet', 'unreal', 'strange', 'lost']);     // for the others the same file gives the same trouble
const short = n => { n = String(n || '').replace(/_+/g, ' '); return n.length > 30 ? n.slice(0, 18) + '…' + n.slice(-9) : n; };
// Between pressing and letting go nothing is drawn anew: the button under the mouse would be another one, and the click would be lost.
let held = false, later = false;
addEventListener('pointerdown', () => { held = true; }, true);
for (const e of ['pointerup', 'pointercancel', 'dragstart', 'blur']) addEventListener(e, () => setTimeout(() => { held = false; if (later) { later = false; show(); } }), true);
function dock() {
  if (held) { later = true; return; }
  let html = '';
  const ask = S.drops.find(d => d.state === 'ask'), line = jobs(), missing = needs(), fresh = coming(), soonHead = () => fresh ? T.soonHead(fresh) : T.leaveHead(S.waiting.length), joy = S.waiting.filter(i => ride(i)?.game === 'new' && joyful.has(i)).length ? ' fresh' : '';
  // Something we can fetch ourselves: how far it is, or a button.
  const fetched = (what, head, text, front = '', more = '') => {
    const f = S.fetching?.what === what ? S.fetching : null, bad = f?.key;
    return `<div class="said${more}">${front}<div><h2>${head}</h2><p>${bad ? say(f) : f ? T.fetching(Math.round((f.part || 0) * 100)) : text}</p>${f && !bad ? `<div class="bar" style="--part:${f.part || 0}"><i></i></div>` : ''}</div>${f && !bad ? '' : `<div class="acts"><button class="go" data-do="fetch" data-what="${what}">${bad ? T.retry : T.parts.blender[2]}</button></div>`}</div>`;
  };
  if (!S.pc.blender && 'blender' in S.pc && S.drops.some(d => d.state === 'ready')) html = fetched('blender', T.needBlender, T.needBlenderText); else if (ask && !line) html = `<div class="said"><div><h2>${ask.ask === 'replace' ? cap(T.replaceHead(the(ask.names?.[0] || ask.rides?.[0]?.[0]))) : esc(T.askHead(ask.name_guess || short(ask.name)))}</h2><p>${ask.ask === 'replace' ? T.replaceText : T.askText}</p></div><div class="acts">${fresh && !missing.length ? `<button class="plain" data-do="go">${T.nowOthers(fresh)}</button>` : ''}<button class="go" data-do="ask" data-n="${ask.n}">${T.askButton}</button></div></div>`;
  else if (line) html = `<div class="line">${line}</div>`;
  else if (S.round.state === 'busy') {
    const r = ride(S.round.rides[0]) || S.rides.find(x => x.here) || S.rides[0], m = Math.max(1, Math.round((S.round.left || 0) / 60));
    html = `<div class="way" style="--part:${S.round.part || 0}">${ISLE}<div class="rider">${pic(r).replace('class="sticker"', '')}</div></div><h2>${T.roundHead}</h2><p>${T.steps2[S.round.step] || T.steps2.tables}. ${S.round.step === 'playing' ? '' : T.roundLeft(m)}${S.round.first ? ' ' + T.roundFirst : ''}</p>`;
  } else if (S.failed) { const [, head, rest] = say(S.failed).match(/^(.+?[.?!])(?:\s+(.+))?$/s), bad = S.failed.words?.ride; html = `<div class="said">${stack(bad ? [bad] : [])}<div><h2>${esc(head)}</h2>${rest ? `<p>${esc(rest)}</p>` : ''}</div><div class="acts">${S.failed.words?.ride ? `<button class="go second" data-do="out" data-id="${S.failed.words.ride}">${T.out}</button>` : ''}<button class="go" data-do="go">${T.retry}</button></div></div>`; }
  else if (S.away && opened && ride(opened) && !ride(opened).here) { const r = ride(opened); html = `<div class="idle">${CRATE}<div><h2>${esc(T.opened(r.maker))}</h2><p>${T.openedText}</p></div><div class="acts"><button class="plain" data-do="pick">${T.choose}</button>${S.waiting.length && !missing.length ? `<button class="go second" data-do="go">${T.nowOthers(S.waiting.length)}</button>` : ''}</div></div>`; }
  else if (S.waiting.length && missing.join() === 'art' && S.pc.art_gb) html = fetched('art', soonHead(), T.needArt(gb(S.pc.art_gb), fresh), stack(S.waiting), joy);
  else if (S.waiting.length && missing.length) html = `<div class="said${joy}">${stack(S.waiting)}<div><h2>${soonHead()}</h2><p>${T.cantYet(missing.map(k => T.short[k]), fresh || S.waiting.length)}</p></div><div class="acts"><button class="go" data-do="${missing.length > 1 ? 'needs' : 'site'}" data-what="${missing[0]}">${missing.length > 1 ? T.whatNeeds : T.parts[missing[0]][2]}</button></div></div>`;
  else if (S.waiting.length) html = `<div class="said${joy}">${stack(S.waiting)}<div><h2>${soonHead()}</h2><p id="soon"></p></div><div class="acts">${S.hold ? '' : `<button class="plain" data-do="pause">${T.more}</button>`}<button class="go big" data-do="go">${fresh ? T.now(fresh) : T.leaveNow}</button></div></div>`;
  else if (S.round.done && S.round.at > seenDone) { const n = S.round.done.length; html = `<div class="said">${stack(S.round.done)}<div><h2>${n ? T.doneHead(n) : T.doneOut}</h2><p>${n ? (n === 1 ? T.doneText : T.doneTextMany) : ''}</p></div><div class="acts"><button class="go second" data-do="seen">${T.close}</button><button class="go" data-do="play">${T.play}</button></div></div>`; }
  else if (opened && ride(opened) && !ride(opened).here) { const r = ride(opened); html = `<div class="idle">${CRATE}<div><h2>${esc(T.opened(r.maker))}</h2><p>${T.openedText}</p></div><div class="acts"><button class="plain" data-do="pick">${T.choose}</button></div></div>`; }
  else html = `<div class="idle">${CRATE}<div><h2>${T.dropHead}</h2><p>${T.dropText}</p><button class="plain" data-do="pick">${T.choose}</button></div><ol>${T.steps.map(s => `<li>${s}</li>`).join('')}</ol></div>`;
  if (html !== dockNow) {                 // a bar that moves on is no reason to make everything anew
    const el = $('#dock'), plain = s => s.replace(/--part:[\d.]+/g, '');
    if (plain(html) === plain(dockNow) && dockNow) { const fresh = document.createElement('div'); fresh.innerHTML = html; const a = el.querySelectorAll('[style*="--part"]'), b = fresh.querySelectorAll('[style*="--part"]'); a.forEach((x, i) => b[i] && x.style.setProperty('--part', b[i].style.getPropertyValue('--part'))); }
    else el.innerHTML = html;
    dockNow = html;
    document.documentElement.style.setProperty('--dock', $('#dock').offsetHeight + 'px');
  }
  soon();
}
// The rides it is about, as they turned out: a click shows them all round.
function stack(ids) {
  const list = ids.map(ride).filter(r => r?.here && r.card), most = 5; if (!list.length) return '';
  return `<div class="stack">${list.slice(-most).map((r, i, a) => `<button style="--i:${a.length - 1 - i}" data-do="show" data-id="${r.id}" aria-label="${esc(nameOf(r))}" title="${esc(nameOf(r))}">${pic(r)}</button>`).join('')}${list.length > most ? `<b>+${list.length - most}</b>` : ''}</div>`;
}
const gb = n => n.toLocaleString(lang);
const coming = () => S.waiting.filter(i => ride(i)?.game === 'new').length;
function say(t) { const s = T.trouble[t.key] || T.trouble.strange; return typeof s === 'function' ? s({ ...t.words, name: t.words?.ride && ride(t.words.ride) ? the(t.words.ride) : '', built: S.pc.built }) : s; }
let until = 0, joyful = new Set();           // finished while this page was open: worth a little joy
function soon() { const el = $('#soon'); if (el) el.textContent = S.hold ? T.holdText : S.left == null ? '' : (coming() ? T.soonText : T.leaveText)(Math.max(1, Math.round((until - Date.now()) / 1000)), coming()); }
setInterval(() => S && soon(), 1000);
setInterval(() => S?.left != null && $('#talk').open && send('stay'), 5000);          // nothing goes into the game while somebody is still looking at it

let shown = null, touched = 0; for (const e of ['pointerdown', 'wheel', 'keydown', 'touchmove']) addEventListener(e, () => { touched = Date.now(); }, { passive: true });
function follow() {                                        // a ride that is ready comes into view, unless somebody is busy with the page
  const here = S.rides.filter(r => r.here && r.card).map(r => r.id), fresh = shown && here.filter(i => !shown.has(i)); shown = new Set(here); for (const i of fresh || []) joyful.add(i);
  if (fresh?.length && !$('#talk').open && Date.now() - touched > 4000) document.querySelector(`.spot[data-id="${fresh.at(-1)}"]`)?.scrollIntoView({ block: 'center', behavior: matchMedia('(prefers-reduced-motion:reduce)').matches ? 'instant' : 'smooth' });
}
function show(first) {
  if (held) { later = true; return; }
  refresh(); follow(); dock();
  const n = S.rides.filter(r => r.here).length; $('#score').textContent = T.score(n, S.rides.length);
  const missing = needs(), b = $('#setup'); b.hidden = !missing.length; b.textContent = S.fetching && !S.fetching.key ? T.fetching(Math.round((S.fetching.part || 0) * 100)) : T.pcShort(missing.length); b.classList.toggle('alert', missing.length > 0);
  // A question comes up by itself only when it is the one thing going on. Otherwise it waits in its card until somebody clicks it.
  const asks = S.drops.filter(d => d.state === 'ask' && !askedFor.has(d.n)), alone = asks.length === 1 && !first && !uploads.length && !S.busy && S.round.state !== 'busy' && S.drops.every(d => d === asks[0] || d.state === 'done');
  for (const d of asks) askedFor.add(d.n); if (alone && !$('#talk').open) question(asks[0]);
  if (card?.kind === 'needs') setup(true);
  if (card?.kind === 'ride') { const r = ride(card.id); if (!r) shut(); else if (card.mark !== mark(r)) one(r); }
}

// ---------------------------------------------------------------- the card
function talk(html, what) { if (stopTurning) { stopTurning(); stopTurning = null; } card = what; $('#inner').innerHTML = html; if (!$('#talk').open) $('#talk').showModal(); $('#talk').scrollTop = 0; }
function shut() { if (stopTurning) { stopTurning(); stopTurning = null; } card = null; if ($('#talk').open) $('#talk').close(); }
$('#shut').onclick = shut; $('#talk').addEventListener('close', () => { if (stopTurning) { stopTurning(); stopTurning = null; } card = null; });
$('#talk').addEventListener('click', e => { if (e.target === $('#talk')) shut(); });

async function one(r) {
  const state = r.gone ? T.outText : r.game === 'in' ? T.stays : going(r) ? T.isgoing : r.here ? needs().length ? T.waitsFor(needs().map(k => T.short[k])) : T.waits : '';
  talk(`${r.here && r.turn ? `<div class="turn"><canvas></canvas><small>${T.turnHint}</small></div>` : r.here ? '' : `<div class="turn" style="display:grid;place-items:center"><div style="width:52%">${draw(r.look, r.paint, r.paint2)}</div></div>`}
    <h2>${esc(nameOf(r))}</h2><p>${[r.maker && esc(T.by(r.maker)) + '.', state].filter(Boolean).join(' ')}</p>${(r.doubt || []).length ? `<p class="warn">${r.doubt.map(d => T.doubt[d]).join(' ')}</p>` : ''}
    <div class="acts">${r.here && r.group === 'own' ? `<button class="go ${r.doubt?.length ? '' : 'ink'}" data-do="stand" data-id="${r.id}">${T.placeHead}</button>` : ''}${r.here ? `<button class="plain" data-do="out" data-id="${r.id}">${r.game === 'new' ? T.remove : T.out}</button>` : `<button class="go" data-do="back" data-id="${r.id}">${T.back}</button>`}${r.page ? `<button class="plain" data-do="get" data-id="${r.id}">${T.page}</button>` : ''}</div>`, { kind: 'ride', id: r.id, mark: mark(r) });
  const c = $('#inner canvas'); if (!c) return;
  try { const m = await load(`ride/${r.id}/turn.bin?${r.version}`); if (c.isConnected) stopTurning = turning(c, m, $('#inner small')); } catch { c.parentElement.remove(); }
}

const PAINTS = ['#e2261c', '#ff8a1f', '#ffc917', '#2fa84f', '#1ba7b8', '#1f56c4', '#6b3fc4', '#ff7fb2', '#f7f7f2', '#aeb9bf', '#20282d', '#7b4a24'];
function question(d) {
  if (d.ask === 'replace') return talk(`<h2>${cap(T.replaceHead(the(d.names?.[0] || d.rides?.[0]?.[0])))}</h2><p>${T.replaceText}</p><div class="acts"><button class="go" data-do="answer" data-n="${d.n}" data-what='{"replace":true}'>${T.replaceYes}</button><button class="plain" data-do="answer" data-n="${d.n}" data-what='{"replace":false}'>${T.replaceNo}</button></div>`, { kind: 'ask' });
  if (d.maybe?.length && !d.fresh) return talk(`<h2>${T.whichHead}</h2><p>${T.looks}</p><div class="choice">${d.maybe.map(i => `<button data-do="answer" data-n="${d.n}" data-what='{"ride":"${i}"}'>${pic(ride(i))}${esc(nameOf(ride(i)))}</button>`).join('')}</div><div class="acts"><button class="go ink" data-do="none" data-n="${d.n}">${T.none}</button></div>`, { kind: 'ask' });
  form(d);
}
function form(d) {
  const pick = { name: d.name_guess || '', kind: d.kind_guess || 'car', paint: d.paint_guess || '' }, plain = d.paint_guess || '#c8cdd0';
  talk(`<h2>${T.whichHead}</h2><p>${T.whichText}</p><div class="duo"><label class="ask">${T.name}<input type="text" maxlength="32" value="${esc(pick.name)}" autocomplete="off" spellcheck="false"></label><div role="group" aria-labelledby="lc"><span class="ask tint"><span id="lc">${T.colour}</span><button class="asis" data-paint="" style="--c:${plain}" aria-pressed="true">${T.asis}</button></span><div class="paints">${PAINTS.map(c => `<button data-paint="${c}" style="--c:${c}" aria-label="${c}" aria-pressed="false"></button>`).join('')}</div></div></div><span class="ask" id="lk">${T.kind}</span><div class="choice kinds" role="group" aria-labelledby="lk">${S.kinds.map(k => `<button data-kind="${k}" aria-pressed="${k === pick.kind}"></button>`).join('')}</div><div class="acts stick"><button class="go" id="make">${T.make}</button></div>`, { kind: 'ask' });
  const inner = $('#inner'), paint = () => inner.querySelectorAll('[data-kind]').forEach(b => { b.innerHTML = draw(b.dataset.kind, pick.paint || plain) + T.kinds[b.dataset.kind]; }); paint();
  inner.querySelectorAll('[data-kind]').forEach(b => b.onclick = () => { pick.kind = b.dataset.kind; inner.querySelectorAll('[data-kind]').forEach(x => x.setAttribute('aria-pressed', x === b)); });
  inner.querySelectorAll('[data-paint]').forEach(b => b.onclick = () => { pick.paint = b.dataset.paint; inner.querySelectorAll('[data-paint]').forEach(x => x.setAttribute('aria-pressed', x === b)); paint(); });
  const input = inner.querySelector('input'); $('#make').onclick = () => { const name = input.value.trim(); if (!name) return input.focus(); send('answer', { n: d.n, new: { ...pick, name } }); shut(); }; input.onkeydown = e => { if (e.key === 'Enter') $('#make').click(); };
}

const MAN = '<svg viewBox="0 0 100 100" aria-hidden="true"><g fill="none" stroke="#05202e" stroke-linecap="round" stroke-linejoin="round"><path d="M33 74L29 36M33 74H66L78 94M31 42L54 54L70 46" stroke-width="23"/><path d="M33 74L29 36M33 74H66L78 94M31 42L54 54L70 46" stroke="#ffc917" stroke-width="14"/></g><circle cx="33" cy="15" r="13" fill="#ffc917" stroke="#05202e" stroke-width="5"/></svg>';        // sits with his hips on the spot that counts
// Wheels and driver, moved by hand. Metres, nose to the right, as in the file.
async function stand(r) {
  const [model, man, was] = await Promise.all([load(`ride/${r.id}/turn.bin?${r.version}`), fetch(`ride/${r.id}/manifest.json`).then(x => x.json()), fetch(`ride/${r.id}/place.json`).then(x => x.json())]);
  const wheels = structuredClone(was.wheels || man.wheels || []), spots = { ...man.spots, ...was.spots }, seat = [...(spots.seat_dside_f || spots.seat_f || [model.mid?.[0] ?? 0, 0, man.height * .45])], R = man.wheel_radius || .3;
  talk(`<h2>${T.placeHead}</h2><p>${T.placeText}</p>${(r.doubt || []).length ? `<p class="warn">${r.doubt.map(d => T.doubt[d]).join(' ')}</p>` : ''}<div class="views"><div class="view side"><canvas></canvas><em>${T.side}</em></div><div class="view top"><canvas></canvas><em>${T.above}</em></div></div>
    <div class="acts"><button class="go" id="good">${T.good}</button><button class="plain" data-turn='{"back":true}'>${T.backwards}</button><button class="plain" data-turn='{"size":0.8}'>${T.smaller}</button><button class="plain" data-turn='{"size":1.25}'>${T.larger}</button></div>`, { kind: 'stand' });
  const views = [...$('#inner').querySelectorAll('.view')].map((el, i) => ({ el, from: i ? 'top' : 'side', s: stage(el.querySelector('canvas'), model) })); stopTurning = () => views.forEach(v => v.s?.stop());
  const axles = []; wheels.forEach((w, i) => { const a = axles.find(a => Math.abs(wheels[a[0]][0] - w[0]) < .25); a ? a.push(i) : axles.push([i]); });
  const redo = () => views.forEach(v => {
    model.at.filter(q => q.part.startsWith('wheel')).forEach((q, i) => { if (wheels[i]) q.at = wheels[i]; }); if (!v.s) return;
    const g = v.s.straight(v.from), k = v.from === 'side' ? 2 : 1; v.g = g; const px = v.el.clientWidth;
    const want = [...(v.from === 'side' ? axles.map(a => ({ a, at: wheels[a[0]] })) : wheels.map((w, i) => ({ a: axles.find(a => a.includes(i)), i, at: w }))).map(x => ({ ...x, d: 2 * R / g.span * px })), { man: true, at: seat, d: (v.from === 'side' ? 1 : .5) / g.span * px }];
    want.forEach((x, i) => { let b = v.el.querySelectorAll('.grip')[i]; if (!b) { b = document.createElement('div'); b.className = 'grip' + (x.man ? ' man ' + v.from : ''); if (x.man && v.from === 'side') b.innerHTML = MAN; v.el.append(b); grip(b, v, x, k); } b.style.cssText = `left:${g.x(x.at[0]) * 100}%;top:${g.y(x.at[k]) * 100}%;--d:${x.d}px`; });
  });
  function grip(b, v, x, k) {
    let from = null; b.onpointerdown = e => { from = [e.clientX, e.clientY, x.man ? [...seat] : wheels.map(w => [...w])]; b.setPointerCapture(e.pointerId); };
    b.onpointermove = e => { if (!from) return; const dx = v.g.dx((e.clientX - from[0]) / v.el.clientWidth), dy = v.g.dy((e.clientY - from[1]) / v.el.clientHeight);
      if (x.man) { seat[0] = from[2][0] + dx; seat[k] = from[2][k] + dy; } else for (const i of x.a) { wheels[i][0] = from[2][i][0] + dx; wheels[i][k] = from[2][i][k] + (k === 1 && Math.sign(from[2][i][1]) !== Math.sign(from[2][x.i][1]) ? -dy : dy); } redo(); };
    b.onpointerup = b.onpointercancel = () => { from = null; };
  }
  redo(); $('#good').onclick = () => { const r3 = v => v.map(n => Math.round(n * 1e4) / 1e4); send('place', { id: r.id, wheels: wheels.map(r3), seat: r3(seat) }); shut(); };
  $('#inner').querySelectorAll('[data-turn]').forEach(b => b.onclick = () => { send('turn', { id: r.id, ...JSON.parse(b.dataset.turn) }); shut(); });
}

const TICK = '<svg viewBox="0 0 40 40" aria-hidden="true"><circle cx="20" cy="20" r="18" fill="#2f8a4e"/><path d="M11 21L17.500 27.500L29.500 13.500" fill="none" stroke="#fffdf6" stroke-width="5" stroke-linecap="round" stroke-linejoin="round"/></svg>', HOLE = '<svg viewBox="0 0 40 40" aria-hidden="true"><circle cx="20" cy="20" r="16.500" fill="none" stroke="#05202e" stroke-width="3.500" stroke-dasharray="6 5.500"/></svg>';
function setup(again) {
  const f = S.fetching, html = `<h2>${needs().length ? T.pcHead : T.pcAll}</h2><p>${T.pcText}</p><ul class="needs">${['blender', 'unreal', 'studio', 'art'].map(k => { const [n, says, b] = T.parts[k], ours = k === 'blender' || k === 'art' && S.pc.art_gb, t = typeof says === 'function' ? says(ours ? gb(S.pc.art_gb) : '') : says, has = S.pc[k], busy = f?.what === k && !f.key; return `<li class="${has ? 'has' : ''}">${has ? TICK : HOLE}<div><b>${n}</b><p>${busy ? T.fetching(Math.round((f.part || 0) * 100)) : f?.what === k && f.key ? say(f) : t}</p></div>${has || busy ? '' : `<button class="go ink" data-do="${ours ? 'fetch' : 'site'}" data-what="${k}">${ours ? T.parts.blender[2] : b}</button>`}</li>`; }).join('')}</ul>`;
  if (!again) talk(html, { kind: 'needs' }); else if ($('#inner').dataset.was !== html) $('#inner').innerHTML = html; $('#inner').dataset.was = html;
}
function help() { talk(`<h2>${T.helpHead}</h2>${[...T.helpText, T.insides].map(p => `<p>${p}</p>`).join('')}<div class="acts"><button class="plain" data-do="log">${T.log}</button></div>`, { kind: 'help' }); }

// ---------------------------------------------------------------- what somebody does
const DO = {
  show: b => one(ride(b.dataset.id)), pick: () => $('#pick').click(), go: () => send('go'), pause: () => send('pause'), play: () => { seenDone = S.round.at; send('play'); dock(); }, seen: () => { seenDone = S.round.at; dock(); }, needs: () => setup(), fetch: b => send('helper', { what: b.dataset.what }), site: b => send('site', { what: b.dataset.what }),
  again: b => send('again', { n: +b.dataset.n }), forget: b => send('forget', { n: +b.dataset.n }), reload: b => { const u = uploads.find(u => u.id === b.dataset.n); if (u) { uploads = uploads.filter(x => x !== u); up(u.some); } }, unload: b => { uploads = uploads.filter(u => u.id !== b.dataset.n); dock(); }, ask: b => question(S.drops.find(d => d.n === +b.dataset.n)), none: b => form(S.drops.find(d => d.n === +b.dataset.n)),
  answer: b => { send('answer', { n: +b.dataset.n, ...JSON.parse(b.dataset.what) }); shut(); }, out: b => { send('out', { id: b.dataset.id }); shut(); }, back: b => { send('back', { id: b.dataset.id }); shut(); }, get: b => send('get', { id: b.dataset.id }), stand: b => stand(ride(b.dataset.id)).catch(shut),
  log: async b => { const old = $('#inner pre'); if (old) { old.remove(); b.textContent = T.log; return; } b.textContent = T.logHide; const pre = document.createElement('pre'); $('#inner').append(pre); while (pre.isConnected) { const low = pre.scrollTop + pre.clientHeight > pre.scrollHeight - 30; pre.textContent = await fetch('log').then(r => r.text()).catch(() => ''); if (low) pre.scrollTop = 1e9; await new Promise(r => setTimeout(r, 1500)); } },
};
document.addEventListener('click', e => { const b = e.target.closest('[data-do]'); if (b) return DO[b.dataset.do](b); const s = e.target.closest('.spot'); if (!s) return; const r = ride(s.dataset.id); if (r.here || r.gone) return one(r); if (busy(r)) return; opened = r.id; send('get', { id: r.id }); refresh(); dock(); });
$('#help').onclick = help; $('#setup').onclick = () => setup(); $('#lang').onclick = () => { localStorage.lang = lang = lang === 'nl' ? 'en' : 'nl'; words(); dockNow = ''; land(); show(); };
$('#pick').onchange = e => { take([...e.target.files].map(f => [f.webkitRelativePath || f.name, f])); e.target.value = ''; };

// ---------------------------------------------------------------- dropping
let over = 0; const files = e => [...(e.dataTransfer?.types || [])].includes('Files');
addEventListener('dragenter', e => { if (files(e)) { over++; $('#cover').hidden = false; e.preventDefault(); } }); addEventListener('dragover', e => { if (files(e)) { e.preventDefault(); e.dataTransfer.dropEffect = 'copy'; } });
addEventListener('dragleave', e => { if (files(e) && --over <= 0) { over = 0; $('#cover').hidden = true; } });
addEventListener('drop', async e => {
  if (!files(e)) return; e.preventDefault(); over = 0; $('#cover').hidden = true; shut();
  const list = [], entries = [...e.dataTransfer.items].map(i => i.webkitGetAsEntry?.() || i.getAsFile()).filter(Boolean);
  const walk = async (x, where) => { if (x instanceof File) return list.push([where + x.name, x]); if (x.isFile) return list.push([where + x.name, await new Promise((a, b) => x.file(a, b))]); const r = x.createReader(); for (;;) { const some = await new Promise((a, b) => r.readEntries(a, b)); if (!some.length) break; for (const y of some) await walk(y, where + x.name + '/'); if (list.length > 4000) break; } };
  for (const x of entries) await walk(x, '').catch(() => {}); take(list);
});
const WRONG = /\.(html?|mhtml|exe|msi|crdownload|part|tmp)$/i, ARCHIVE = /\.(zip|rar|7z|oiv|rpf)$/i, PIECE = /(\.(yft|ytd|meta)|(^|\/)(content|setup2)\.xml)$/i;
async function take(list) {
  const good = list.filter(([n]) => ARCHIVE.test(n) || PIECE.test(n) || !n.includes('/') && WRONG.test(n)), all = good.length ? good : list.slice(0, 1); if (!all.length) return;      // nothing we know: send the first one, the workshop says what it is
  const groups = new Map(); for (const [n, f] of all) { const g = ARCHIVE.test(n) || WRONG.test(n) || !good.length ? n + f.size : 'loose:' + (n.includes('/') ? n.split('/')[0] : ''); groups.set(g, [...(groups.get(g) || []), [n, f]]); }
  for (const some of groups.values()) up(some);
}
let chain = Promise.resolve();
function up(some) {
  const u = { id: Math.random().toString(36).slice(2, 12).padEnd(8, '0') + Date.now().toString(36).slice(-4), name: some[0][0].split('/')[0], part: 0, some }, whole = some.reduce((s, [, f]) => s + f.size, 0) || 1; uploads.push(u); if (S) dock(); let before = 0;
  chain = chain.then(async () => {
    try {
      for (const [n, f] of some) { await new Promise((ok, no) => { const x = new XMLHttpRequest(); x.open('POST', `drop?box=${u.id}&name=${encodeURIComponent(n)}`); x.setRequestHeader('X-Key', KEY); x.upload.onprogress = e => { u.part = Math.min(1, (before + e.loaded) / whole); dock(); }; x.onload = () => x.status === 200 ? ok() : no(x.responseText); x.onerror = () => no(''); x.send(f); }); before += f.size; }
      const r = await send('dropped', { box: u.id }); if (!r.ok) throw ''; opened = null; uploads = uploads.filter(x => x !== u);
    } catch (w) { let t = {}; try { t = JSON.parse(w); } catch { /* the PC gave no reason */ } u.key = t.key || 'lost'; u.words = t.words; } dock();
  });
}

// ---------------------------------------------------------------- staying up to date
words();
addEventListener('focus', () => S && needs().length && send('look')); addEventListener('pagehide', () => navigator.sendBeacon && fetch('bye', { method: 'POST', headers: { 'X-Key': KEY }, body: '{}', keepalive: true }));
let lost = 0;
for (;;) {
  try { const r = await fetch('state?since=' + turn); if (!r.ok) throw 0; const first = !S; S = await r.json(); turn = S.turn; lost = 0; until = Date.now() + (S.left || 0) * 1000; if (first) { seenDone = S.round.at && Date.now() / 1000 - S.round.at > 600 ? S.round.at : 0; land(); } show(first); if (document.body.classList.contains('lost')) location.reload(); }
  catch (e) { if (e !== 0 && !(e instanceof TypeError)) console.error(e); if (++lost > 3) { document.body.classList.add('lost'); $('#dock').innerHTML = `<h2>${T.gone}</h2><p>${T.goneText}</p>`; dockNow = ''; } await new Promise(r => setTimeout(r, 1200)); }
}
