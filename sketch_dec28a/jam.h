#pragma once
// Jam NTP (WIB) + Pengaturan Tampilan Siklus. Di-include SETELAH "jaringan.h".
#include <time.h>
#include "esp_sntp.h"
#include <Fonts/FreeSansBold18pt7b.h>

const char* NAMA_BULAN[] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};

volatile bool baruSinkron = false;
unsigned long sinkronMillis = 0;       // 0 = belum sinkron sejak menyala
uint32_t sinkronTerakhir = 0;          // disimpan di NVS

void saatSinkron(struct timeval *tv) { baruSinkron = true; }

// ===== pengaturan jam dari web =====
int jamTema = 0;      // 0 Orbital, 1 Flip Clock
int jamMode = 4;      // 0 mati, 1 saat menit berganti, 2 tiap beberapa detik, 3 selalu, 4 ikut siklus Display
int jamSelang = 30;   // mode 2: muncul tiap sekian detik
int jamLama = 6;      // lama tampil (detik)
int jamDari = 0;      // jam aktif mulai
int jamSampai = 0;    // jam aktif selesai (sama dengan jamDari = seharian)
bool jam24 = false;
bool paksaJam = false;              // tombol "Show now"
unsigned long paksaMulai = 0;
bool tabJam = false;                // tab Clock sedang dibuka di HP
unsigned long tabJamAkhir = 0;

// ===== pengaturan siklus Display (0=Cat, 1=Clock, 2=Weather, 3=Photo, 4=WiFi) =====
bool layarAktif[5] = {true, true, true, false, false};
uint8_t layarUrutan[5] = {0, 1, 2, 3, 4};
int layarDurasi[5] = {20, 6, 6, 6, 8};    // detik tiap layar saat siklus
bool transisiAktif = true;

// ===== transisi slide antar layar (1KB buffer) =====
uint8_t bufLama[1024];
bool punyaBufLama = false;
int layarLalu = 0;
bool sedangTransisi = false;
unsigned long mulaiTransisi = 0;
const unsigned long DURASI_TRANSISI = 360;

void mulaiGeserLayar() {
  if (!transisiAktif || !punyaBufLama) return;
  sedangTransisi = true;
  mulaiTransisi = millis();
}

void terapkanTransisi() {
  uint8_t* buf = display.getBuffer();
  if (sedangTransisi) {
    float t = (millis() - mulaiTransisi) / (float)DURASI_TRANSISI;
    if (t >= 1.0f) {
      sedangTransisi = false;
    } else {
      float p = 1.0f - powf(1.0f - t, 3.0f);   // ease-out kubik
      int geser = constrain((int)roundf(p * 128.0f), 0, 128);
      if (geser > 0 && geser < 128) {
        static uint8_t gabungan[1024];
        for (int page = 0; page < 8; page++) {
          int off = page * 128;
          // layar lama keluar ke kiri
          for (int x = 0; x < 128 - geser; x++) {
            gabungan[off + x] = bufLama[off + x + geser];
          }
          // layar baru masuk dari kanan
          for (int x = 128 - geser; x < 128; x++) {
            gabungan[off + x] = buf[off + x - (128 - geser)];
          }
        }
        memcpy(buf, gabungan, 1024);
      }
    }
  }
  if (!sedangTransisi) {
    memcpy(bufLama, buf, 1024);
    punyaBufLama = true;
  }
}

bool jamDilihat() {                 // tanpa kabar 5 detik = tab sudah ditutup
  if (tabJam && millis() - tabJamAkhir > 5000) tabJam = false;
  return tabJam;
}

bool jamAktifSekarang(const struct tm &t) {
  if (jamDari == jamSampai) return true;
  return jamDari < jamSampai ? (t.tm_hour >= jamDari && t.tm_hour < jamSampai)
                             : (t.tm_hour >= jamDari || t.tm_hour < jamSampai);
}

