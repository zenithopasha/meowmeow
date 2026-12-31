#pragma once
// Layar OLED WiFi (Pohon Yggdrasil + Info Jaringan & Speed Test).
// Di-include SETELAH "animasicuaca.h".

bool tabWifi = false;
unsigned long tabWifiAkhir = 0;
bool paksaWifi = false;
unsigned long paksaWifiMulai = 0;

float wifiMbps = 0;
int wifiPingMs = 0;
int wifiAnim = 0;           // 0: Bolak-balik 80ms, 1: 1-garis 80ms, 2: 1-garis 150ms, 3: 2-3 garis 250ms, 4: 2-3 garis 350ms, 5: 2-3 garis 1000ms, 6: Yggdrasil
bool perluTesWifi = false;
unsigned long wifiTesTerakhir = 0;

bool wifiDilihat() {
  if (tabWifi && millis() - tabWifiAkhir > 5000) tabWifi = false;
  return tabWifi;
}

void jalankanTesWifi() {
  perluTesWifi = false;
  if (WiFi.status() != WL_CONNECTED) {
    wifiMbps = 0;
    wifiPingMs = 0;
    return;
  }
  HTTPClient http;
  http.setTimeout(4000);
  unsigned long t0 = millis();
  if (!http.begin("http://speed.cloudflare.com/__down?bytes=32768")) return;
  int code = http.GET();
  unsigned long tHdr = millis();
  if (code == 200) {
    wifiPingMs = max(1, (int)(tHdr - t0));
    WiFiClient *stream = http.getStreamPtr();
    uint8_t buf[512];
    size_t total = 0;
    unsigned long tStart = millis();
    while (http.connected() && total < 32768 && millis() - tStart < 3500) {
      size_t avail = stream->available();
      if (avail) {
        int r = stream->readBytes(buf, min(avail, sizeof(buf)));
        if (r > 0) total += r;
      } else {
        delay(1);
      }
    }
    unsigned long dur = max(1UL, millis() - tStart);
    if (total > 0) {
      wifiMbps = (total * 8.0f) / (dur * 1000.0f);
    }
  }
  http.end();
  wifiTesTerakhir = millis();
}

const char* kualitasSinyal(int rssi) {
  if (rssi >= -60) return "Great";
  if (rssi >= -72) return "Good";
  if (rssi >= -82) return "Fair";
  return "Weak";
}

