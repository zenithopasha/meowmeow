#pragma once
// Jam NTP (WIB). Di-include SETELAH "jaringan.h".
#include <time.h>
#include "esp_sntp.h"
#include <Fonts/FreeSansBold18pt7b.h>

const char* NAMA_BULAN[] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};

volatile bool baruSinkron = false;
unsigned long sinkronMillis = 0;       // 0 = belum sinkron sejak menyala
uint32_t sinkronTerakhir = 0;          // disimpan di NVS

void saatSinkron(struct timeval *tv) { baruSinkron = true; }

// ===== pengaturan dari web =====
int jamMode = 1;      // 0 mati, 1 saat menit berganti, 2 tiap beberapa detik, 3 selalu
int jamSelang = 30;   // mode 2: muncul tiap sekian detik
int jamLama = 5;      // lama tampil (detik)
int jamDari = 0;      // jam aktif mulai
int jamSampai = 0;    // jam aktif selesai (sama dengan jamDari = seharian)
bool jam24 = false;
bool paksaJam = false;              // tombol "Show now"
unsigned long paksaMulai = 0;
bool tabJam = false;                // tab Clock sedang dibuka di HP
unsigned long tabJamAkhir = 0;

bool jamDilihat() {                 // tanpa kabar 5 detik = tab sudah ditutup
  if (tabJam && millis() - tabJamAkhir > 5000) tabJam = false;
  return tabJam;
}

// apakah jam perlu tampil sekarang
bool waktunyaJam(const struct tm &t) {
  if (jamDilihat()) return true;
  if (paksaJam) {
    if (millis() - paksaMulai < jamLama * 1000UL) return true;
    paksaJam = false;
  }
  if (jamMode == 0) return false;
  if (jamDari != jamSampai) {
    bool aktif = jamDari < jamSampai ? (t.tm_hour >= jamDari && t.tm_hour < jamSampai)
                                     : (t.tm_hour >= jamDari || t.tm_hour < jamSampai);
    if (!aktif) return false;
  }
  if (jamMode == 3) return true;
  if (jamMode == 1) return (t.tm_sec + 2) % 60 < jamLama;   // mulai di detik 58
  // mode 2: kucing dulu, lalu jam di akhir tiap putaran
  if (jamLama >= jamSelang) return true;
  return millis() % (jamSelang * 1000UL) >= (jamSelang - jamLama) * 1000UL;
}

GFXcanvas1 selAngka(19, 27);           // satu kotak angka, supaya gulirnya terpotong rapi
char angkaLama[4] = {'0','0','0','0'};
char angkaBaru[4] = {'0','0','0','0'};
unsigned long mulaiGulir[4] = {0, 0, 0, 0};

void angkaGulir(int i, int x, char c) {
  if (c != angkaBaru[i]) {
    angkaLama[i] = angkaBaru[i];
    angkaBaru[i] = c;
    mulaiGulir[i] = millis();
  }
  int geser = min((millis() - mulaiGulir[i]) / 600.0f, 1.0f) * 28;
  selAngka.fillScreen(0);
  selAngka.setFont(&FreeSansBold18pt7b);
  selAngka.setTextWrap(false);
  selAngka.setTextColor(1);
  selAngka.setCursor(0, 25 + geser - 28);      // angka baru turun dari atas
  selAngka.print(angkaBaru[i]);
  if (geser < 28) {
    selAngka.setCursor(0, 25 + geser);         // angka lama keluar ke bawah
    selAngka.print(angkaLama[i]);
  }
  display.drawBitmap(x, 21, selAngka.getBuffer(), 19, 27, W);
}

