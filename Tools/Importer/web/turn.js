// A ride that turns round (turn.bin, written by ../picture.py), and the two flat views in which wheels and driver can be moved.
const VERT = `attribute vec3 p;attribute vec4 c;attribute vec3 n;uniform mat4 view;uniform mat4 at;varying vec4 col;varying vec3 nor;varying vec3 pos;
void main(){vec4 w=at*vec4(p,1.);pos=w.xyz;nor=mat3(at)*n;col=c;gl_Position=view*w;}`;
const FRAG = `precision mediump float;varying vec4 col;varying vec3 nor;varying vec3 pos;uniform vec3 eye;uniform float dark;
void main(){if(dark>0.){float d=length(pos.xy/vec2(dark,dark*.52));gl_FragColor=vec4(.02,.12,.17,.42*smoothstep(1.,.35,d));return;}
vec3 n=normalize(nor),v=normalize(eye-pos),l=normalize(vec3(.45,.5,.85));if(dot(n,v)<0.)n=-n;
vec3 base=pow(col.rgb,vec3(2.2));float sun=max(dot(n,l),0.),up=n.z*.5+.5;vec3 h=normalize(l+v);float shine=pow(max(dot(n,h),0.),60.),edge=pow(1.-max(dot(n,v),0.),4.);
vec3 o=base*(mix(vec3(.24,.27,.22),vec3(.62,.74,.86),up)+vec3(1.25,1.15,1.)*sun)+vec3(.55)*shine+vec3(.45,.6,.7)*edge*.35;
gl_FragColor=vec4(pow(o,vec3(1./2.2)),col.a<.9?.62:1.);}`;

function times(a, b) { const o = new Float32Array(16); for (let i = 0; i < 4; i++) for (let j = 0; j < 4; j++) for (let k = 0; k < 4; k++) o[j * 4 + i] += a[k * 4 + i] * b[j * 4 + k]; return o; }
function sight(eye, to, up) {
  const s = (a, b) => a.map((v, i) => v - b[i]), len = a => Math.hypot(...a), unit = a => a.map(v => v / (len(a) || 1)), x3 = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
  const f = unit(s(to, eye)), r = unit(x3(f, up)), u = x3(r, f);
  return new Float32Array([r[0], u[0], -f[0], 0, r[1], u[1], -f[1], 0, r[2], u[2], -f[2], 0, -dot(r, eye), -dot(u, eye), dot(f, eye), 1]);
}
function lens(fov, aspect, near, far) { const f = 1 / Math.tan(fov / 2); return new Float32Array([f / aspect, 0, 0, 0, 0, f, 0, 0, 0, 0, (far + near) / (near - far), -1, 0, 0, 2 * far * near / (near - far), 0]); }
function flat(w, h, far) { return new Float32Array([2 / w, 0, 0, 0, 0, 2 / h, 0, 0, 0, 0, -2 / far, 0, 0, 0, 0, 1]); }

export async function load(url) {
  const r = await fetch(url); if (!r.ok) throw new Error('no model');
  const b = await r.arrayBuffer(), n = new DataView(b).getUint32(0, true), head = JSON.parse(new TextDecoder().decode(new Uint8Array(b, 4, n)));
  let at = 4 + n; for (const part of head.parts) { part.data = new Uint8Array(b, at, part.corners * 20); at += part.corners * 20; }
  return head;
}

