import { Reis } from './reis.js';
const wortel = document.documentElement, klem = (v, a = 0, b = 1) => Math.min(b, Math.max(a, v)), zacht = t => t * t * (3 - 2 * t);
const rustig = matchMedia('(prefers-reduced-motion: reduce)').matches; if (rustig) wortel.classList.add('rustig');
const staand = matchMedia('(max-aspect-ratio: 4/5)');

const vraagt = v => v.dataset.film + (staand.matches && !('een' in v.dataset) ? '-p' : '-l') + (v.canPlayType('video/webm; codecs="av01.0.08M.10"') === 'probably' ? '.webm' : '.mp4');

// ---- films over the still pictures: fetched when they come near, silent, standing still when out of sight. The two halves of `together` run on one clock.
const stil = rustig || navigator.connection?.saveData, begin1 = v => { if (stil) return; if (!v.src) { v.src = vraagt(v); v.addEventListener('playing', () => v.classList.add('loopt'), { once: true }); } v.play().catch(() => {}); };
if (!stil) {
  const nabij = new IntersectionObserver(rij => { for (const { target: v, isIntersecting: ziet } of rij) { if (ziet) begin1(v); else if (v.src) v.pause(); } }, { rootMargin: '40% 0px' });
  for (const v of document.querySelectorAll('.beeld video')) if (!v.closest('.plek')) nabij.observe(v);
  const stel = [...document.querySelectorAll('.samen video')];
  if (stel.length === 2) stel[0].addEventListener('timeupdate', () => { if (Math.abs(stel[0].currentTime - stel[1].currentTime) > .05) stel[1].currentTime = stel[0].currentTime; });
  addEventListener('visibilitychange', () => { if (!document.hidden) for (const v of document.querySelectorAll('.beeld video.loopt')) { const r = v.getBoundingClientRect(); if (r.bottom > 0 && r.top < innerHeight && !v.closest('.plek:not(.is-open)')) v.play().catch(() => {}); } });
}

// ---- the journey, with the sea that closes over the opening
const reis = document.querySelector('.reis'), plak = reis.querySelector('.plak'), doek = plak.querySelector('canvas');
let tocht = null, nu = 0, vorig = 0, hoogte = innerHeight, bezig = false;
const lijn1 = reis.querySelector('.golf'), streep = [...lijn1.querySelectorAll('path')];
const golf = (y, t, breed) => Array.from({ length: 33 }, (_, i) => { const x = i / 32, m = breed / 900 * 6.3 + 1.6; return [x * breed, y + Math.sin(x * m + t * 1.3) * 11 + Math.sin(x * m * 2.3 - t * 2.1) * 5 + Math.sin(x * m * 4.1 + t * 3.1) * 2]; });
function stap(tijd) {
  bezig = false; const dt = Math.min(.05, (tijd - vorig) / 1000 || .016); vorig = tijd;
  const r = reis.getBoundingClientRect(), v = hoogte, op = klem(1 - r.top / v), weg = klem(-r.top / (r.height - v));           // op: how far the water stands over the opening; weg: how far along the journey
  if (r.top > 0 && op > 0) {                                                                                                   // the picture stays where it is, only the water line climbs
    const b = reis.clientWidth, y = v + 24 - op * (v + 60), p = golf(y, tijd / 1000, b), rij = p.map(q => q[0].toFixed(1) + 'px ' + q[1].toFixed(1) + 'px').join(','), d = 'M' + p.map(q => q[0].toFixed(1) + ' ' + q[1].toFixed(1)).join('L');
    plak.style.transform = `translateY(${-r.top}px)`; plak.style.clipPath = `polygon(${rij},100% 100%,0 100%)`; plak.style.setProperty('--water', y.toFixed(0) + 'px'); for (const s1 of streep) s1.setAttribute('d', d); lijn1.style.display = 'block';
  } else { plak.style.transform = ''; plak.style.clipPath = r.top > 0 ? 'inset(100% 0 0 0)' : ''; lijn1.style.display = 'none'; plak.style.setProperty('--water', '-36px'); }
  const begin = .055, woord = r.top > 0 ? zacht(klem((op - .55) / .35)) : 1 - zacht(klem(weg / begin)); plak.style.setProperty('--woord', woord.toFixed(3));
  plak.style.setProperty('--diepte', (r.top > 0 ? .86 : .86 * (1 - zacht(klem((weg - begin * .4) / begin)))).toFixed(3));
  if (tocht?.klaar) { const doel = klem((weg - begin * .3) / (1 - begin * .3)) * (tocht.n - 1); nu += (doel - nu) * (1 - Math.exp(-dt * 10)); if (Math.abs(doel - nu) < .3) nu = doel; tocht.toon(nu); if (nu !== doel) vraag(); }
  if (r.top > 0 && r.top < v) vraag();                                                                                          // the waves go on while the line is in sight
}
const vraag = () => { if (!bezig) { bezig = true; requestAnimationFrame(stap); } };
if (!('VideoDecoder' in window) || navigator.connection?.saveData) wortel.classList.add('rustig');      // the journey as still pictures
if (!wortel.classList.contains('rustig')) {
  addEventListener('scroll', vraag, { passive: true }); addEventListener('resize', () => { hoogte = innerHeight; vraag(); }); vraag();
  const haal = () => { tocht = new Reis(doek, doek.dataset.film + (staand.matches ? '-p' : '-l') + '.mp4'); tocht.laad().then(vraag, e => { console.warn('reis', e); wortel.classList.add('rustig'); }); };
let eens = () => { eens = () => {}; removeEventListener('scroll', roep); haal(); }; const roep = () => eens(); addEventListener('scroll', roep, { passive: true });      // at the first touch of the wheel, or in the quiet after the opening has come in
  const kop = document.querySelector('.open video'); if (kop) { const klaar = () => setTimeout(() => eens(), 1200); kop.readyState > 3 ? klaar() : kop.addEventListener('canplaythrough', klaar, { once: true }); setTimeout(() => eens(), 9000); } else eens();
}

