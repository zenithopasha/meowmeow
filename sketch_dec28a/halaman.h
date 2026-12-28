#pragma once
const char HALAMAN[] = R"HTML(<!DOCTYPE html>
<html lang="id">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<title>meowmeow</title>
<style>
:root{color-scheme:dark;--teks:#ededed;--redup:#b4b4b4;--isi:#e6e6e6;--garis:rgb(255 255 255/.28)}
*{box-sizing:border-box}
[hidden]{display:none!important}
body{margin:0;font:16px/1.45 system-ui,sans-serif;color:var(--teks);background:#181818 repeating-linear-gradient(100deg,#181818 0 60px,#303030 130px,#181818 210px) fixed}
.app{display:flex;min-height:100vh}
nav{display:flex;flex-direction:column;gap:12px;padding:20px 10px;background:rgb(34 34 34/.55)}
main{flex:1;width:100%;min-width:0;max-width:460px;margin:0 auto;padding:24px 16px}
h1{margin:0;font-size:36px;line-height:1.05;letter-spacing:-.03em}
h2{margin:24px 0 4px;font-size:20px}
p{margin:0 0 12px;color:var(--redup)}
#st{min-height:2.9em;margin:10px 0}
#layar{aspect-ratio:2/1;margin-top:16px;background:#000;border:8px solid #2b2b2b;border-radius:20px;display:grid;place-items:center;text-align:center;overflow:hidden;font-family:ui-monospace,monospace}
canvas{display:block;width:100%;height:100%;image-rendering:pixelated}
.grid{display:grid;grid-template-columns:repeat(2,1fr);gap:8px}
.lebar{grid-column:1/-1}
.btn{position:relative;display:flex;align-items:center;justify-content:space-between;gap:8px;min-height:56px;padding:10px 14px;font:500 15px system-ui,sans-serif;color:var(--teks);border:1px solid var(--garis);border-radius:12px;cursor:pointer;
  background:linear-gradient(180deg,rgb(255 255 255/.13),rgb(255 255 255/.02) 55%,rgb(255 255 255/.05));
  box-shadow:inset 0 1px 0 rgb(255 255 255/.28),inset 0 -1px 0 rgb(0 0 0/.3);
  -webkit-backdrop-filter:blur(14px);backdrop-filter:blur(14px)}
.btn canvas{flex:none;width:72px;height:60px;border-radius:6px;background:#000}
.btn small{display:block;color:var(--redup);font-size:12px}
.btn[aria-pressed=true] small{color:#333}
.tengah{justify-content:center}
nav .btn{justify-content:center;min-width:64px;padding:8px;border-radius:99px;font-size:13px}
@media(hover:hover){.btn:hover:not(:disabled,[aria-pressed=true]){border-color:rgb(255 255 255/.55);background-color:rgb(255 255 255/.08)}}
.btn:active:not(:disabled){transform:translateY(1px);box-shadow:inset 0 2px 4px rgb(0 0 0/.35)}
.btn[aria-pressed=true]{background:var(--isi);border-color:var(--isi);color:#181818}
.btn:disabled{cursor:wait;border-style:dashed}
.btn:disabled:not([aria-pressed=true],[aria-busy=true]){color:#777}
.btn[aria-busy=true]::after{content:"";position:absolute;right:6px;top:6px;width:12px;height:12px;border:2px solid currentColor;border-right-color:transparent;border-radius:50%;animation:putar .7s linear infinite}
@keyframes putar{to{transform:rotate(360deg)}}
input[type=file]{position:absolute;opacity:0;width:1px;height:1px}
input[type=range]{width:100%;min-height:40px;accent-color:var(--isi)}
#pv{height:auto;aspect-ratio:2/1;background:#000;border-radius:10px;margin:12px 0;touch-action:none;cursor:move}
.btn:focus-visible,input:focus-visible,input:focus-visible+.btn{outline:2px solid #fff;outline-offset:3px}
@supports not ((backdrop-filter:blur(1px)) or (-webkit-backdrop-filter:blur(1px))){.btn:not([aria-pressed=true]){background-color:#2a2a2a}}
@media(prefers-reduced-transparency:reduce){body{background:#181818}nav{background:#222}.btn:not([aria-pressed=true]){background:#2a2a2a;backdrop-filter:none;-webkit-backdrop-filter:none}}
@media(prefers-contrast:more){:root{--garis:rgb(255 255 255/.65)}}
@media(prefers-reduced-motion:reduce){.btn[aria-busy=true]::after{animation:none}}
@media(max-width:600px){
  .app{flex-direction:column-reverse}
  nav{flex-direction:row;justify-content:center;position:sticky;bottom:0;z-index:1;padding:8px 8px calc(8px + env(safe-area-inset-bottom));-webkit-backdrop-filter:blur(14px);backdrop-filter:blur(14px)}
}
</style>
<div class="app">
<nav aria-label="Menu">
<button type="button" class="btn" data-hal="ekspresi" aria-pressed="true">Ekspresi</button>
<button type="button" class="btn" data-hal="kirim" aria-pressed="false">Foto</button>
</nav>
<main>
<h1>meowmeow</h1>
<div id="layar">
<canvas id="k" width="128" height="64" role="img" aria-label="Kucing di layar"></canvas>
<canvas id="c" width="128" height="64" aria-label="Foto yang kamu kirim" hidden></canvas>
</div>
<p id="st" role="status">Menyambung ke kucing...</p>
<section id="ekspresi">
<div class="grid" id="tombol"></div>
</section>
<section id="kirim" hidden>
<h2>Kirim foto</h2>
<p>Pilih foto yang kontras, atur, lalu kirim. Tekan ekspresi untuk kembali ke kucing.</p>
<input type="file" id="f" accept="image/*"><label class="btn tengah" for="f">Pilih foto</label>
<div id="edit" hidden>
<canvas id="pv" width="128" height="64" aria-label="Pratinjau foto, geser untuk memindahkan"></canvas>
<p>Geser fotonya untuk mengatur posisi.</p>
<label for="zoom">Perkecil / perbesar</label>
<input type="range" id="zoom" min="0.3" max="4" step="0.05" value="1">
<div class="grid">
<button type="button" class="btn tengah" id="putar">Putar 90°</button>
<button type="button" class="btn tengah" id="ulang">Atur ulang</button>
<button type="button" class="btn tengah lebar" id="kirimFoto">Kirim ke kucing</button>
</div>
</div>
</section>
</main>
</div>
<script>
const $ = id => document.getElementById(id);
const menu = document.querySelectorAll('nav .btn');
menu.forEach(m => m.onclick = () => menu.forEach(x => {
  x.setAttribute('aria-pressed', x === m);
  $(x.dataset.hal).hidden = x !== m;
}));
// nama, ucapan di OLED
const E = [['Santai',0,'meow~'],['Senang',1,'im happy!'],['Marah',2,'im angry!'],
  ['Sedih',3,'im sad..'],['Tidur',4,'zzz..'],['Kaget',5,'whoa!'],['Goda',6,'meww <3']];
// ===== kucing: salinan cara gambar di sketch .ino =====
// atas, bawah, miring, pupil, senyum, mulut, nunduk, wink
const EKSPRESI = [[0,0,0,1.7,1,0,0,0],[0,.65,0,2,2,1.5,-1,0],[.3,.1,1,1.1,-1.2,0,.5,0],[.2,0,-1,2.4,-1.5,0,2,0],
  [1,0,0,1.5,.5,0,2,0],[0,0,0,2.8,0,2.5,-1,0],[.1,.15,0,2.4,2,0,0,1]];
const EKOR = [[3,2.5,0],[8,3.5,0],[13,4,0],[1.2,1,4],[1,.8,2],[.5,0,-1],[6,3.5,0]];
const KUPING = [0,-.5,1.5,3,2,-1,0];
let c;
const titik = (x,y,w=1) => { c.fillStyle = w ? '#bfeaff' : '#000'; c.fillRect(Math.round(x), Math.round(y), 1, 1); };
const kotak = (x,y,p,l,w=1) => { c.fillStyle = w ? '#bfeaff' : '#000'; c.fillRect(x,y,p,l); };
function garis(x0,y0,x1,y1) {
  x0=Math.round(x0); y0=Math.round(y0); x1=Math.round(x1); y1=Math.round(y1);
  const n = Math.max(Math.abs(x1-x0), Math.abs(y1-y0), 1);
  for (let i = 0; i <= n; i++) titik(x0+(x1-x0)*i/n, y0+(y1-y0)*i/n);
}
function bulat(x,y,r,w=1,isi=true) {
  for (let j = -r; j <= r; j++) for (let i = -r; i <= r; i++) {
    const d = Math.hypot(i,j);
    if (isi ? d <= r+.4 : Math.abs(d-r) < .5) titik(x+i,y+j,w);
  }
}
const sx = v => Math.round(64+(v-512)*.0715), sy = v => Math.round((v-95)*.0715);
const jalur = (p,dx=0,dy=0) => p.slice(1).forEach((q,i) => garis(sx(p[i][0])+dx, sy(p[i][1])+dy, sx(q[0])+dx, sy(q[1])+dy));
const hati = (x,y) => { bulat(x-3,y-2,3); bulat(x+3,y-2,3); for (let i = 0; i <= 7; i++) kotak(x-6+i, y-1+i, Math.max(13-2*i,1), 1); };

function badan(s) {
  jalur([[435,595],[420,650],[395,750],[360,830],[350,900],[362,950]]);
  jalur([[590,595],[605,650],[630,750],[670,830],[672,900],[662,950]]);
  jalur([[410,785],[435,860],[442,955]]); jalur([[615,785],[590,860],[582,955]]);
  jalur([[490,790],[495,955]]); jalur([[535,790],[525,955]]);
  jalur([[250,957],[790,957]]); jalur([[440,605],[510,620],[585,605]]);
  bulat(sx(512),sy(652),2); titik(sx(512),sy(652)+1,0);
  const e = [[665,935],[730,925],[790,880],[815,800],[800,720],[780,680],[800,645],[855,630],[860,590],[820,580],[775,610],[740,660],[735,720],[760,790],[755,840],[720,880],[672,895]];
  const b = y => Math.min(Math.max((880-y)/300,0),1);
  for (let i = 0; i < 16; i++) {
    const [p,q] = [e[i],e[i+1]];
    garis(sx(p[0])+s.goyang*b(p[1]), sy(p[1])+s.lemas*b(p[1]), sx(q[0])+s.goyang*b(q[1]), sy(q[1])+s.lemas*b(q[1]));
  }
}
function mata(m,cx,cy,kiri,atas) {
  for (let dx = -4; dx <= 4; dx++) {
    const h = 4*Math.sqrt(1-dx*dx/22), dalam = kiri ? dx : -dx;
    const y0 = -h + atas*8 + (m[2]>0 ? m[2]*(dalam+4)*.4 : 0) - (m[2]<0 ? m[2]*(4-dalam)*.4 : 0);
    const y1 = h - m[1]*8*(1-dx*dx/30);
    if (y1-y0 < 1) { titik(cx+dx, cy+Math.round(Math.min(Math.max(y1,-2),2))); continue; }
    for (let y = Math.round(y0); y <= Math.round(y1); y++) titik(cx+dx, cy+y, dx*dx+y*y <= m[3]*m[3] ? 0 : 1);
  }
  if (atas < .4 && m[1] < .4) titik(cx-1, cy-1);
  const a = kiri ? -1 : 1, yb = cy+Math.round(atas*3);
  garis(cx+a*5, yb-2, cx+a*6, yb-4);
}
function kepala(m,mood,ky,kuping,kedip,t) {
  const telinga = p => jalur(p.map(([x,y]) => [x, y + Math.min(Math.max((300-y)/200,0),1)*kuping/.0715]), 0, ky);
  telinga([[320,350],[320,270],[330,200],[345,105],[360,105],[405,185],[445,255],[475,300],[550,300],[580,255],[620,185],[665,105],[680,105],[695,200],[705,290],[705,500],[670,540],[620,575],[560,590],[460,590],[400,575],[350,540],[318,500],[320,350]]);
  telinga([[352,145],[395,240],[415,295],[375,335]]); telinga([[672,145],[628,240],[608,295],[650,335]]);
  for (const k of [[245,445,330,455],[255,515,325,495],[295,570,340,535],[780,445,700,455],[775,515,700,498],[730,570,690,540]])
    garis(sx(k[0]), sy(k[1])+ky, sx(k[2]), sy(k[3])+ky);
  const ey = sy(455)+Math.round(ky), atas = Math.max(m[0],kedip);
  mata(m,sx(410),ey,true,atas); mata(m,sx(614),ey,false,Math.max(atas,m[7]));
  if (mood === 3) for (let i = 0; i < 2; i++) {
    const x = sx(i ? 629 : 395), y = ey+7+(Math.floor(t/90)+i*6)%12;
    titik(x,y-2); kotak(x-1,y-1,3,2); titik(x,y+1);
  }
  const cx = sx(512), y = sy(510)+Math.round(ky);
  kotak(cx-1,y,3,1);
  for (let x = -4; x <= 4; x++) {
    const sn = Math.sin(Math.abs(x)/4*Math.PI);
    titik(cx+x, y+2+Math.round(m[4]*sn*.9 - (m[4]<0 ? m[4]*Math.abs(x)/4 : 0)));
  }
  if (m[5] > .5) bulat(cx,y+4,Math.round(m[5]*.8));
}
function ikon(mood,x,y) {
  if (mood === 0) { bulat(x-2,y+4,2); kotak(x,y-5,1,10); garis(x,y-5,x+4,y-2); }
  else if (mood === 1) { bulat(x,y,7,1,false); kotak(x-3,y-3,2,2); kotak(x+2,y-3,2,2); garis(x-4,y+1,x-2,y+3); kotak(x-2,y+3,5,1); garis(x+2,y+3,x+4,y+1); }
  else if (mood === 2) for (const i of [-1,1]) for (const j of [-1,1]) { kotak(i<0?x-7:x+3,y+j*2,5,1); kotak(x+i*3,j<0?y-6:y+2,1,5); }
  else if (mood === 3) { bulat(x,y,8,1,false); garis(x-5,y-1,x-2,y-2); garis(x+2,y-2,x+5,y-1); garis(x-3,y+5,x-1,y+3); kotak(x-1,y+3,3,1); garis(x+1,y+3,x+3,y+5); }
  else if (mood === 4) { bulat(x,y,7); bulat(x+4,y-2,6,0); }
  else if (mood === 5) { kotak(x-1,y-7,3,9); kotak(x-1,y+4,3,3); }
  else hati(x,y);
}

// gambar tombol: kepala saja, dipotong dari layar 128x64
const kanvasPenuh = document.createElement('canvas');
kanvasPenuh.width = 128; kanvasPenuh.height = 64;
function mini(tujuan,mood) {
  c = kanvasPenuh.getContext('2d');
  c.clearRect(0,0,128,64);
  kepala(EKSPRESI[mood], mood, 0, KUPING[mood], 0, 0);
  const d = tujuan.getContext('2d');
  d.clearRect(0,0,48,40);
  d.drawImage(kanvasPenuh, 40,0,48,40, 0,0,48,40);
}

// animasi layar utama
let mood = 0, pilihan = -1, sejak = performance.now(), fase = 0, ekorFase = 0, ky = 0;
let m = EKSPRESI[0].slice(), ekor = EKOR[0].slice(), kuping = 0, lalu = sejak;
const ikut = (v,t,laju,dt) => v+(t-v)*(1-Math.exp(-laju*dt));
function aturMood(n) { if (n !== mood) { mood = n; sejak = performance.now(); } }
function animasi(t) {
  requestAnimationFrame(animasi);
  if (t-lalu < 30) return;
  const dt = Math.min((t-lalu)/1000,.1); lalu = t;
  m = m.map((v,i) => ikut(v, EKSPRESI[mood][i], i === 7 ? 8 : 5, dt));
  ekor = ekor.map((v,i) => ikut(v, EKOR[mood][i], 3, dt));
  kuping = ikut(kuping, KUPING[mood], 6, dt);
  fase += dt*(mood === 4 ? 1.5 : 3); ekorFase += dt*ekor[0];
  ky = ikut(ky, m[6]+Math.sin(fase)*.6, 6, dt);
  const kedip = t%3500 < 250 ? Math.sin(Math.PI*(t%3500)/250) : 0;
  c = $('k').getContext('2d');
  c.clearRect(0,0,128,64);
  badan({goyang: Math.sin(ekorFase)*ekor[1], lemas: ekor[2]});
  kepala(m, mood, Math.round(ky), kuping, kedip, t);
  let huruf = Math.floor((performance.now()-sejak)/90);
  c.fillStyle = '#bfeaff'; c.font = '10px monospace'; c.textBaseline = 'top';
  E[mood][2].split(' ').forEach((kata,i) => { c.fillText(kata.slice(0,Math.max(huruf,0)), 0, 13+i*10); huruf -= kata.length; });
  if (mood === 1 || mood === 6) [14,32,98,118].forEach((x,i) => {
    const naik = (Math.floor(t/80)+i*7)%24, y = 60-naik;
    if (i%2 === 0) { kotak(x-2,y-1,2,2); kotak(x+1,y-1,2,2); kotak(x-2,y,5,1); kotak(x-1,y+1,3,1); titik(x,y+2); }
    else { const r = Math.floor(naik/4)%2+2; kotak(x-r,y,2*r+1,1); kotak(x,y-r,1,2*r+1); }
  });
  ikon(mood, 107, 22+Math.round(Math.sin(fase)*2));
}

const tombol = [-1,0,1,2,3,4,5,6].map(n => {
  const b = document.createElement('button');
  b.type = 'button';
  b.dataset.m = n;
  b.setAttribute('aria-pressed', false);
  b.className = n < 0 ? 'btn lebar' : 'btn';
  const s = document.createElement('span'), w = document.createElement('canvas');
  w.width = 48; w.height = 40;
  w.setAttribute('aria-hidden', true);
  s.textContent = n < 0 ? 'Ganti sendiri' : E[n][0];
  if (n < 0) s.insertAdjacentHTML('beforeend', '<small>tiap 4 detik</small>');
  b.append(s, w);
  mini(w, Math.max(n, 0));
  b.onclick = () => pilih(n, b);
  $('tombol').append(b);
  return b;
});

function kunci(ya) { tombol.forEach(b => b.disabled = ya); $('f').disabled = ya; $('kirimFoto').disabled = ya; }

// tampilkan keadaan yang sudah dikonfirmasi alat
function tampil(n, foto) {
  pilihan = n;
  tombol.forEach(x => x.setAttribute('aria-pressed', !foto && +x.dataset.m === n));
  // foto hanya bisa ditampilkan kalau dikirim dari halaman ini
  const adaFoto = foto && sudahKirim;
  $('c').hidden = !adaFoto;
  $('k').hidden = adaFoto;
  if (n >= 0) aturMood(n);
}
let sudahKirim = false, sibuk = false;

async function kirim(url, opsi, asal) {
  sibuk = true;
  kunci(true);
  asal.setAttribute('aria-busy', true);
  $('st').textContent = 'Mengirim...';
  try {
    const r = await fetch(url, {...opsi, signal: AbortSignal.timeout(5000)});
    if (r.ok) return true;
    $('st').textContent = 'Kucing menolak kiriman. Coba sekali lagi.';
  } catch (e) {
    $('st').textContent = 'Belum ada jawaban. Cek Wi-Fi meowmeow, lalu coba lagi.';
  } finally {
    asal.removeAttribute('aria-busy');
    kunci(false);
    sibuk = false;
  }
  return false;
}

async function pilih(n, asal) {
  if (!await kirim('/mood?m=' + n, {}, asal)) return;
  tampil(n, false);
  $('st').textContent = n < 0 ? 'Kucing ganti ekspresi sendiri.' : 'Kucing sekarang: ' + E[n][0] + '.';
}

// keadaan foto yang sedang diatur
let foto = null, putaran = 0, gx = 0, gy = 0, hasil = null, awal = null;
const pv = $('pv'), g = pv.getContext('2d', {willReadFrequently: true});

// gambar pratinjau persis seperti yang akan tampil di OLED
function gambar() {
  if (!foto) return;
  g.setTransform(1, 0, 0, 1, 0, 0);
  g.fillStyle = '#000';
  g.fillRect(0, 0, 128, 64);
  const miring = putaran % 2 === 1;
  const lebar = miring ? foto.height : foto.width;
  const tinggi = miring ? foto.width : foto.height;
  const s = Math.max(128 / lebar, 64 / tinggi) * $('zoom').value;
  const w = foto.width * s, h = foto.height * s;
  g.translate(64 + gx, 32 + gy);
  g.rotate(putaran * Math.PI / 2);
  g.drawImage(foto, -w / 2, -h / 2, w, h);
  const p = g.getImageData(0, 0, 128, 64);
  const a = [];
  for (let i = 0; i < 8192; i++)
    a[i] = 0.3 * p.data[4*i] + 0.59 * p.data[4*i+1] + 0.11 * p.data[4*i+2];
  for (let i = 0; i < 8192; i++) {
    const baru = a[i] > 127 ? 255 : 0;
    const sisa = (a[i] - baru) / 16;
    const x = i % 128;
    if (x < 127) a[i+1] += sisa * 7;
    if (i < 8064) {
      if (x > 0) a[i+127] += sisa * 3;
      a[i+128] += sisa * 5;
      if (x < 127) a[i+129] += sisa;
    }
    p.data[4*i] = p.data[4*i+1] = p.data[4*i+2] = baru;
    p.data[4*i+3] = 255;
  }
  g.putImageData(p, 0, 0);
  hasil = p;
}

function aturUlang() {
  putaran = foto.height > foto.width ? 1 : 0;   // foto tegak langsung diputar
  gx = 0; gy = 0;
  $('zoom').value = 1;
  gambar();
}

$('f').onchange = () => {
  const file = $('f').files[0];
  if (!file) return;
  const img = new Image();
  const alamat = URL.createObjectURL(file);
  img.onerror = () => {
    URL.revokeObjectURL(alamat);
    $('st').textContent = 'Browser tidak bisa membuka file itu. Pilih JPG atau PNG.';
  };
  img.onload = () => {
    URL.revokeObjectURL(alamat);
    foto = img;
    $('edit').hidden = false;
    aturUlang();
    $('st').textContent = 'Atur fotonya, lalu tekan Kirim ke kucing.';
    pv.scrollIntoView({block: 'nearest'});
  };
  img.src = alamat;
  $('f').value = '';
};

$('zoom').oninput = gambar;
$('putar').onclick = () => { putaran = (putaran + 1) % 4; gx = 0; gy = 0; gambar(); };
$('ulang').onclick = aturUlang;

pv.onpointerdown = e => { awal = {x: e.clientX, y: e.clientY}; pv.setPointerCapture(e.pointerId); };
pv.onpointerup = pv.onpointercancel = () => awal = null;
pv.onpointermove = e => {
  if (!awal) return;
  const skala = 128 / pv.clientWidth;
  gx += (e.clientX - awal.x) * skala;
  gy += (e.clientY - awal.y) * skala;
  awal = {x: e.clientX, y: e.clientY};
  gambar();
};

$('kirimFoto').onclick = async () => {
  if (!hasil) return;
  const kirimanFoto = hasil;
  const bit = new Uint8Array(1024);
  for (let i = 0; i < 8192; i++)
    if (kirimanFoto.data[4*i]) bit[i >> 3] |= 128 >> (i % 8);
  const hex = Array.from(bit, b => b.toString(16).padStart(2, '0')).join('');
  if (!await kirim('/foto', {method: 'POST', body: new URLSearchParams({d: hex})}, $('kirimFoto'))) return;
  $('c').getContext('2d').putImageData(kirimanFoto, 0, 0);
  sudahKirim = true;
  tampil(-1, true);
  $('st').textContent = 'Fotomu tampil di layar kucing.';
};

// samakan ekspresi dengan alat tiap 1 detik
let tersambung = false;
async function cek() {
  if (!sibuk) try {
    const d = await (await fetch('/status', {cache: 'no-store', signal: AbortSignal.timeout(3000)})).json();
    if (!sibuk) {
      tampil(d.m, d.foto);
      aturMood(d.mood);
      if (!tersambung) $('st').textContent = d.foto ? 'Tersambung. Foto sedang tampil di kucing.' : 'Tersambung. Pilih ekspresi.';
      tersambung = true;
    }
  } catch (e) {
    tersambung = false;
    $('st').textContent = 'Belum tersambung. Cek Wi-Fi meowmeow.';
  }
  setTimeout(cek, 1000);
}
requestAnimationFrame(animasi);
cek();
</script>
)HTML";

// memberi tahu halaman web kondisi alat
void status() {
  String j = "{\"m\":" + String(pilihan) + ",\"mood\":" + String(mood) + ",\"foto\":" + (tampilFoto ? "true" : "false") + "}";
  server.send(200, "application/json", j);
}
