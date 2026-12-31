#pragma once
// Layar OLED WiFi (Pohon Yggdrasil + Info Jaringan & Speed Test).
// Di-include SETELAH "animasicuaca.h".

bool tabWifi = false;
unsigned long tabWifiAkhir = 0;
bool paksaWifi = false;
unsigned long paksaWifiMulai = 0;

float wifiMbps = 0;
int wifiPingMs = 0;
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

// ===== Animasi Pohon Yggdrasil (kiri x=0..39) =====
void gambarYggdrasil(bool online) {
  unsigned long ms = millis();
  int goyang = online ? (int)roundf(sinf(ms / 900.0f) * 1.0f) : 0;

  // Tanah & Akar menjalar
  display.drawFastHLine(4, 59, 32, W);
  display.drawLine(19, 55, 8, 62, W);
  display.drawLine(19, 55, 19, 63, W);
  display.drawLine(20, 55, 31, 62, W);
  display.drawLine(12, 59, 5, 61, W);
  display.drawLine(27, 59, 34, 61, W);

  // Batang utama
  display.drawLine(18, 55, 19, 30, W);
  display.drawLine(19, 55, 20, 30, W);
  display.drawLine(20, 55, 21, 30, W);

  // Cabang utama kiri, tengah, kanan
  display.drawLine(19, 34, 10 + goyang, 21, W);
  display.drawLine(20, 30, 20 + goyang, 14, W);
  display.drawLine(20, 34, 30 + goyang, 21, W);
  display.drawLine(14 + goyang / 2, 27, 8 + goyang, 28, W);
  display.drawLine(25 + goyang / 2, 27, 32 + goyang, 28, W);

  // Kanopi daun Yggdrasil
  display.drawCircle(20 + goyang, 12, 8, W);
  display.drawCircle(10 + goyang, 20, 6, W);
  display.drawCircle(30 + goyang, 20, 6, W);
  display.fillCircle(20 + goyang, 12, 4, W);
  display.fillCircle(10 + goyang, 20, 3, W);
  display.fillCircle(30 + goyang, 20, 3, W);

  // Partikel energi / rune mengalir dari akar ke mahkota saat online
  if (online) {
    int f = (ms / 130) % 40;
    for (int i = 0; i < 4; i++) {
      int py = 56 - ((f + i * 10) % 44);
      int px = 19 + (int)roundf(sinf((py + ms / 250.0f) * 0.25f) * (py < 28 ? 7 : 1));
      display.fillCircle(px, py, 1, W);
    }
    // Bintang kecil di sekitar mahkota
    if ((ms / 400) % 3) display.drawPixel(5, 8, W);
    if ((ms / 500 + 1) % 3) display.drawPixel(35, 9, W);
  }
}

void renderWifiBuffer() {
  display.clearDisplay();
  bool ok = WiFi.status() == WL_CONNECTED;
  int rssi = ok ? WiFi.RSSI() : -100;

  gambarYggdrasil(ok);

  // Garis pemisah vertikal putus-putus
  for (int y = 2; y < 62; y += 3) display.drawPixel(41, y, W);

  display.setTextSize(1);
  display.setTextColor(W);

  // Baris 1: Nama Wi-Fi + Ikon Bar Sinyal
  String ssid = staNama.length() ? staNama : String("Not set");
  if (ssid.length() > 11) ssid = ssid.substring(0, 11);
  display.setCursor(44, 2);
  display.print(ssid);

  int bars = !ok ? 0 : (rssi >= -60 ? 4 : rssi >= -70 ? 3 : rssi >= -80 ? 2 : 1);
  for (int b = 0; b < 4; b++) {
    int bx = 114 + b * 3;
    int bh = 2 + b * 2;
    if (b < bars) display.fillRect(bx, 9 - bh, 2, bh, W);
    else display.drawPixel(bx, 8, W);
  }

  // Baris 2: Status & RSSI
  display.setCursor(44, 13);
  if (ok) {
    char b[16];
    snprintf(b, sizeof(b), "Conn %ddBm", rssi);
    display.print(b);
  } else {
    display.print(mencoba || jadwalAksi ? "Connecting.." : "AP Only");
  }

  // Baris 3: IP Address
  display.setCursor(44, 24);
  display.print(ok ? WiFi.localIP().toString() : String("No Home IP"));

  // Baris 4: Own AP + jumlah client
  display.setCursor(44, 35);
  char apInfo[18];
  snprintf(apInfo, sizeof(apInfo), "AP:.4.1 (%dc)", WiFi.softAPgetStationNum());
  display.print(apInfo);

  // Baris 5: Speed (Mbps) + Ping (ms)
  display.setCursor(44, 46);
  if (!ok) {
    display.print("Spd: --");
  } else if (wifiMbps > 0.01f) {
    char spd[18];
    snprintf(spd, sizeof(spd), "%.1fMb %dms", wifiMbps, wifiPingMs);
    display.print(spd);
  } else {
    display.print("Spd: testing");
  }

  // Baris 6: Channel + Kualitas sinyal
  display.setCursor(44, 56);
  if (ok) {
    char ch[18];
    snprintf(ch, sizeof(ch), "Ch%d %s", WiFi.channel(), kualitasSinyal(rssi));
    display.print(ch);
  } else {
    display.print(AP_NAMA);
  }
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
             ",\"ch\":" + String(ok ? WiFi.channel() : 0) +
             ",\"clients\":" + String(WiFi.softAPgetStationNum()) + "}";
  server.send(200, "application/json", j);
}