// true = layar sedang dipakai jam
bool gambarJam() {
  time_t sekarang = time(nullptr);
  if (sekarang < 1700000000 || elus || sedangManja) return false;   // jam belum benar / sedang dielus
  struct tm t;
  localtime_r(&sekarang, &t);
  if (!waktunyaJam(t)) return false;

  display.clearDisplay();

  // bintang berkelip
  const uint8_t bintang[][2] = {{4,6},{15,50},{9,30},{26,12},{112,9},{122,34},{104,55},{117,58},{22,60}};
  for (int i = 0; i < 9; i++)
    if ((millis() / 400 + i * 3) % 7) display.drawPixel(bintang[i][0], bintang[i][1], W);

  // lingkaran dengan dua bola berputar
  display.drawCircle(64, 32, 29, W);
  float sudut = (millis() % 8000) / 8000.0f * TWO_PI;
  display.fillCircle(64 + round(29 * cos(sudut)), 32 + round(29 * sin(sudut)), 3, W);
  int bx = 64 - round(29 * cos(sudut)), by = 32 - round(29 * sin(sudut));
  display.fillCircle(bx, by, 3, K);
  display.drawCircle(bx, by, 3, W);

  display.fillRect(17, 20, 94, 29, K);               // latar angka dibersihkan

  int j = jam24 ? t.tm_hour : t.tm_hour % 12;
  if (!jam24 && j == 0) j = 12;
  angkaGulir(0, 19, '0' + j / 10);
  angkaGulir(1, 38, '0' + j % 10);
  angkaGulir(2, 71, '0' + t.tm_min / 10);
  angkaGulir(3, 90, '0' + t.tm_min % 10);

  // titik dua dengan AM/PM di tengahnya
  display.fillRect(62, 23, 4, 4, W);
  display.fillRect(62, 42, 4, 4, W);
  display.setTextColor(W);
  display.setCursor(59, 31);
  if (!jam24) display.print(t.tm_hour < 12 ? "AM" : "PM");

  char tanggal[8];
  snprintf(tanggal, sizeof(tanggal), "%s %d", NAMA_BULAN[t.tm_mon], t.tm_mday);
  int lebar = strlen(tanggal) * 6;
  display.fillRect(62 - lebar / 2, 9, lebar + 4, 10, K);
  display.setCursor(64 - lebar / 2, 10);
  display.print(tanggal);

  display.display();
  return true;
}