// apakah jam perlu tampil (untuk mode override: menit / tiap sekian detik / selalu / paksa)
bool waktunyaJam(const struct tm &t) {
  if (jamDilihat()) return true;
  if (paksaJam) {
    if (millis() - paksaMulai < (unsigned long)jamLama * 1000UL) return true;
    paksaJam = false;
  }
  if (jamMode == 0 || jamMode == 4) return false;
  if (!jamAktifSekarang(t)) return false;
  if (jamMode == 3) return true;
  if (jamMode == 1) return (t.tm_sec + 2) % 60 < jamLama;   // mulai di detik 58
  // mode 2: kucing dulu, lalu jam di akhir tiap putaran
  if (jamLama >= jamSelang) return true;
  return millis() % ((unsigned long)jamSelang * 1000UL) >= (unsigned long)(jamSelang - jamLama) * 1000UL;
}

GFXcanvas1 selAngka(19, 27);           // satu kotak angka, supaya gulirnya terpotong rapi
char angkaLama[4] = {'0','0','0','0'};
char angkaBaru[4] = {'0','0','0','0'};
unsigned long mulaiGulir[4] = {0, 0, 0, 0};

void angkaGulir(int i, int x, int y, char c) {
  if (c != angkaBaru[i]) {
    angkaLama[i] = angkaBaru[i];
    angkaBaru[i] = c;
    mulaiGulir[i] = millis();
  }
  float t = min((millis() - mulaiGulir[i]) / 550.0f, 1.0f);
  float p = 1.0f - powf(1.0f - t, 3.0f);       // ease-out kubik
  int geser = roundf(p * 28.0f);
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
  display.drawBitmap(x, y, selAngka.getBuffer(), 19, 27, W);
}

// Tema 2: Flip Clock (2 kartu bulat, AM/PM kiri atas, garis belah di tengah)
void gambarJamFlip(const struct tm &t) {
  display.clearDisplay();
  display.drawRoundRect(4, 6, 57, 52, 7, W);
  display.drawRoundRect(67, 6, 57, 52, 7, W);

  int j = jam24 ? t.tm_hour : t.tm_hour % 12;
  if (!jam24 && j == 0) j = 12;

  angkaGulir(0, 14, 19, '0' + j / 10);
  angkaGulir(1, 34, 19, '0' + j % 10);
  angkaGulir(2, 76, 19, '0' + t.tm_min / 10);
  angkaGulir(3, 96, 19, '0' + t.tm_min % 10);

  if (!jam24) {
    display.setTextSize(1);
    display.setTextColor(W);
    display.setCursor(9, 10);
    display.print(t.tm_hour < 12 ? "AM" : "PM");
  }

  // garis belah khas flip clock di tengah digit
  display.drawFastHLine(5, 32, 55, K);
  display.drawFastHLine(68, 32, 55, K);
}

// Tema 1: Orbital (lingkaran, dua bola mengorbit, bintang berkelip)
void gambarJamOrbital(const struct tm &t) {
  display.clearDisplay();

  const uint8_t bintang[][2] = {{4,6},{15,50},{9,30},{26,12},{112,9},{122,34},{104,55},{117,58},{22,60}};
  for (int i = 0; i < 9; i++)
    if ((millis() / 400 + i * 3) % 7) display.drawPixel(bintang[i][0], bintang[i][1], W);

  display.drawCircle(64, 32, 29, W);
  float sudut = (millis() % 8000) / 8000.0f * TWO_PI;
  display.fillCircle(64 + round(29 * cos(sudut)), 32 + round(29 * sin(sudut)), 3, W);
  int bx = 64 - round(29 * cos(sudut)), by = 32 - round(29 * sin(sudut));
  display.fillCircle(bx, by, 3, K);
  display.drawCircle(bx, by, 3, W);

  display.fillRect(17, 20, 94, 29, K);

  int j = jam24 ? t.tm_hour : t.tm_hour % 12;
  if (!jam24 && j == 0) j = 12;
  angkaGulir(0, 19, 21, '0' + j / 10);
  angkaGulir(1, 38, 21, '0' + j % 10);
  angkaGulir(2, 71, 21, '0' + t.tm_min / 10);
  angkaGulir(3, 90, 21, '0' + t.tm_min % 10);

  display.fillRect(62, 23, 4, 4, W);
  display.fillRect(62, 42, 4, 4, W);
  display.setTextSize(1);
  display.setTextColor(W);
  display.setCursor(59, 31);
  if (!jam24) display.print(t.tm_hour < 12 ? "AM" : "PM");

  char tanggal[8];
  snprintf(tanggal, sizeof(tanggal), "%s %d", NAMA_BULAN[t.tm_mon], t.tm_mday);
  int lebar = strlen(tanggal) * 6;
  display.fillRect(62 - lebar / 2, 9, lebar + 4, 10, K);
  display.setCursor(64 - lebar / 2, 10);
  display.print(tanggal);
}