// ===== Animasi Pohon Yggdrasil (kiri x=0..44) =====
void gambarYggdrasil(bool online) {
  unsigned long ms = millis();
  float t = ms / 1000.0f;

  // Lengkungan akar & tanah di dasar
  display.drawFastHLine(3, 61, 38, W);
  display.drawFastHLine(8, 62, 28, W);
  // Akar menjalar simetris & organik
  display.drawLine(21, 52, 13, 61, W);
  display.drawLine(20, 54, 7, 61, W);
  display.drawLine(16, 58, 4, 60, W);
  display.drawLine(23, 52, 31, 61, W);
  display.drawLine(24, 54, 37, 61, W);
  display.drawLine(28, 58, 40, 60, W);
  display.drawLine(22, 53, 22, 62, W);

  // Batang utama meruncing (tebal di bawah, ramping di atas)
  for (int y = 28; y <= 55; y++) {
    float p = (y - 28) / 27.0f;           // 0 atas, 1 bawah
    int hw = 1 + (int)(p * p * 3.5f);     // setengah lebar: 1..4 px
    int cx = 22 + (int)roundf(sinf(p * 3.2f) * 1.0f);
    display.drawFastHLine(cx - hw, y, hw * 2 + 1, W);
  }
  // Alur urat kayu di batang (garis hitam tipis agar bertekstur)
  if (online) {
    int pulseY = 55 - ((ms / 75) % 28);
    display.drawPixel(22, pulseY, K);
    display.drawPixel(22, pulseY - 1, K);
  }

  // Cabang bertingkat kiri, kanan, tengah + ranting
  display.drawLine(21, 34, 11, 24, W);
  display.drawLine(21, 35, 11, 25, W);
  display.drawLine(15, 28, 7, 26, W);
  display.drawLine(13, 25, 12, 18, W);

  display.drawLine(23, 34, 33, 24, W);
  display.drawLine(23, 35, 33, 25, W);
  display.drawLine(29, 28, 37, 26, W);
  display.drawLine(31, 25, 32, 18, W);

  display.drawLine(22, 30, 22, 15, W);
  display.drawLine(22, 22, 16, 15, W);
  display.drawLine(22, 22, 28, 15, W);

  // Kanopi daun berlapis (siluet organik, bukan lingkaran kosong)
  const int8_t daun[][3] = {
    {22, 12, 7}, {15, 15, 6}, {29, 15, 6},
    {10, 21, 5}, {34, 21, 5}, {17, 21, 5}, {27, 21, 5}, {22, 17, 6}
  };
  for (int i = 0; i < 8; i++) {
    int sway = online ? (int)roundf(sinf(t * 1.4f + i * 0.9f) * 1.0f) : 0;
    display.fillCircle(daun[i][0] + sway, daun[i][1], daun[i][2], W);
  }
  // Tekstur bayangan daun di dalam kanopi supaya terlihat rimbun
  const uint8_t lubang[][2] = {
    {18,10},{25,11},{13,16},{21,15},{29,16},{9,21},{17,22},{27,22},{34,21},{22,19}
  };
  for (int i = 0; i < 10; i++) {
    int sway = online ? (int)roundf(sinf(t * 1.4f + i * 0.7f) * 1.0f) : 0;
    display.drawPixel(lubang[i][0] + sway, lubang[i][1], K);
    display.drawPixel(lubang[i][0] + sway + 1, lubang[i][1] + 1, K);
  }

  // Partikel cahaya / daun jatuh melayang lembut saat online
  if (online) {
    for (int i = 0; i < 5; i++) {
      int life = (ms / 95 + i * 11) % 36;
      int py = 22 + life;
      if (py > 59) continue;
      int px = 6 + ((i * 9 + (int)roundf(sinf(t * 1.8f + i) * 3.0f)) % 33);
      display.drawPixel(px, py, W);
    }
    // Bintang kecil berkelip di atas mahkota
    if ((ms / 380) % 4 != 0) display.drawPixel(5, 6, W);
    if ((ms / 460 + 2) % 4 != 0) display.drawPixel(38, 7, W);
    if ((ms / 520 + 1) % 4 != 0) display.drawPixel(22, 2, W);
  }
}

// ===== Animasi Garis Jam Pasir (TVA) untuk OLED 128x64 =====
void kerucutWifi(int yTepi, int yLeher, int giliran, bool grup) {
  const int GARIS = 15;
  const int AWAL[7] = {0, 2, 4, 6, 9, 11, 13};
  const int ISI[7]  = {2, 2, 2, 3, 2,  2,  2};
  for (int i = 0; i < GARIS; i++) {
    int xTepi  = 2 + i * 124 / (GARIS - 1);
    int xLeher = 64 + (xTepi - 64) / 4;
    bool tebal = grup ? (i >= AWAL[giliran] && i < AWAL[giliran] + ISI[giliran]) : (i == giliran);
    int px = xTepi, py = yTepi;
    for (int s = 1; s <= 8; s++) {
      float t = s / 8.0f;
      int x = xTepi + roundf((xLeher - xTepi) * t * t);
      int y = yTepi + roundf((yLeher - yTepi) * t);
      display.drawLine(px, py, x, y, W);
      if (tebal) {
        display.drawLine(px - 1, py, x - 1, y, W);
        display.drawLine(px + 1, py, x + 1, y, W);
      }
      px = x; py = y;
    }
  }
}