const char HALAMAN_JAM[] = R"HTML(<!DOCTYPE html>
<html lang="en">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Clock</title>
<link rel="stylesheet" href="/font.css">
<style>
html{background:#000}
body{margin:0 auto;max-width:460px;padding:24px 16px;font:16px/1.45 Inter,system-ui,sans-serif;color:#fff;text-align:center}
a{color:#fff;display:block;text-align:left}
#muka{position:relative;width:min(100%,340px);aspect-ratio:1;margin:24px auto;display:grid;place-content:center}
svg{position:absolute;inset:0;animation:putar 12s linear infinite}
@keyframes putar{to{transform:rotate(360deg)}}
#tgl{position:relative;font-weight:700}
#waktu{position:relative;display:flex;align-items:center;justify-content:center;font-size:84px;font-weight:700;line-height:1}
.a{display:inline-block;width:.62em;height:1em;overflow:hidden;position:relative}
.a i{position:absolute;inset:0;font-style:normal;transition:transform .6s,opacity .6s}
#ap{width:36px;font-size:15px;font-weight:500}
#info{color:#b4b4b4}
form{text-align:left;margin-top:24px}
label{display:block;margin:12px 0 4px;color:#b4b4b4}
select,input,button{box-sizing:border-box;width:100%;min-height:52px;padding:0 18px;font:500 16px Inter,system-ui,sans-serif;color:#fff;background:#1c1c1c;border:1px solid #666;border-radius:26px}
button{margin-top:12px;cursor:pointer}
.dua{display:grid;grid-template-columns:1fr 1fr;gap:8px}
[hidden]{display:none}
:focus-visible{outline:2px solid #fff;outline-offset:3px}
@media(prefers-reduced-motion:reduce){svg{animation:none}.a i{transition:none}}
</style>
<a href="/">Back to moods</a>
<div id="muka">
<svg viewBox="0 0 100 100" aria-hidden="true"><circle cx="50" cy="50" r="45" fill="none" stroke="#fff" stroke-opacity=".3" stroke-width=".5"/><circle cx="82" cy="18" r="3.5" fill="#fff"/><circle cx="18" cy="82" r="3.5" fill="#fff"/></svg>
<div id="tgl"></div>
<div id="waktu"><span class="a"></span><span class="a"></span><span id="ap"></span><span class="a"></span><span class="a"></span></div>
</div>
<p id="info" role="status">Loading...</p>
<form id="atur">
<label for="mode">When the clock appears on the screen</label>
<select id="mode">
<option value="1">When the minute changes</option>
<option value="2">Every few seconds</option>
<option value="3">Always</option>
<option value="0">Never</option>
</select>
<div id="bSelang"><label for="selang">Appear every (seconds, 10 to 3600)</label>
<input id="selang" type="number" min="10" max="3600" required></div>
<div id="bLama"><label for="lama">Stay for (seconds, 3 to 30)</label>
<input id="lama" type="number" min="3" max="30" required></div>
<div class="dua">
<div><label for="dari">Active from</label><select id="dari"></select></div>
<div><label for="sampai">Until</label><select id="sampai"></select></div>
</div>
<label for="f24">Format</label>
<select id="f24"><option value="0">12 hour (AM/PM)</option><option value="1">24 hour</option></select>
<button disabled id="simpan">Save</button>
<button disabled type="button" id="coba">Show now</button>
<p id="pesan" role="status"></p>
</form>
<script>
const sel = document.querySelectorAll('.a');
let selisih = null, format24 = false, terisi = false;
const $ = id => document.getElementById(id);
for (const id of ['dari', 'sampai']) for (let h = 0; h < 24; h++) $(id).add(new Option(String(h).padStart(2, '0') + ':00', h));
function sesuaikan() {
  $('bSelang').hidden = $('mode').value !== '2';
  $('bLama').hidden = $('mode').value === '3';
  $('selang').disabled = $('bSelang').hidden;
}
$('mode').onchange = sesuaikan;
async function kirim(data, pesan) {
  try {
    const r = await fetch('/jam/atur', {method: 'POST', headers: {'X-Meow': '1'},
      body: new URLSearchParams(data), signal: AbortSignal.timeout(5000)});
    $('pesan').textContent = r.ok ? pesan : await r.text();
    return r.ok;
  } catch (e) { $('pesan').textContent = 'No reply from device.'; return false; }
}
$('atur').onsubmit = async e => {
  e.preventDefault();
  const d = {};
  for (const id of ['mode', 'selang', 'lama', 'dari', 'sampai', 'f24']) d[id] = $(id).value;
  if (await kirim(d, 'Saved.')) format24 = d.f24 === '1';
};
$('coba').onclick = () => kirim({coba: 1}, 'Showing on the screen.');
function isi(s, c) {
  if (s.dataset.c === c) return;
  s.dataset.c = c;
  const lama = s.lastElementChild, baru = document.createElement('i');
  baru.textContent = c;
  baru.style.transform = 'translateY(-100%)';
  s.append(baru);
  baru.offsetHeight;
  baru.style.transform = 'none';
  if (lama) { lama.style.transform = 'translateY(100%)'; lama.style.opacity = 0; setTimeout(() => lama.remove(), 700); }
}
function tik() {
  if (selisih === null) return;
  const d = new Date(Date.now() + selisih + 7 * 3600000);   // WIB
  const j = d.getUTCHours();
  const a = String(format24 ? j : j % 12 || 12).padStart(2, '0') + String(d.getUTCMinutes()).padStart(2, '0');
  sel.forEach((s, i) => isi(s, a[i]));
  document.getElementById('ap').textContent = format24 ? ':' : j < 12 ? 'AM' : 'PM';
  document.getElementById('tgl').textContent = d.toLocaleDateString('en-US', {month: 'short', day: 'numeric', timeZone: 'UTC'});
}
async function cek() {
  const info = document.getElementById('info');
  try {
    const r = await (await fetch('/jam/status', {cache: 'no-store', signal: AbortSignal.timeout(3000)})).json();
    selisih = r.waktu ? r.waktu * 1000 - Date.now() : null;
    format24 = !!r.f24;
    if (!terisi) {          // isi formulir sekali saja, supaya ketikan tidak tertimpa
      for (const id of ['mode', 'selang', 'lama', 'dari', 'sampai', 'f24']) $(id).value = r[id];
      sesuaikan();
      terisi = true;
      $('simpan').disabled = $('coba').disabled = false;
    }
    info.textContent = !r.waktu ? 'Waiting for internet time.' :
      'Internet: ' + (r.internet ? 'yes' : 'no') + '. Last sync: ' +
      (r.sinkron ? new Date(r.sinkron * 1000).toLocaleString('id-ID', {timeZone: 'Asia/Jakarta'}) : 'never');
  } catch (e) { info.textContent = 'No reply from device.'; }
  setTimeout(cek, 10000);
}
setInterval(tik, 500);
cek();
</script>
)HTML";

void jamStatus() {
  time_t s = time(nullptr);
  // internet dinilai dari sinkron waktu dalam 2 jam terakhir
  bool online = WiFi.status() == WL_CONNECTED && sinkronMillis && millis() - sinkronMillis < 7200000UL;
  String j = "{\"waktu\":" + String((uint32_t)(s > 1700000000 ? s : 0)) +
             ",\"sinkron\":" + String(sinkronTerakhir) +
             ",\"internet\":" + (online ? "true" : "false") +
             ",\"mode\":" + String(jamMode) + ",\"selang\":" + String(jamSelang) +
             ",\"lama\":" + String(jamLama) + ",\"dari\":" + String(jamDari) +
             ",\"sampai\":" + String(jamSampai) + ",\"f24\":" + String(jam24 ? 1 : 0) + "}";
  server.send(200, "application/json", j);
}

// dipanggil halaman tiap 2 detik selama tab Clock terbuka
void jamLihat() {
  tabJam = server.arg("s") != "0";
  tabJamAkhir = millis();
  jamStatus();
}

// ambil angka dari permintaan, dijaga dalam batas
int angkaArg(const char* nama, int lama, int bawah, int atas) {
  if (!server.hasArg(nama)) return lama;
  return constrain((int)server.arg(nama).toInt(), bawah, atas);
}

void jamAtur() {
  if (!permintaanSah()) return;
  if (server.hasArg("coba")) {
    if (time(nullptr) < 1700000000) {
      server.send(409, "text/plain", "Time not synced yet. Connect to home Wi-Fi first.");
      return;
    }
    paksaJam = true;
    paksaMulai = millis();
  } else {
    jamMode   = angkaArg("mode", jamMode, 0, 3);
    jamSelang = angkaArg("selang", jamSelang, 10, 3600);
    jamLama   = angkaArg("lama", jamLama, 3, 30);
    jamDari   = angkaArg("dari", jamDari, 0, 23);
    jamSampai = angkaArg("sampai", jamSampai, 0, 23);
    jam24     = angkaArg("f24", jam24, 0, 1);
    simpanan.putInt("jamMode", jamMode);
    simpanan.putInt("jamSelang", jamSelang);
    simpanan.putInt("jamLama", jamLama);
    simpanan.putInt("jamDari", jamDari);
    simpanan.putInt("jamSampai", jamSampai);
    simpanan.putBool("jam24", jam24);
  }
  server.send(200, "text/plain", "OK");
}

// WiFi dan Clock jadi tab di halaman utama, seperti Moods dan Photo
const char TAB_TAMBAHAN[] = R"HTML(<script>
(() => {
  const nav = document.querySelector('nav'), main = document.querySelector('main');
  nav.querySelectorAll('a').forEach(a => a.remove());
  const gayaDalam = 'html,body{background:transparent!important;color-scheme:dark}body::before,body>a,a.b,#muka{display:none!important}body{padding:8px 0!important}h1{display:none}';
  [['hWifi', 'WiFi', '/wifi'], ['hJam', 'Clock', '/jam']].forEach(([id, nama, alamat]) => {
    const t = document.createElement('button');
    t.type = 'button'; t.className = 'btn'; t.textContent = nama;
    t.dataset.hal = id; t.setAttribute('aria-pressed', false);
    nav.append(t);
    const bagian = document.createElement('section'), bingkai = document.createElement('iframe');
    bagian.id = id; bagian.hidden = true;
    bingkai.title = nama; bingkai.dataset.src = alamat;
    bingkai.style.cssText = 'display:block;width:100%;height:520px;border:0;color-scheme:dark';
    bingkai.onload = () => {
      const d = bingkai.contentDocument;
      if (!d || !d.body) return;
      const g = d.createElement('style'); g.textContent = gayaDalam; d.head.append(g);
      setInterval(() => { if (!bagian.hidden) bingkai.style.height = d.body.offsetHeight + 24 + 'px'; }, 300);
    };
    bagian.append(bingkai);
    main.append(bagian);
  });
  // tiruan layar OLED saat tab Clock dibuka
  const layar = document.getElementById('layar'), kanvas = document.createElement('canvas');
  kanvas.width = 512; kanvas.height = 256;
  kanvas.setAttribute('aria-label', 'Clock on the screen');
  const gaya = document.createElement('style');
  gaya.textContent = '#layar.jam #k,#layar.jam #c{display:none!important}#layar:not(.jam) #lj{display:none}#layar #lj{width:92%;height:auto;image-rendering:auto}';
  kanvas.id = 'lj';
  document.head.append(gaya);
  layar.append(kanvas);
  const d = kanvas.getContext('2d');
  let buka = false, info = null, selisih = 0, lama = '', baru = '', mulai = 0;
  async function lapor() {
    try {
      const r = await (await fetch('/jam/lihat?s=' + (buka ? 1 : 0), {cache: 'no-store', signal: AbortSignal.timeout(3000)})).json();
      info = r; selisih = r.waktu * 1000 - Date.now();
    } catch (e) {}
  }
  setInterval(() => { if (buka && !document.hidden) lapor(); }, 2000);
  function gambar() {
    if (!buka) return;
    requestAnimationFrame(gambar);
    d.setTransform(4, 0, 0, 4, 0, 0);
    d.clearRect(0, 0, 128, 64);
    d.fillStyle = d.strokeStyle = '#fff';
    d.textAlign = 'center';
    if (!info || !info.waktu) { d.font = '8px monospace'; d.fillText('Waiting for time', 64, 35); return; }
    const w = new Date(Date.now() + selisih + 7 * 3600000), j = w.getUTCHours();
    const t = String(info.f24 ? j : j % 12 || 12).padStart(2, '0') + String(w.getUTCMinutes()).padStart(2, '0');
    if (t !== baru) { lama = baru || t; baru = t; mulai = performance.now(); }
    const geser = Math.min((performance.now() - mulai) / 600, 1) * 28;
    [[4,6],[15,50],[9,30],[26,12],[112,9],[122,34],[104,55],[117,58],[22,60]].forEach(([x, y], i) => {
      if ((Math.floor(performance.now() / 400) + i * 3) % 7) d.fillRect(x, y, 1, 1);
    });
    d.lineWidth = 1;
    d.beginPath(); d.arc(64, 32, 29, 0, 7); d.stroke();
    const a = (performance.now() % 8000) / 8000 * 2 * Math.PI, bx = 29 * Math.cos(a), by = 29 * Math.sin(a);
    d.beginPath(); d.arc(64 + bx, 32 + by, 3, 0, 7); d.fill();
    d.fillStyle = '#000'; d.beginPath(); d.arc(64 - bx, 32 - by, 3, 0, 7); d.fill(); d.stroke();
    d.fillRect(17, 20, 94, 29);
    d.fillStyle = '#fff';
    d.font = 'bold 29px Arial, sans-serif';
    [28, 47, 80, 99].forEach((x, i) => {
      d.save(); d.beginPath(); d.rect(x - 9, 21, 19, 27); d.clip();
      if (lama[i] === baru[i] || geser >= 28) d.fillText(baru[i], x, 46);
      else { d.fillText(baru[i], x, 18 + geser); d.fillText(lama[i], x, 46 + geser); }
      d.restore();
    });
    d.fillRect(62, 23, 4, 4); d.fillRect(62, 42, 4, 4);
    d.font = '8px monospace';
    if (!info.f24) d.fillText(j < 12 ? 'AM' : 'PM', 64, 37);
    d.fillText(w.toLocaleDateString('en-US', {month: 'short', day: 'numeric', timeZone: 'UTC'}), 64, 16);
  }
  function lihatJam(ya) {
    if (ya === buka) return;
    buka = ya;
    layar.classList.toggle('jam', ya);
    lapor();
    if (ya) gambar();
  }

  const menu = nav.querySelectorAll('button');
  menu.forEach(m => m.onclick = () => menu.forEach(x => {
    x.setAttribute('aria-pressed', x === m);
    const bagian = document.getElementById(x.dataset.hal);
    bagian.hidden = x !== m;
    if (x === m) lihatJam(x.dataset.hal === 'hJam');
    const f = bagian.querySelector('iframe');
    if (x === m && f && !f.getAttribute('src')) f.src = f.dataset.src;
  }));
})();
</script>)HTML";

void halamanTab() {
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html; charset=utf-8", "");
  server.sendContent_P(HALAMAN);
  server.sendContent_P(TAB_TAMBAHAN);
  server.sendContent("");
}

// panggil di setup(), setelah wifiMulai()
void jamMulai() {
  sinkronTerakhir = simpanan.getULong("sinkron", 0);
  jamMode   = simpanan.getInt("jamMode", 1);
  jamSelang = simpanan.getInt("jamSelang", 30);
  jamLama   = simpanan.getInt("jamLama", 5);
  jamDari   = simpanan.getInt("jamDari", 0);
  jamSampai = simpanan.getInt("jamSampai", 0);
  jam24     = simpanan.getBool("jam24", false);
  sntp_set_time_sync_notification_cb(saatSinkron);
  configTzTime("WIB-7", "pool.ntp.org", "time.google.com");
  server.on("/", halamanTab);   // didaftarkan lebih dulu, jadi ini yang dipakai
  server.on("/jam", []() { server.send_P(200, "text/html; charset=utf-8", HALAMAN_JAM); });
  server.on("/jam/status", jamStatus);
  server.on("/jam/lihat", jamLihat);
  server.on("/jam/atur", HTTP_POST, jamAtur);
}

// panggil di loop()
void jamLoop() {
  // saat foto tampil, loop() berhenti lebih awal, jadi jam digambar dari sini
  static bool menutupiFoto = false;
  static unsigned long gambarAkhir = 0;
  if (tampilFoto && millis() - gambarAkhir >= 30) {
    gambarAkhir = millis();
    time_t s = time(nullptr);
    struct tm t;
    localtime_r(&s, &t);
    bool perlu = (jamDilihat() || paksaJam) && waktunyaJam(t) && gambarJam();
    if (menutupiFoto && !perlu) gambarFoto();
    menutupiFoto = perlu;
  }
  if (!tampilFoto) menutupiFoto = false;

  if (!baruSinkron) return;
  baruSinkron = false;
  sinkronMillis = millis();
  if (!sinkronMillis) sinkronMillis = 1;
  sinkronTerakhir = time(nullptr);
  simpanan.putULong("sinkron", sinkronTerakhir);
}