// gambar jam ke buffer display (tanpa display.display() agar bisa ditransisi)
bool renderJamBuffer() {
  time_t sekarang = time(nullptr);
  if (sekarang < 1700000000) return false;
  struct tm t;
  localtime_r(&sekarang, &t);
  if (jamTema == 1) gambarJamFlip(t);
  else gambarJamOrbital(t);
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
#info{color:#b4b4b4}
form{text-align:left;margin-top:24px}
label{display:block;margin:12px 0 4px;color:#b4b4b4}
select,input,button{box-sizing:border-box;width:100%;min-height:52px;padding:0 18px;font:500 16px Inter,system-ui,sans-serif;color:#fff;background:#1c1c1c;border:1px solid #666;border-radius:26px}
button{margin-top:12px;cursor:pointer}
.dua{display:grid;grid-template-columns:1fr 1fr;gap:8px}
[hidden]{display:none}
</style>
<a href="/">Back to moods</a>
<p id="info" role="status">Loading...</p>
<form id="atur">
<label for="tema">Clock theme</label>
<select id="tema"><option value="0">Orbital (circle & stars)</option><option value="1">Flip Clock (retro cards)</option></select>
<label for="mode">Schedule</label>
<select id="mode">
<option value="4">Follow Display order</option>
<option value="1">When the minute changes</option>
<option value="2">Every few seconds</option>
<option value="3">Always</option>
<option value="0">Off</option>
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
let terisi = false;
const $ = id => document.getElementById(id);
for (const id of ['dari', 'sampai']) for (let h = 0; h < 24; h++) $(id).add(new Option(String(h).padStart(2, '0') + ':00', h));
function sesuaikan() {
  $('bSelang').hidden = $('mode').value !== '2';
  $('bLama').hidden = $('mode').value === '3' || $('mode').value === '4' || $('mode').value === '0';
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
  for (const id of ['tema', 'mode', 'selang', 'lama', 'dari', 'sampai', 'f24']) d[id] = $(id).value;
  await kirim(d, 'Saved.');
};
$('coba').onclick = () => kirim({coba: 1}, 'Showing on the screen.');
async function cek() {
  try {
    const r = await (await fetch('/jam/status', {cache: 'no-store', signal: AbortSignal.timeout(3000)})).json();
    if (!terisi) {
      for (const id of ['tema', 'mode', 'selang', 'lama', 'dari', 'sampai', 'f24']) $(id).value = r[id];
      sesuaikan(); terisi = true;
      $('simpan').disabled = $('coba').disabled = false;
    }
    $('info').textContent = !r.waktu ? 'Waiting for internet time.' :
      'Internet: ' + (r.internet ? 'yes' : 'no') + '. Last sync: ' +
      (r.sinkron ? new Date(r.sinkron * 1000).toLocaleString('id-ID', {timeZone: 'Asia/Jakarta'}) : 'never');
  } catch (e) { $('info').textContent = 'No reply from device.'; }
  setTimeout(cek, 10000);
}
cek();
</script>
)HTML";

void jamStatus() {
  time_t s = time(nullptr);
  bool online = WiFi.status() == WL_CONNECTED && sinkronMillis && millis() - sinkronMillis < 7200000UL;
  String j = "{\"waktu\":" + String((uint32_t)(s > 1700000000 ? s : 0)) +
             ",\"sinkron\":" + String(sinkronTerakhir) +
             ",\"internet\":" + (online ? "true" : "false") +
             ",\"tema\":" + String(jamTema) +
             ",\"mode\":" + String(jamMode) + ",\"selang\":" + String(jamSelang) +
             ",\"lama\":" + String(jamLama) + ",\"dari\":" + String(jamDari) +
             ",\"sampai\":" + String(jamSampai) + ",\"f24\":" + String(jam24 ? 1 : 0) + "}";
  server.send(200, "application/json", j);
}

void jamLihat() {
  tabJam = server.arg("s") != "0";
  tabJamAkhir = millis();
  jamStatus();
}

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
    jamTema   = angkaArg("tema", jamTema, 0, 1);
    jamMode   = angkaArg("mode", jamMode, 0, 4);
    jamSelang = angkaArg("selang", jamSelang, 10, 3600);
    jamLama   = angkaArg("lama", jamLama, 3, 30);
    jamDari   = angkaArg("dari", jamDari, 0, 23);
    jamSampai = angkaArg("sampai", jamSampai, 0, 23);
    jam24     = angkaArg("f24", jam24, 0, 1);
    simpanan.putInt("jamTema", jamTema);
    simpanan.putInt("jamMode", jamMode);
    simpanan.putInt("jamSelang", jamSelang);
    simpanan.putInt("jamLama", jamLama);
    simpanan.putInt("jamDari", jamDari);
    simpanan.putInt("jamSampai", jamSampai);
    simpanan.putBool("jam24", jam24);
  }
  server.send(200, "text/plain", "OK");
}

