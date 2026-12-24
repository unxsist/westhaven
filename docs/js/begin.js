// The opening moves as soon as it can: this small piece runs before the rest of the page is read.
(() => {
  const rust = () => { for (const s of document.querySelectorAll('.open .rust')) s.media = s.dataset.dan; };       // no film here (saving data, or the phone will not play it): then the best moment as a picture
  const v = document.querySelector('.open video'); if (!v || matchMedia('(prefers-reduced-motion: reduce)').matches) return; if (navigator.connection?.saveData) { rust(); return; }
  v.src = v.dataset.film + (matchMedia('(max-aspect-ratio: 4/5)').matches ? '-p' : '-l') + (v.canPlayType('video/webm; codecs="av01.0.08M.10"') === 'probably' ? '.webm' : '.mp4');
  v.addEventListener('playing', () => v.classList.add('loopt'), { once: true }); v.play().catch(e => { if (e.name === 'NotAllowedError' || e.name === 'NotSupportedError') rust(); });
})();
