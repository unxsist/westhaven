// The clock in the corner follows the day on the page, and clips play only while you can see them.
(() => {
  const klok = document.querySelector('.klok'), cijfer = klok.firstElementChild;
  const delen = [...document.querySelectorAll('[data-uur]')];
  const tik = new IntersectionObserver(l => l.forEach(e => {
    if (!e.isIntersecting) return;
    cijfer.textContent = e.target.dataset.uur;
    klok.classList.toggle('maan', e.target.matches('.nacht,.kerst'));
    klok.classList.add('aan');
  }), { rootMargin: '-45% 0px -50% 0px' });
  delen.forEach(d => tik.observe(d));

  const stil = matchMedia('(prefers-reduced-motion: reduce)');
  const zie = new IntersectionObserver(l => l.forEach(e => {
    const v = e.target;
    if (!e.isIntersecting) v.pause();
    else if (!stil.matches && !v.dataset.stop) v.play().catch(() => {});
  }), { threshold: .35 });
  document.querySelectorAll('.film').forEach(f => {
    const v = f.querySelector('video'), k = f.querySelector('.stop');
    const kleur = () => f.classList.toggle('speelt', !v.paused);
    v.addEventListener('play', kleur); v.addEventListener('pause', kleur);
    k.addEventListener('click', () => { if (v.paused) { delete v.dataset.stop; v.play(); } else { v.dataset.stop = 1; v.pause(); } });
    zie.observe(v);
  });
})();