// ---- a line between two pictures that can be pulled along: the giant and his friend, then and now
for (const vak of document.querySelectorAll('.schuif')) {
  const lijn = vak.querySelector('.lijn'), zet = x => { x = klem(x, 4, 96); vak.style.setProperty('--x', x + '%'); lijn.setAttribute('aria-valuenow', Math.round(x)); };
  const naar = e => { const r = vak.getBoundingClientRect(); zet((e.clientX - r.left) / r.width * 100); };
  vak.addEventListener('pointerdown', e => { if (e.button) return; vak.setPointerCapture(e.pointerId); naar(e); });
  vak.addEventListener('pointermove', e => { if (vak.hasPointerCapture(e.pointerId)) naar(e); }); vak.addEventListener('dragstart', e => e.preventDefault());
  lijn.addEventListener('keydown', e => { const nu1 = Number(lijn.getAttribute('aria-valuenow')), s = { ArrowLeft: -4, ArrowRight: 4, PageDown: -15, PageUp: 15, Home: -100, End: 100 }[e.key]; if (s) { e.preventDefault(); zet(nu1 + s); } });
}

// ---- the map: a star opens on its place, a circle that grows out of it. Without this script the same links work with :target.
const kaart = document.querySelector('.kaart'), veld = kaart.querySelector('.veld'); let open = null, van = null;
const sluit = () => { if (!open) return; const p = open; open = null; p.classList.remove('is-open'); p.inert = true; p.querySelector('video')?.pause(); van?.focus({ preventScroll: true }); };
kaart.addEventListener('click', e => {
  const a = e.target.closest('a'); if (!a) { if (open) sluit(); return; } e.preventDefault(); if (a.classList.contains('weg')) { sluit(); return; }
  const p = document.getElementById(a.hash.slice(1)), k = kaart.getBoundingClientRect(), s = a.firstElementChild.getBoundingClientRect(); van = a; open = p; p.inert = false;
  p.style.setProperty('--ox', s.x + s.width / 2 - k.x + 'px'); p.style.setProperty('--oy', s.y + s.height / 2 - k.y + 'px'); p.offsetWidth; p.classList.add('is-open');
  const v = p.querySelector('video'); if (v) begin1(v); p.querySelector('.weg').focus({ preventScroll: true }); kaart.scrollIntoView({ behavior: rustig ? 'auto' : 'smooth', block: 'start' });
});
addEventListener('keydown', e => { if (e.key === 'Escape') sluit(); });
new IntersectionObserver(e => { if (!e[0].isIntersecting) sluit(); }).observe(kaart);
new IntersectionObserver((e, o) => { if (e[0].isIntersecting) { o.disconnect(); for (const i of kaart.querySelectorAll('.plek img')) i.loading = 'eager'; } }, { rootMargin: '30% 0px' }).observe(kaart);      // the places are ready before the first star is touched
const midden = () => { veld.scrollLeft = (veld.scrollWidth - veld.clientWidth) * (staand.matches ? .341 : .4); }; midden(); addEventListener('load', midden, { once: true }); staand.addEventListener('change', midden);
let sleep = null;                                                                                                              // with the mouse it can be pulled along, as with a finger
veld.addEventListener('pointerdown', e => { if (e.pointerType === 'mouse' && !e.button) sleep = { x: e.clientX, s: veld.scrollLeft }; }); addEventListener('pointerup', () => { sleep = null; });
veld.addEventListener('pointermove', e => { if (sleep) veld.scrollLeft = sleep.s - (e.clientX - sleep.x); }); veld.addEventListener('dragstart', e => e.preventDefault());

// ---- the parade: the sentence names who comes by
const stoet = document.querySelector('.parade video'), wat = document.querySelector('.parade .wat');
if (stoet && !stil) { const rij = JSON.parse(stoet.dataset.ritten), punt = '.'; let nu2 = ''; stoet.addEventListener('timeupdate', () => { let n = rij[0][1]; for (const [t, m] of rij) if (stoet.currentTime + .35 >= t) n = m;
  if (n === nu2) return; nu2 = n; wat.classList.add('weg'); setTimeout(() => { wat.textContent = n + punt; wat.classList.remove('weg'); }, 220); }); }

// ---- the film, with sound, only when asked for
const film = document.querySelector('.film'), beeldband = film?.querySelector('video');
if (film) {
document.querySelector('.speel').addEventListener('click', e => { if (e.metaKey || e.ctrlKey || e.shiftKey) return; e.preventDefault(); beeldband.src ||= beeldband.dataset.src; film.showModal(); beeldband.play().catch(() => {}); });
film.addEventListener('close', () => beeldband.pause()); beeldband.addEventListener('ended', () => film.close()); film.addEventListener('click', e => { if (e.target === film) film.close(); });
}
