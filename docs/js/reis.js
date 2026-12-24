// A film that is moved by the visitor's thumb: every picture exactly where the page stands.
// The mp4 is read here (no library): first its table, then its pictures in pieces of about half a megabyte, the place where the page stands first and what lies ahead next.
// They are decoded with WebCodecs and drawn on a canvas. Where that is not possible the page shows the journey as still pictures.
export function lees(buf) {                       // mp4 → {codec, extra, w, h, n, at[], size[], key[]}
  const d = new DataView(buf), u8 = new Uint8Array(buf);
  const kinds = (a, b) => { const uit = []; while (a + 8 <= b) { let n = d.getUint32(a), kop = 8; const t = String.fromCharCode(...u8.subarray(a + 4, a + 8)); if (n === 1) { n = Number(d.getBigUint64(a + 8)); kop = 16; } if (!n) n = b - a; uit.push({ t, a: a + kop, b: a + n }); a += n; } return uit; };
  const pad = (a, b, ...namen) => { let bak = { a, b }; for (const naam of namen) { bak = kinds(bak.a, bak.b).find(k => k.t === naam); if (!bak) return null; } return bak; };
  const moov = pad(0, buf.byteLength, 'moov'), trak = kinds(moov.a, moov.b).filter(k => k.t === 'trak').find(k => pad(k.a, k.b, 'mdia', 'minf', 'vmhd'));
  const st = pad(trak.a, trak.b, 'mdia', 'minf', 'stbl'), tak = naam => kinds(st.a, st.b).find(k => k.t === naam);
  const v = tak('stsd').a + 16, w = d.getUint16(v + 24), h = d.getUint16(v + 26), avcC = kinds(v + 78, tak('stsd').b).find(k => k.t === 'avcC'), extra = u8.slice(avcC.a, avcC.b);
  const codec = 'avc1.' + [1, 2, 3].map(i => extra[i].toString(16).padStart(2, '0')).join('');
  const sz = tak('stsz').a, vast = d.getUint32(sz + 4), n = d.getUint32(sz + 8), size = Array.from({ length: n }, (_, i) => vast || d.getUint32(sz + 12 + 4 * i));
  const co = tak('stco') || tak('co64'), lang = co.t === 'co64', nc = d.getUint32(co.a + 4), blok = Array.from({ length: nc }, (_, i) => lang ? Number(d.getBigUint64(co.a + 8 + 8 * i)) : d.getUint32(co.a + 8 + 4 * i));
  const sc = tak('stsc').a, ns = d.getUint32(sc + 4), at = []; let i = 0;
  for (let s = 0; s < ns; s++) { const van = d.getUint32(sc + 8 + 12 * s) - 1, per = d.getUint32(sc + 12 + 12 * s), tot = s + 1 < ns ? d.getUint32(sc + 20 + 12 * s) - 1 : nc; for (let c = van; c < tot; c++) { let p = blok[c]; for (let k = 0; k < per && i < n; k++) { at[i] = p; p += size[i++]; } } }
  const ss = tak('stss'), key = new Uint8Array(n).fill(ss ? 0 : 1); if (ss) for (let k = 0, m = d.getUint32(ss.a + 4); k < m; k++) key[d.getUint32(ss.a + 8 + 4 * k) - 1] = 1;
  return { codec, extra, w, h, n, at, size, key };
}

export class Reis {
  constructor(doek, bron) { this.doek = doek; this.bron = bron; this.wens = 0; this.staat = -1; this.volgend = -1; this.klaar = false; this.kant = 1; this.lopend = 0; }
  async #deel(a, b) {                                                  // bytes a up to b; a server that does not know pieces sends everything, then that is cut here
    if (this.heel) return this.heel.subarray(a, b);
    const r = await fetch(this.bron, { headers: { Range: `bytes=${a}-${b - 1}` } }); if (!r.ok) throw new Error('reis ' + r.status);
    const u = new Uint8Array(await r.arrayBuffer()); if (r.status === 206) return u; this.heel = u; return u.subarray(a, b);
  }
  async laad() {
    let kop = await this.#deel(0, 65536); const maten = new DataView(kop.buffer, kop.byteOffset), eerst = maten.getUint32(0), eind = eerst + maten.getUint32(eerst);   // ftyp, then moov
    if (eind > kop.length) kop = await this.#deel(0, eind);
    const f = this.f = lees(kop.slice(0, eind).buffer); this.n = f.n;
    this.zo = { codec: f.codec, description: f.extra, codedWidth: f.w, codedHeight: f.h, optimizeForLatency: true };
    if (!(await VideoDecoder.isConfigSupported(this.zo)).supported) throw new Error(f.codec);
    this.stuk = []; this.bij = new Uint16Array(f.n); let s = null;
    for (let i = 0; i < f.n; i++) { if (f.key[i] && (!s || f.at[i] - s.a > 480e3)) this.stuk.push(s = { a: f.at[i], b: 0, u: null, bezig: false }); s.b = f.at[i] + f.size[i]; this.bij[i] = this.stuk.length - 1; }
    this.doek.width = f.w; this.doek.height = f.h; this.pen = this.doek.getContext('2d', { alpha: false }); this.klaar = true; this.toon(this.wens);
  }
  #haal() {                                                             // two at a time: here, then five ahead the way the page is going, then one behind. No more: who does not travel on does not pay for it
    const hier = this.bij[this.wens], rij = [hier]; for (let k = 1; k <= (this.wens ? 5 : 0); k++) rij.push(hier + k * this.kant); rij.push(hier - this.kant);
    for (const k of rij) {
      if (this.lopend >= 2) return; const s = this.stuk[k]; if (!s || s.u || s.bezig) continue; s.bezig = true; this.lopend++;
      this.#deel(s.a, s.b).then(u => { s.u = u; }, () => new Promise(r => setTimeout(r, 1500))).then(() => { s.bezig = false; this.lopend--; if (s.u && this.bij[this.wens] === k) this.toon(this.wens); this.#haal(); });
    }
  }
  #open() {
    this.dec = new VideoDecoder({ error: e => { console.warn('reis', e); this.dec = null; this.staat = -1; }, output: beeld => {
      const i = Math.round(beeld.timestamp / 1000);                    // the nearest to where the page stands wins; on the way there every picture that brings it closer is shown
      if (this.staat < 0 || Math.abs(i - this.wens) <= Math.abs(this.staat - this.wens)) { this.pen.drawImage(beeld, 0, 0); if (this.staat < 0) this.doek.classList.add('er'); this.staat = i; this.doek.dataset.beeld = i; }
      beeld.close(); } });
    this.dec.configure(this.zo); this.volgend = -1;
  }
  toon(i) {
    i = Math.max(0, Math.min((this.n || 1) - 1, Math.round(i))); if (i !== this.wens) this.kant = i > this.wens ? 1 : -1; this.wens = i; if (!this.klaar) return;
    this.#haal(); const f = this.f, s = this.stuk[this.bij[i]]; if (!s.u || i === this.staat) return;
    if (!this.dec) this.#open(); let sleutel = i; while (!f.key[sleutel]) sleutel--;
    if (this.volgend < 0 || i < this.volgend || sleutel > this.volgend) { if (this.dec.decodeQueueSize > 8) { this.dec.reset(); this.dec.configure(this.zo); } this.volgend = sleutel; }
    for (; this.volgend <= i; this.volgend++) { const k = this.volgend, a = f.at[k] - s.a; this.dec.decode(new EncodedVideoChunk({ type: f.key[k] ? 'key' : 'delta', timestamp: k * 1000, data: s.u.subarray(a, a + f.size[k]) })); }
  }
}