void renderWifiBuffer() {
  display.clearDisplay();
  bool ok = WiFi.status() == WL_CONNECTED;
  int rssi = ok ? WiFi.RSSI() : -100;

  if (wifiAnim == 6) {
    gambarYggdrasil(ok);
    for (int y = 2; y < 62; y += 3) display.drawPixel(44, y, W);
    display.setTextSize(1);
    display.setTextColor(W);
    String ssid = staNama.length() ? staNama : String("Not set");
    if (ssid.length() > 10) ssid = ssid.substring(0, 10);
    display.setCursor(47, 2);
    display.print(ssid);
    int bars = !ok ? 0 : (rssi >= -60 ? 4 : rssi >= -70 ? 3 : rssi >= -80 ? 2 : 1);
    for (int b = 0; b < 4; b++) {
      int bx = 114 + b * 3, bh = 2 + b * 2;
      if (b < bars) display.fillRect(bx, 9 - bh, 2, bh, W);
      else display.drawPixel(bx, 8, W);
    }
    display.setCursor(47, 15);
    if (ok) { char b[16]; snprintf(b, sizeof(b), "%ddBm %s", rssi, kualitasSinyal(rssi)); display.print(b); }
    else display.print(mencoba || jadwalAksi ? "Connecting.." : "AP Only");
    display.setCursor(47, 29);
    display.print(ok ? WiFi.localIP().toString() : String("No Home IP"));
    display.setCursor(47, 43);
    if (!ok) display.print("Spd: --");
    else if (wifiMbps > 0.01f) { char spd[18]; snprintf(spd, sizeof(spd), "%.1fMb %dms", wifiMbps, wifiPingMs); display.print(spd); }
    else display.print("Spd: testing");
    display.setCursor(47, 56);
    display.print(ok ? ("Ch" + String(WiFi.channel()) + " " + String(AP_NAMA)) : String(AP_NAMA));
    return;
  }

  const int GARIS = 15;
  const int jedaTbl[6] = {80, 80, 150, 250, 350, 1000};
  int jeda = jedaTbl[constrain(wifiAnim, 0, 5)];
  bool grup = wifiAnim >= 3;
  int giliran = 0;
  if (wifiAnim == 0) {
    int langkah = (millis() / jeda) % (2 * (GARIS - 1));
    giliran = (langkah < GARIS) ? langkah : 2 * (GARIS - 1) - langkah;
  } else if (grup) {
    giliran = (millis() / jeda) % 7;
  } else {
    giliran = (millis() / jeda) % GARIS;
  }

  display.setTextSize(1);
  display.setTextColor(W);

  // Baris atas: Nama Wi-Fi + ON/OFF di tengah + 4 bar sinyal
  String ssid = staNama.length() ? staNama : String("Not set");
  if (ssid.length() > 13) ssid = ssid.substring(0, 13);
  display.setCursor(0, 0);
  display.print(ssid);

  const char* st = ok ? "ON" : "OFF";
  int wNama = ssid.length() * 6;
  int wSt = strlen(st) * 6;
  display.setCursor((wNama + 110 - wSt) / 2, 0);
  display.print(st);

  int bars = !ok ? 0 : (rssi >= -60 ? 4 : rssi >= -70 ? 3 : rssi >= -80 ? 2 : 1);
  for (int i = 0; i < 4; i++) {
    int h = 2 + i * 2, x = 110 + i * 5;
    if (i < bars) display.fillRect(x, 8 - h, 3, h, W);
    else display.drawPixel(x + 1, 7, W);
  }

  // Baris bawah: IP di kiri, dBm di kanan
  String ip = ok ? WiFi.localIP().toString() : String("No Home IP");
  display.setCursor(0, 56);
  display.print(ip);

  char sig[10];
  if (ok) snprintf(sig, sizeof(sig), "%ddBm", rssi);
  else snprintf(sig, sizeof(sig), "AP:.4.1");
  display.setCursor(128 - (int)strlen(sig) * 6, 56);
  display.print(sig);

  // Garis kerucut atas & bawah
  kerucutWifi(10, 20, giliran, grup);
  kerucutWifi(54, 44, giliran, grup);

  // Kotak tengah: Ping (ms)
  display.fillRect(10, 20, 108, 25, K);
  display.drawRect(10, 20, 108, 25, W);
  char tengahTeks[18];
  if (!ok) {
    snprintf(tengahTeks, sizeof(tengahTeks), "%s", (mencoba || jadwalAksi) ? "Connecting" : "AP Only");
  } else if (wifiPingMs > 0) {
    snprintf(tengahTeks, sizeof(tengahTeks), "%d ms", wifiPingMs);
  } else {
    snprintf(tengahTeks, sizeof(tengahTeks), "testing..");
  }
  int tw = strlen(tengahTeks) * 6;
  display.setCursor(64 - tw / 2, 29);
  display.print(tengahTeks);
}

void wifiLihat() {
  tabWifi = server.arg("s") != "0";
  tabWifiAkhir = millis();
  bool ok = WiFi.status() == WL_CONNECTED;
  String j = "{\"ap\":\"" AP_NAMA "\",\"apip\":\"" + WiFi.softAPIP().toString() +
             "\",\"sta\":\"" + (ok ? "Connected" : mencoba || jadwalAksi ? "Connecting" : "Not connected") +
             "\",\"ssid\":\"" + amanJson(staNama) +
             "\",\"ip\":\"" + (ok ? WiFi.localIP().toString() : String()) +
             "\",\"rssi\":" + String(ok ? WiFi.RSSI() : 0) +
             ",\"mbps\":" + String(wifiMbps, 2) +
             ",\"ping\":" + String(wifiPingMs) +
             ",\"anim\":" + String(wifiAnim) +
             ",\"ch\":" + String(ok ? WiFi.channel() : 0) +
             ",\"clients\":" + String(WiFi.softAPgetStationNum()) + "}";
  server.send(200, "application/json", j);
}