void jamMulai() {
  sinkronTerakhir = simpanan.getULong("sinkron", 0);
  jamTema   = constrain(simpanan.getInt("jamTema", 0), 0, 1);
  jamMode   = constrain(simpanan.getInt("jamMode", 4), 0, 4);
  jamSelang = constrain(simpanan.getInt("jamSelang", 30), 10, 3600);
  jamLama   = constrain(simpanan.getInt("jamLama", 6), 3, 30);
  jamDari   = constrain(simpanan.getInt("jamDari", 0), 0, 23);
  jamSampai = constrain(simpanan.getInt("jamSampai", 0), 0, 23);
  jam24     = simpanan.getBool("jam24", false);

  layarAktif[0] = simpanan.getBool("lAkt0", true);
  layarAktif[1] = simpanan.getBool("lAkt1", true);
  layarAktif[2] = simpanan.getBool("lAkt2", true);
  layarAktif[3] = simpanan.getBool("lAkt3", false);
  layarAktif[4] = simpanan.getBool("lAkt4", false);
  layarUrutan[0] = constrain(simpanan.getInt("lUrt0", 0), 0, 4);
  layarUrutan[1] = constrain(simpanan.getInt("lUrt1", 1), 0, 4);
  layarUrutan[2] = constrain(simpanan.getInt("lUrt2", 2), 0, 4);
  layarUrutan[3] = constrain(simpanan.getInt("lUrt3", 3), 0, 4);
  layarUrutan[4] = constrain(simpanan.getInt("lUrt4", 4), 0, 4);
  layarDurasi[0] = constrain(simpanan.getInt("lDur0", 20), 3, 120);
  layarDurasi[1] = constrain(simpanan.getInt("lDur1", 6), 3, 60);
  layarDurasi[2] = constrain(simpanan.getInt("lDur2", 6), 3, 60);
  layarDurasi[3] = constrain(simpanan.getInt("lDur3", 6), 3, 60);
  layarDurasi[4] = constrain(simpanan.getInt("lDur4", 8), 3, 60);
  transisiAktif = simpanan.getBool("transisi", true);

  sntp_set_time_sync_notification_cb(saatSinkron);
  configTzTime("WIB-7", "pool.ntp.org", "time.google.com");
  server.on("/jam", []() { server.send_P(200, "text/html; charset=utf-8", HALAMAN_JAM); });
  server.on("/jam/status", jamStatus);
  server.on("/jam/lihat", jamLihat);
  server.on("/jam/atur", HTTP_POST, jamAtur);
}

void jamLoop() {
  if (!baruSinkron) return;
  baruSinkron = false;
  sinkronMillis = millis();
  if (!sinkronMillis) sinkronMillis = 1;
  sinkronTerakhir = time(nullptr);
  simpanan.putULong("sinkron", sinkronTerakhir);
}
