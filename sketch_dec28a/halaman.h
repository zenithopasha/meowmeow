#pragma once
const char HALAMAN[] = R"HTML(<!DOCTYPE html>
<html lang="id">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>meowmeow</title>
<style>
:root{color-scheme:light dark;--bg:#e9edf0;--fg:#14181c;--mut:#4d5862;--key:#fff;--line:#c5cdd4;--sel:#14181c;--selfg:#fff}
@media(prefers-color-scheme:dark){:root{--bg:#14181c;--fg:#eef3f6;--mut:#a3afb9;--key:#20262c;--line:#353e47;--sel:#bfeaff;--selfg:#06131a}}
*{box-sizing:border-box}
body{margin:0;padding:20px 16px 32px;font:16px/1.4 system-ui,sans-serif;background:var(--bg);color:var(--fg)}
main{max-width:420px;margin:auto}
h1{font-size:22px;margin:0 0 12px}
#layar{aspect-ratio:2/1;background:#000;color:#bfeaff;border:10px solid #2b3137;border-radius:14px;display:grid;place-items:center;text-align:center;overflow:hidden;font-family:ui-monospace,monospace}
#muka{font-size:clamp(34px,13vw,58px);white-space:pre}
#kata{font-size:18px}
canvas{width:100%;height:100%;image-rendering:pixelated}
[hidden]{display:none!important}
#st{min-height:2.8em;margin:10px 0;color:var(--mut)}
.grid{display:grid;grid-template-columns:repeat(2,1fr);gap:8px}
button,.pilih{font:600 16px system-ui,sans-serif;min-height:56px;padding:10px 14px;border:1px solid var(--line);border-radius:10px;background:var(--key);color:var(--fg);cursor:pointer}
button{display:flex;justify-content:space-between;align-items:center;gap:8px}
button b{font:14px ui-monospace,monospace;white-space:pre}
button[aria-pressed=true]{background:var(--sel);color:var(--selfg);border-color:var(--sel)}
button:disabled{cursor:wait;opacity:.6}
.lebar{grid-column:1/-1}
h2{font-size:18px;margin:28px 0 4px}
p{margin:0 0 12px}
.pilih{display:block;text-align:center;line-height:34px}
input{position:absolute;opacity:0;width:1px;height:1px}
input:focus-visible+.pilih,button:focus-visible{outline:3px solid #2d8fd0;outline-offset:2px}
</style>
<main>
<h1>meowmeow</h1>
<div id="layar">
<div id="teks"><div id="muka">=^..^=</div><div id="kata"></div></div>
<canvas id="c" width="128" height="64" aria-label="Foto yang kamu kirim" hidden></canvas>
</div>
<p id="st" role="status">Menyambung ke kucing...</p>
<div class="grid" id="tombol"></div>
<h2>Kirim foto</h2>
<p>Layarnya hitam putih dan kecil, jadi pilih foto yang kontras. Tekan ekspresi untuk kembali ke kucing.</p>
<input type="file" id="f" accept="image/*"><label class="pilih" for="f">Pilih foto</label>
</main>
<script>
const $ = id => document.getElementById(id);
// nama, wajah tombol, ucapan di OLED
const E = [['Santai','=^.^=','meow~'],['Senang','=^w^=','im happy!'],['Marah','=`^´=','im angry!'],
  ['Sedih','=T_T=','im sad..'],['Tidur','=-.-=','zzz..'],['Kaget','=O.O=','whoa!'],['Goda','=^.~=','meww <3']];
const tombol = [-1,0,1,2,3,4,5,6].map(n => {
  const b = document.createElement('button');
  b.type = 'button';
  b.dataset.m = n;
  b.setAttribute('aria-pressed', false);
  if (n < 0) b.className = 'lebar';
  const s = document.createElement('span'), w = document.createElement('b');
  s.textContent = n < 0 ? 'Ganti sendiri' : E[n][0];
  w.textContent = n < 0 ? 'tiap 4 detik' : E[n][1];
  b.append(s, w);
  b.onclick = () => pilih(n);
  $('tombol').append(b);
  return b;
});

function kunci(ya) { tombol.forEach(b => b.disabled = ya); $('f').disabled = ya; }

// tampilkan keadaan yang sudah dikonfirmasi alat
function tampil(n, foto) {
  tombol.forEach(b => b.setAttribute('aria-pressed', !foto && +b.dataset.m === n));
  $('c').hidden = !foto;
  $('teks').hidden = foto;
  $('muka').textContent = n < 0 ? '=^..^=' : E[n][1];
  $('kata').textContent = n < 0 ? 'ganti sendiri' : E[n][2];
}

async function kirim(url, opsi) {
  kunci(true);
  $('st').textContent = 'Mengirim...';
  try {
    const r = await fetch(url, {...opsi, signal: AbortSignal.timeout(5000)});
    if (r.ok) return true;
    $('st').textContent = 'Kucing menolak kiriman. Coba sekali lagi.';
  } catch (e) {
    $('st').textContent = 'Belum ada jawaban. Cek Wi-Fi meowmeow, lalu coba lagi.';
  } finally {
    kunci(false);
  }
  return false;
}

async function pilih(n) {
  if (!await kirim('/mood?m=' + n)) return;
  tampil(n, false);
  $('st').textContent = n < 0 ? 'Kucing ganti ekspresi sendiri.' : 'Kucing sekarang: ' + E[n][0] + '.';
}

$('f').onchange = () => {
  const file = $('f').files[0];
  if (!file) return;
  const img = new Image();
  const alamat = URL.createObjectURL(file);
  img.onerror = () => {
    URL.revokeObjectURL(alamat);
    $('f').value = '';
    $('st').textContent = 'Browser tidak bisa membuka file itu. Pilih JPG atau PNG.';
  };
  img.onload = async () => {
    const k = document.createElement('canvas');
    k.width = 128; k.height = 64;
    const g = k.getContext('2d', {willReadFrequently: true});
    g.fillStyle = '#000';
    g.fillRect(0, 0, 128, 64);
    const s = Math.min(128 / img.width, 64 / img.height);
    const w = img.width * s, h = img.height * s;
    g.drawImage(img, (128 - w) / 2, (64 - h) / 2, w, h);
    URL.revokeObjectURL(alamat);
    const p = g.getImageData(0, 0, 128, 64);
    const a = [];
    for (let i = 0; i < 8192; i++)
      a[i] = 0.3 * p.data[4*i] + 0.59 * p.data[4*i+1] + 0.11 * p.data[4*i+2];
    const bit = new Uint8Array(1024);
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
      if (baru) bit[i >> 3] |= 128 >> (i % 8);
      p.data[4*i] = p.data[4*i+1] = p.data[4*i+2] = baru;
    }
    const hex = Array.from(bit, b => b.toString(16).padStart(2, '0')).join('');
    $('f').value = '';
    if (!await kirim('/foto', {method: 'POST', body: new URLSearchParams({d: hex})})) return;
    $('c').getContext('2d').putImageData(p, 0, 0);
    tampil(-1, true);
    $('st').textContent = 'Fotomu tampil di layar kucing.';
  };
  img.src = alamat;
};

fetch('/status', {cache: 'no-store'}).then(r => r.json()).then(d => {
  tampil(d.m, false);
  if (d.foto) {
    tombol.forEach(b => b.setAttribute('aria-pressed', false));
    $('kata').textContent = 'foto sedang tampil';
  }
  $('st').textContent = 'Tersambung. Pilih ekspresi.';
}).catch(() => $('st').textContent = 'Belum tersambung. Cek Wi-Fi meowmeow, lalu muat ulang.');
</script>
)HTML";

// memberi tahu halaman web kondisi alat
void status() {
  String j = "{\"m\":" + String(pilihan) + ",\"foto\":" + (tampilFoto ? "true" : "false") + "}";
  server.send(200, "application/json", j);
}