void wifiTesEndpoint() {
  if (!permintaanSah()) return;
  if (server.hasArg("anim")) {
    wifiAnim = angkaArg("anim", wifiAnim, 0, 6);
    simpanan.putInt("wAnim", wifiAnim);
    server.send(200, "text/plain", "OK");
    return;
  }
  if (server.hasArg("coba")) {
    paksaWifi = true;
    paksaWifiMulai = millis();
    server.send(200, "text/plain", "OK");
    return;
  }
  if (WiFi.status() != WL_CONNECTED) {
    server.send(400, "text/plain", "Connect Home Wi-Fi first.");
    return;
  }
  perluTesWifi = true;
  server.send(200, "text/plain", "OK");
}

const char SKRIP_WIFI[] = R"HTML(<style>
#layar.wifi #k,#layar.wifi #c,#layar.wifi #lj,#layar.wifi #lc{display:none!important}
#layar:not(.wifi) #lw{display:none}
#layar #lw{width:92%;height:auto;image-rendering:auto}
</style>
<script>
(() => {
  const el = id => document.getElementById(id), layar = el('layar');
  const dl = document.querySelector('#hWifi dl');
  if (dl) dl.insertAdjacentHTML('beforeend', '<dt>Speed</dt><dd id="w_spd">-</dd><dt>Ping</dt><dd id="w_png">-</dd>');
  const wPesan = el('w_pesan');
  if (wPesan) wPesan.insertAdjacentHTML('beforebegin',
    '<label for="w_anim" style="display:block;margin:8px 0 4px;color:var(--redup)">Wi-Fi screen animation</label>' +
    '<select id="w_anim" style="box-sizing:border-box;width:100%;min-height:48px;margin:0 0 8px;padding:0 16px;font:16px var(--font);color:var(--teks);background:#1c1c1c;border:1px solid var(--garis);border-radius:24px;color-scheme:dark">' +
    '<option value="0">TVA Bolak-balik (80ms, 1 line)</option>' +
    '<option value="1">TVA 1-Line Fast (80ms)</option>' +
    '<option value="2">TVA 1-Line Medium (150ms)</option>' +
    '<option value="3">TVA 2-3 Lines Fast (250ms)</option>' +
    '<option value="4">TVA 2-3 Lines Slow (350ms)</option>' +
    '<option value="5">TVA 2-3 Lines Super Slow (1000ms)</option>' +
    '<option value="6">Yggdrasil Tree</option>' +
    '</select>' +
    '<div class="dua"><button type="button" class="btn tengah" id="w_tes">Speed test</button>' +
    '<button type="button" class="btn tengah" id="w_coba">Show on screen</button></div>');

  const kw = document.createElement('canvas');
  kw.width = 512; kw.height = 256; kw.id = 'lw';
  layar.append(kw);
  const dw = kw.getContext('2d');
  let infoW = null, wAnimTerisi = false;

  async function cekWifiExt() {
    const buka = !el('hWifi').hidden;
    try {
      const r = await (await fetch('/wifi/lihat?s=' + (buka ? 1 : 0), {cache: 'no-store', signal: AbortSignal.timeout(3000)})).json();
      infoW = r;
      if (!wAnimTerisi && el('w_anim') && r.anim !== undefined) {
        el('w_anim').value = r.anim;
        wAnimTerisi = true;
      }
      if (el('w_spd')) el('w_spd').textContent = r.sta === 'Connected'
        ? (r.mbps > 0 ? r.mbps.toFixed(1) + ' Mbps' : 'Not tested')
        : '-';
      if (el('w_png')) el('w_png').textContent = r.sta === 'Connected'
        ? (r.ping > 0 ? r.ping + ' ms' : 'Not tested')
        : '-';
    } catch (e) {}
  }

  if (el('w_anim')) el('w_anim').onchange = async () => {
    try {
      const r = await fetch('/wifi/tes', {method: 'POST', headers: {'X-Meow': '1'}, body: new URLSearchParams({anim: el('w_anim').value})});
      if (r.ok && infoW) infoW.anim = Number(el('w_anim').value);
      el('w_pesan').textContent = r.ok ? 'Animation updated.' : await r.text();
    } catch (e) {}
  };
  if (el('w_tes')) el('w_tes').onclick = async () => {
    el('w_pesan').textContent = 'Testing speed...';
    try {
      const r = await fetch('/wifi/tes', {method: 'POST', headers: {'X-Meow': '1'}});
      el('w_pesan').textContent = r.ok ? 'Testing...' : await r.text();
      setTimeout(cekWifiExt, 2500);
    } catch (e) { el('w_pesan').textContent = 'No reply from device.'; }
  };
  if (el('w_coba')) el('w_coba').onclick = async () => {
    try {
      const r = await fetch('/wifi/tes', {method: 'POST', headers: {'X-Meow': '1'}, body: new URLSearchParams({coba: 1})});
      el('w_pesan').textContent = r.ok ? 'Showing on screen.' : await r.text();
    } catch (e) {}
  };

  function animWifi(ms) {
    requestAnimationFrame(animWifi);
    const buka = !el('hWifi').hidden;
    layar.classList.toggle('wifi', buka);
    if (!buka) return;
    dw.setTransform(4, 0, 0, 4, 0, 0);
    dw.clearRect(0, 0, 128, 64);
    dw.fillStyle = dw.strokeStyle = '#fff';
    const ok = infoW && infoW.sta === 'Connected';
    const mode = el('w_anim') ? Number(el('w_anim').value) : (infoW ? infoW.anim : 0);
    if (mode === 6) {
      const t = ms / 1000;
      dw.fillRect(3, 61, 38, 1); dw.fillRect(8, 62, 28, 1);
      dw.lineWidth = 1.1; dw.beginPath();
      dw.moveTo(21,52); dw.lineTo(13,61); dw.moveTo(20,54); dw.lineTo(7,61); dw.moveTo(16,58); dw.lineTo(4,60);
      dw.moveTo(23,52); dw.lineTo(31,61); dw.moveTo(24,54); dw.lineTo(37,61); dw.moveTo(28,58); dw.lineTo(40,60);
      dw.moveTo(22,53); dw.lineTo(22,62);
      dw.moveTo(21,34); dw.lineTo(11,24); dw.moveTo(15,28); dw.lineTo(7,26); dw.moveTo(13,25); dw.lineTo(12,18);
      dw.moveTo(23,34); dw.lineTo(33,24); dw.moveTo(29,28); dw.lineTo(37,26); dw.moveTo(31,25); dw.lineTo(32,18);
      dw.moveTo(22,30); dw.lineTo(22,15); dw.moveTo(22,22); dw.lineTo(16,15); dw.moveTo(22,22); dw.lineTo(28,15);
      dw.stroke();
      for (let y = 28; y <= 55; y++) {
        const p = (y - 28) / 27, hw = 1 + Math.floor(p * p * 3.5);
        dw.fillRect(22 + Math.round(Math.sin(p * 3.2)) - hw, y, hw * 2 + 1, 1);
      }
      dw.fillStyle = '#fff';
      [[22,12,7],[15,15,6],[29,15,6],[10,21,5],[34,21,5],[17,21,5],[27,21,5],[22,17,6]].forEach(([x,y,r], i) => {
        const sw = ok ? Math.round(Math.sin(t * 1.4 + i * 0.9)) : 0;
        dw.beginPath(); dw.arc(x + sw, y, r, 0, 7); dw.fill();
      });
      for (let y = 2; y < 62; y += 3) dw.fillRect(44, y, 1, 1);
      dw.textAlign = 'left'; dw.font = '7px monospace';
      dw.fillText((infoW && infoW.ssid) ? infoW.ssid.slice(0, 10) : 'Not set', 47, 8);
      const rssi = ok ? infoW.rssi : -100, bars = !ok ? 0 : (rssi >= -60 ? 4 : rssi >= -70 ? 3 : rssi >= -80 ? 2 : 1);
      for (let b = 0; b < 4; b++) { const bx = 114 + b * 3, bh = 2 + b * 2; if (b < bars) dw.fillRect(bx, 9 - bh, 2, bh); else dw.fillRect(bx, 8, 1, 1); }
      dw.fillText(ok ? (rssi + 'dBm') : (infoW ? infoW.sta : '...'), 47, 20);
      dw.fillText(ok ? infoW.ip : 'No Home IP', 47, 33);
      dw.fillText(ok ? (infoW.mbps > 0 ? infoW.mbps.toFixed(1) + 'Mb ' + infoW.ping + 'ms' : 'Spd: ready') : 'Spd: --', 47, 46);
      dw.fillText(ok ? ('Ch' + infoW.ch) : 'Meowmochi', 47, 59);
      return;
    }
    const GARIS = 15, jedaTbl = [80, 80, 150, 250, 350, 1000], jeda = jedaTbl[mode] || 80, grup = mode >= 3;
    const AWAL = [0, 2, 4, 6, 9, 11, 13], ISI = [2, 2, 2, 3, 2, 2, 2];
    let giliran = 0;
    if (mode === 0) { const lk = Math.floor(ms / jeda) % (2 * (GARIS - 1)); giliran = lk < GARIS ? lk : 2 * (GARIS - 1) - lk; }
    else if (grup) giliran = Math.floor(ms / jeda) % 7;
    else giliran = Math.floor(ms / jeda) % GARIS;

    dw.textAlign = 'left'; dw.font = '7px monospace';
    const ssid = (infoW && infoW.ssid) ? infoW.ssid.slice(0, 13) : 'Not set';
    dw.fillText(ssid, 0, 7);
    const st = ok ? 'ON' : 'OFF';
    dw.fillText(st, Math.round((ssid.length * 4.5 + 110 - st.length * 4.5) / 2), 7);
    const rssi = ok ? infoW.rssi : -100;
    const bars = !ok ? 0 : (rssi >= -60 ? 4 : rssi >= -70 ? 3 : rssi >= -80 ? 2 : 1);
    for (let i = 0; i < 4; i++) {
      const h = 2 + i * 2, x = 110 + i * 5;
      if (i < bars) dw.fillRect(x, 8 - h, 3, h); else dw.fillRect(x + 1, 7, 1, 1);
    }
    dw.fillText(ok ? infoW.ip : 'No Home IP', 0, 62);
    dw.textAlign = 'right';
    dw.fillText(ok ? (rssi + 'dBm') : 'AP:.4.1', 128, 62);

    const kerucut = (yTepi, yLeher) => {
      for (let i = 0; i < GARIS; i++) {
        const xTepi = 2 + i * 124 / (GARIS - 1);
        const xLeher = 64 + (xTepi - 64) / 4;
        const tebal = grup ? (i >= AWAL[giliran] && i < AWAL[giliran] + ISI[giliran]) : (i === giliran);
        dw.lineWidth = tebal ? 2.2 : 0.8;
        dw.beginPath();
        dw.moveTo(xTepi, yTepi);
        for (let s = 1; s <= 8; s++) {
          const t = s / 8;
          dw.lineTo(xTepi + (xLeher - xTepi) * t * t, yTepi + (yLeher - yTepi) * t);
        }
        dw.stroke();
      }
    };
    kerucut(10, 20);
    kerucut(54, 44);

    dw.fillStyle = '#000'; dw.fillRect(10, 20, 108, 25);
    dw.strokeStyle = '#fff'; dw.lineWidth = 1; dw.strokeRect(10, 20, 108, 25);
    dw.fillStyle = '#fff'; dw.textAlign = 'center'; dw.font = '8px monospace';
    const tengah = !ok ? (infoW ? infoW.sta : '...') : (infoW.ping > 0 ? infoW.ping + ' ms' : 'testing..');
    dw.fillText(tengah, 64, 35);
  }

  setInterval(() => { if (!document.hidden && !el('hWifi').hidden) cekWifiExt(); }, 2000);
  document.querySelectorAll('nav button').forEach(b => b.addEventListener('click', () => setTimeout(cekWifiExt, 50)));
  requestAnimationFrame(animWifi);
})();
</script>)HTML";

void halamanUtamaLengkap() {
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html; charset=utf-8", "");
  server.sendContent_P(HALAMAN);
  server.sendContent_P(TAB_LENGKAP);
  server.sendContent_P(SKRIP_CUACA);
  server.sendContent_P(SKRIP_WIFI);
  server.sendContent("");
}

void wifiLayarMulai() {
  wifiAnim = constrain(simpanan.getInt("wAnim", 0), 0, 6);
  server.on("/wifi/lihat", wifiLihat);
  server.on("/wifi/tes", HTTP_POST, wifiTesEndpoint);
}

void wifiLayarLoop() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (perluTesWifi || (wifiTesTerakhir == 0 && millis() > 8000)) {
    jalankanTesWifi();
  }
}