void wifiTesEndpoint() {
  if (!permintaanSah()) return;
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
  if (dl) dl.insertAdjacentHTML('beforeend', '<dt>Speed</dt><dd id="w_spd">-</dd>');
  const wPesan = el('w_pesan');
  if (wPesan) wPesan.insertAdjacentHTML('beforebegin',
    '<div class="dua"><button type="button" class="btn tengah" id="w_tes">Speed test</button>' +
    '<button type="button" class="btn tengah" id="w_coba">Show on screen</button></div>');

  const kw = document.createElement('canvas');
  kw.width = 512; kw.height = 256; kw.id = 'lw';
  layar.append(kw);
  const dw = kw.getContext('2d');
  let infoW = null;

  async function cekWifiExt() {
    const buka = !el('hWifi').hidden;
    try {
      const r = await (await fetch('/wifi/lihat?s=' + (buka ? 1 : 0), {cache: 'no-store', signal: AbortSignal.timeout(3000)})).json();
      infoW = r;
      if (el('w_spd')) el('w_spd').textContent = r.sta === 'Connected'
        ? (r.mbps > 0 ? r.mbps.toFixed(1) + ' Mbps (' + r.ping + ' ms)' : 'Not tested')
        : '-';
    } catch (e) {}
  }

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
    const g = ok ? Math.round(Math.sin(ms / 900) * 1) : 0;
    // Pohon Yggdrasil
    dw.lineWidth = 1;
    dw.beginPath();
    dw.moveTo(4, 59); dw.lineTo(36, 59);
    dw.moveTo(19, 55); dw.lineTo(8, 62);
    dw.moveTo(19, 55); dw.lineTo(19, 63);
    dw.moveTo(20, 55); dw.lineTo(31, 62);
    dw.moveTo(19, 55); dw.lineTo(19, 30);
    dw.moveTo(19, 34); dw.lineTo(10 + g, 21);
    dw.moveTo(20, 30); dw.lineTo(20 + g, 14);
    dw.moveTo(20, 34); dw.lineTo(30 + g, 21);
    dw.stroke();
    dw.beginPath(); dw.arc(20 + g, 12, 7, 0, 7); dw.stroke();
    dw.beginPath(); dw.arc(10 + g, 20, 5, 0, 7); dw.stroke();
    dw.beginPath(); dw.arc(30 + g, 20, 5, 0, 7); dw.stroke();
    dw.beginPath(); dw.arc(20 + g, 12, 3.5, 0, 7); dw.arc(10 + g, 20, 2.5, 0, 7); dw.arc(30 + g, 20, 2.5, 0, 7); dw.fill();
    if (ok) {
      const f = Math.floor(ms / 130) % 40;
      for (let i = 0; i < 4; i++) {
        const py = 56 - ((f + i * 10) % 44);
        const px = 19 + Math.round(Math.sin((py + ms / 250) * 0.25) * (py < 28 ? 7 : 1));
        dw.beginPath(); dw.arc(px, py, 1.2, 0, 7); dw.fill();
      }
    }
    for (let y = 2; y < 62; y += 3) dw.fillRect(41, y, 1, 1);
    dw.textAlign = 'left'; dw.font = '7px monospace';
    const ssid = (infoW && infoW.ssid) ? infoW.ssid.slice(0, 11) : 'Not set';
    dw.fillText(ssid, 44, 8);
    const rssi = ok ? infoW.rssi : -100;
    const bars = !ok ? 0 : (rssi >= -60 ? 4 : rssi >= -70 ? 3 : rssi >= -80 ? 2 : 1);
    for (let b = 0; b < 4; b++) {
      const bx = 114 + b * 3, bh = 2 + b * 2;
      if (b < bars) dw.fillRect(bx, 9 - bh, 2, bh); else dw.fillRect(bx, 8, 1, 1);
    }
    dw.fillText(ok ? ('Conn ' + rssi + 'dBm') : (infoW ? infoW.sta : '...'), 44, 19);
    dw.fillText(ok ? infoW.ip : 'No Home IP', 44, 30);
    dw.fillText('AP:.4.1 (' + (infoW ? infoW.clients : 0) + 'c)', 44, 41);
    dw.fillText(ok ? (infoW.mbps > 0 ? infoW.mbps.toFixed(1) + 'Mb ' + infoW.ping + 'ms' : 'Spd: ready') : 'Spd: --', 44, 51);
    dw.fillText(ok ? ('Ch' + infoW.ch) : 'Meowmochi', 44, 61);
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
  server.on("/wifi/lihat", wifiLihat);
  server.on("/wifi/tes", HTTP_POST, wifiTesEndpoint);
}

void wifiLayarLoop() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (perluTesWifi || (wifiTesTerakhir == 0 && millis() > 8000)) {
    jalankanTesWifi();
  }
}
