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
  if (sekarang < 1700000000 || elus) return false;   // jam belum benar / sedang dielus
  struct tm t;
  localtime_r(&sekarang, &t);
  if (t.tm_sec > 2 && t.tm_sec < 58) return false;   // muncul 5 detik saat menit berganti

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

  int j = t.tm_hour % 12;
  if (j == 0) j = 12;
  angkaGulir(0, 19, '0' + j / 10);
  angkaGulir(1, 38, '0' + j % 10);
  angkaGulir(2, 71, '0' + t.tm_min / 10);
  angkaGulir(3, 90, '0' + t.tm_min % 10);

  // titik dua dengan AM/PM di tengahnya
  display.fillRect(62, 23, 4, 4, W);
  display.fillRect(62, 42, 4, 4, W);
  display.setTextColor(W);
  display.setCursor(59, 31);
  display.print(t.tm_hour < 12 ? "AM" : "PM");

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
@media(prefers-reduced-motion:reduce){svg{animation:none}.a i{transition:none}}
</style>
<a href="/">Back to moods</a>
<div id="muka">
<svg viewBox="0 0 100 100" aria-hidden="true"><circle cx="50" cy="50" r="45" fill="none" stroke="#fff" stroke-opacity=".3" stroke-width=".5"/><circle cx="82" cy="18" r="3.5" fill="#fff"/><circle cx="18" cy="82" r="3.5" fill="#fff"/></svg>
<div id="tgl"></div>
<div id="waktu"><span class="a"></span><span class="a"></span><span id="ap"></span><span class="a"></span><span class="a"></span></div>
</div>
<p id="info" role="status">Loading...</p>
<script>
const sel = document.querySelectorAll('.a');
let selisih = null;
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
  const a = String(j % 12 || 12).padStart(2, '0') + String(d.getUTCMinutes()).padStart(2, '0');
  sel.forEach((s, i) => isi(s, a[i]));
  document.getElementById('ap').textContent = j < 12 ? 'AM' : 'PM';
  document.getElementById('tgl').textContent = d.toLocaleDateString('en-US', {month: 'short', day: 'numeric', timeZone: 'UTC'});
}
async function cek() {
  const info = document.getElementById('info');
  try {
    const r = await (await fetch('/jam/status', {cache: 'no-store', signal: AbortSignal.timeout(3000)})).json();
    selisih = r.waktu ? r.waktu * 1000 - Date.now() : null;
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
             ",\"internet\":" + (online ? "true" : "false") + "}";
  server.send(200, "application/json", j);
}

// panggil di setup(), setelah wifiMulai()
void jamMulai() {
  sinkronTerakhir = simpanan.getULong("sinkron", 0);
  sntp_set_time_sync_notification_cb(saatSinkron);
  configTzTime("WIB-7", "pool.ntp.org", "time.google.com");
  server.on("/jam", []() { server.send_P(200, "text/html; charset=utf-8", HALAMAN_JAM); });
  server.on("/jam/status", jamStatus);
}

// panggil di loop()
void jamLoop() {
  if (!baruSinkron) return;
  baruSinkron = false;
  sinkronMillis = millis();
  if (!sinkronMillis) sinkronMillis = 1;
  sinkronTerakhir = time(nullptr);
  simpanan.putULong("sinkron", sinkronTerakhir);
}