export function stage(canvas, model) {
  const gl = canvas.getContext('webgl', { antialias: true, alpha: true, premultipliedAlpha: false }); if (!gl) return null;
  const make = (type, text) => { const s = gl.createShader(type); gl.shaderSource(s, text); gl.compileShader(s); if (!gl.getShaderParameter(s, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(s)); return s; };
  const prog = gl.createProgram(); gl.attachShader(prog, make(gl.VERTEX_SHADER, VERT)); gl.attachShader(prog, make(gl.FRAGMENT_SHADER, FRAG)); gl.linkProgram(prog); gl.useProgram(prog);
  const at = Object.fromEntries(['p', 'c', 'n'].map(k => [k, gl.getAttribLocation(prog, k)])), uni = Object.fromEntries(['view', 'at', 'eye', 'dark'].map(k => [k, gl.getUniformLocation(prog, k)]));
  const parts = Object.fromEntries(model.parts.map(q => { const buf = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, buf); gl.bufferData(gl.ARRAY_BUFFER, q.data, gl.STATIC_DRAW); return [q.name, { buf, n: q.corners }]; }));
  const ground = gl.createBuffer(); { const s = Math.max(...model.size) * .8, a = new ArrayBuffer(120), f = new DataView(a); [[-s, -s], [s, -s], [s, s], [-s, -s], [s, s], [-s, s]].forEach(([x, y], i) => { f.setFloat32(i * 20, x, true); f.setFloat32(i * 20 + 4, y, true); }); gl.bindBuffer(gl.ARRAY_BUFFER, ground); gl.bufferData(gl.ARRAY_BUFFER, a, gl.STATIC_DRAW); }
  gl.enable(gl.DEPTH_TEST); gl.enable(gl.BLEND); gl.blendFuncSeparate(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA, gl.ONE, gl.ONE_MINUS_SRC_ALPHA);
  const lift = model.class === 'boat' ? 0 : 0, mid = [(model.low[0] + model.high[0]) / 2, (model.low[1] + model.high[1]) / 2, (Math.max(model.low[2], -1) + model.high[2]) / 2], big = Math.hypot(...model.size);
  const put = (buf, n, m) => { gl.bindBuffer(gl.ARRAY_BUFFER, buf); for (const [k, size, type, norm, off] of [['p', 3, gl.FLOAT, false, 0], ['c', 4, gl.UNSIGNED_BYTE, true, 12], ['n', 3, gl.BYTE, true, 16]]) { gl.enableVertexAttribArray(at[k]); gl.vertexAttribPointer(at[k], size, type, norm, 20, off); } gl.uniformMatrix4fv(uni.at, false, m); gl.drawArrays(gl.TRIANGLES, 0, n); };
  const spot = (q, spin = 0) => { const a = q.turned ? Math.PI : 0, c = Math.cos(a), s = Math.sin(a), m = new Float32Array([c, s, 0, 0, -s, c, 0, 0, 0, 0, 1, 0, q.at[0], q.at[1], q.at[2] + lift, 1]);
    if (!spin) return m; const k = q.part.startsWith('wheel') ? [Math.cos(spin * (q.turned ? -1 : 1)), Math.sin(spin * (q.turned ? -1 : 1)), 'y'] : [Math.cos(spin * 2), Math.sin(spin * 2), q.part === 'prop' ? 'x' : q.part === 'tailrotor' ? 'y' : 'z'];
    const r = { x: [1, 0, 0, 0, 0, k[0], k[1], 0, 0, -k[1], k[0], 0, 0, 0, 0, 1], y: [k[0], 0, -k[1], 0, 0, 1, 0, 0, k[1], 0, k[0], 0, 0, 0, 0, 1], z: [k[0], k[1], 0, 0, -k[1], k[0], 0, 0, 0, 0, 1, 0, 0, 0, 0, 1] }[k[2]]; return times(m, new Float32Array(r)); };
  function draw(view, eye, spin = 0, shadow = true) {
    const w = Math.round(canvas.clientWidth * Math.min(devicePixelRatio, 2)), h = Math.round(canvas.clientHeight * Math.min(devicePixelRatio, 2)); if (canvas.width !== w || canvas.height !== h) { canvas.width = w; canvas.height = h; }
    gl.viewport(0, 0, w, h); gl.clearColor(0, 0, 0, 0); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT); gl.uniformMatrix4fv(uni.view, false, view); gl.uniform3fv(uni.eye, eye);
    if (shadow && !['plane', 'heli'].includes(model.class)) { gl.depthMask(false); gl.uniform1f(uni.dark, Math.max(model.size[0], model.size[1]) * .62); put(ground, 6, new Float32Array([1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, mid[0], mid[1], Math.min(model.low[2], 0) + .01, 1])); gl.depthMask(true); }
    gl.uniform1f(uni.dark, 0);
    for (const q of model.at) if (q.part !== 'glass') put(parts[q.part].buf, parts[q.part].n, spot(q, q.part === 'body' ? 0 : spin));
    gl.depthMask(false); for (const q of model.at) if (q.part === 'glass') put(parts.glass.buf, parts.glass.n, spot(q)); gl.depthMask(true);
  }
  const aspect = () => canvas.clientWidth / Math.max(1, canvas.clientHeight);
  return {
    mid, big, model,
    round(angle, tilt, spin) { const a = aspect(), d = big * (a > 1.5 ? 1.42 : 2.3 / a), eye = [mid[0] + Math.cos(angle) * Math.cos(tilt) * d, mid[1] + Math.sin(angle) * Math.cos(tilt) * d, mid[2] + Math.sin(tilt) * d + big * .02]; draw(times(lens(.62, a, big * .02, big * 9), sight(eye, [mid[0], mid[1], mid[2] - big * .035], [0, 0, 1])), eye, spin); },
    // Straight on. Gives how to go from metres to the picture and back.
    straight(from) { const a = aspect(), span = Math.max(model.size[0] * 1.22, (from === 'side' ? model.size[2] : model.size[1]) * 1.4 * a), side = from === 'side', eye = side ? [mid[0], mid[1] - big * 4, mid[2]] : [mid[0], mid[1], mid[2] + big * 4]; draw(times(flat(span, span / a, big * 10), sight(eye, mid, side ? [0, 0, 1] : [0, 1, 0])), eye, 0, false); return { x: v => (v - mid[0]) / span + .5, y: v => .5 - (v - mid[side ? 2 : 1]) / (span / a), dx: v => v * span, dy: v => -v * span / a, span }; },
    stop() { gl.getExtension('WEBGL_lose_context')?.loseContext(); },
  };
}

// Turns by itself until somebody takes hold of it.
export function turning(canvas, model, hint) {
  const s = stage(canvas, model); if (!s) return () => {};
  const still = matchMedia('(prefers-reduced-motion:reduce)').matches; let angle = -.62, tilt = .2, held = null, own = still, on = true, last = performance.now(), spin = 0;
  canvas.onpointerdown = e => { held = [e.clientX, e.clientY, angle, tilt]; own = true; canvas.setPointerCapture(e.pointerId); if (hint) hint.style.opacity = 0; };
  canvas.onpointermove = e => { if (!held) return; angle = held[2] - (e.clientX - held[0]) * .009; tilt = Math.max(-.05, Math.min(1.35, held[3] + (e.clientY - held[1]) * .007)); };
  canvas.onpointerup = canvas.onpointercancel = () => { held = null; };
  const tick = now => { if (!on) return; const dt = Math.min(.05, (now - last) / 1000); last = now; if (!own) angle += dt * .42; if (!still) spin += dt * 2.4; if (canvas.clientWidth) s.round(angle, tilt, spin); requestAnimationFrame(tick); };
  requestAnimationFrame(tick); return () => { on = false; s.stop(); };
}
