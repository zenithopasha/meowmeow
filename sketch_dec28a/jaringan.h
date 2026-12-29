#pragma once
// Dual WiFi (AP + STA). Di-include SETELAH "server" dan "simpanan" dideklarasikan.
#include <WiFi.h>
#include <ESPmDNS.h>

#define AP_NAMA  "Meowmochi"
#define AP_SANDI "meowmeowjuara1"
#define NAMA_MDNS "mochi"                 // dibuka lewat http://mochi.local

const unsigned long BATAS_SAMBUNG = 15000;    // lama satu percobaan
const unsigned long JEDA_AWAL     = 30000;    // jeda coba ulang pertama
const unsigned long JEDA_MAKS     = 300000;   // jeda terlama (5 menit)

String staNama, staSandi;
bool mencoba = false, tadiTersambung = false;
unsigned long mulaiCoba = 0, cobaLagi = 0, jeda = JEDA_AWAL;
unsigned long jadwalAksi = 0;             // 0 = tidak ada yang ditunda

const char HALAMAN_WIFI[] = R"HTML(<!DOCTYPE html>
<html lang="en">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Meowmochi Wi-Fi</title>
<link rel="stylesheet" href="/font.css">
<style>
:root{color-scheme:dark}
*{box-sizing:border-box}
html{background:#181818}
body{margin:0 auto;max-width:460px;padding:24px 16px;font:16px/1.45 Inter,system-ui,sans-serif;color:#ededed}
body::before{content:"";position:fixed;inset:0;z-index:-1;background:linear-gradient(rgb(0 0 0/.5),rgb(0 0 0/.5)),url(/bg.jpg?v=3) center/cover #181818}
h1{margin:0 0 16px;font-size:32px}
h2{margin:28px 0 8px;font-size:20px}
a{color:#ededed}
dl{display:grid;grid-template-columns:auto 1fr;gap:6px 16px;margin:0}
dt{color:#b4b4b4}
dd{margin:0;text-align:right;overflow-wrap:anywhere}
input,button{width:100%;min-height:52px;margin-bottom:8px;padding:0 18px;font:500 16px Inter,system-ui,sans-serif;color:#ededed;border:1px solid rgb(255 255 255/.3);border-radius:26px}
input{background:rgb(0 0 0/.4)}
button{background:rgb(255 255 255/.12);cursor:pointer}
:focus-visible{outline:2px solid #fff;outline-offset:3px}
</style>
<a href="/">Back to moods</a>
<h1>Wi-Fi</h1>
<dl>
<dt>Own Wi-Fi</dt><dd id="ap">-</dd>
<dt>Home Wi-Fi</dt><dd id="sta">-</dd>
<dt>Network</dt><dd id="nama">-</dd>
<dt>Address</dt><dd id="ip">-</dd>
<dt>Signal</dt><dd id="rssi">-</dd>
</dl>
<h2>Change network</h2>
<input id="ssid" maxlength="32" placeholder="Network name" autocomplete="off">
<input id="sandi" type="password" maxlength="63" placeholder="Password (empty if open)">
<button id="simpan">Save and connect</button>
<button id="ulang">Reconnect</button>
<button id="lupa">Forget network</button>
<p id="pesan" role="status"></p>
<script>
const $ = id => document.getElementById(id);
async function cek() {
  try {
    const d = await (await fetch('/wifi/status', {cache: 'no-store', signal: AbortSignal.timeout(3000)})).json();
    $('ap').textContent = d.ap + ' (' + d.apip + ')';
    $('sta').textContent = d.sta;
    $('nama').textContent = d.ssid || 'Not set';
    $('ip').textContent = d.ip || '-';
    $('rssi').textContent = d.ip ? d.rssi + ' dBm' : '-';
  } catch (e) {
    $('sta').textContent = 'No reply from device';
  }
  setTimeout(cek, 2000);
}
async function kirim(url, data, pesan) {
  try {
    const r = await fetch(url, {method: 'POST', headers: {'X-Meow': '1'},
      body: new URLSearchParams(data), signal: AbortSignal.timeout(5000)});
    $('pesan').textContent = r.ok ? pesan : await r.text();
    return r.ok;
  } catch (e) {
    $('pesan').textContent = 'No reply. Check your Wi-Fi, then try again.';
    return false;
  }
}
$('simpan').onclick = async () => {
  if (await kirim('/wifi/simpan', {ssid: $('ssid').value, sandi: $('sandi').value},
      'Saved. Connecting. If this page stops responding, join Meowmochi.')) $('sandi').value = '';
};
$('ulang').onclick = () => kirim('/wifi/ulang', {}, 'Reconnecting.');
$('lupa').onclick = () => {
  if (confirm('Forget this network?')) kirim('/wifi/lupa', {}, 'Network forgotten. Join Meowmochi to set a new one.');
};
cek();
</script>
)HTML";

// buat teks aman dimasukkan ke JSON
String amanJson(const String &s) {
  String h;
  for (unsigned int i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') h += '\\';
    if ((unsigned char)c >= 32) h += c;
  }
  return h;
}

void sambungkan() {
  if (!staNama.length()) return;
  WiFi.disconnect();
  WiFi.begin(staNama.c_str(), staSandi.c_str());
  mencoba = true;
  mulaiCoba = millis();
}

// hanya terima perintah dari halaman alat sendiri
bool permintaanSah() {
  if (server.header("X-Meow") == "1") return true;
  server.send(403, "text/plain", "Not allowed");
  return false;
}

// ditunda sebentar supaya balasan sempat sampai ke HP
void jadwalkan() {
  jadwalAksi = millis() + 700;
  if (!jadwalAksi) jadwalAksi = 1;
  jeda = JEDA_AWAL;
}

void wifiStatus() {
  bool ok = WiFi.status() == WL_CONNECTED;
  String j = "{\"ap\":\"" AP_NAMA "\",\"apip\":\"" + WiFi.softAPIP().toString() +
             "\",\"sta\":\"" + (ok ? "Connected" : mencoba || jadwalAksi ? "Connecting" : "Not connected") +
             "\",\"ssid\":\"" + amanJson(staNama) +
             "\",\"ip\":\"" + (ok ? WiFi.localIP().toString() : String()) +
             "\",\"rssi\":" + String(ok ? WiFi.RSSI() : 0) + "}";
  server.send(200, "application/json", j);
}

void wifiSimpan() {
  if (!permintaanSah()) return;
  String n = server.arg("ssid"), s = server.arg("sandi");
  if (!n.length() || n.length() > 32 || (s.length() && s.length() < 8) || s.length() > 63) {
    server.send(400, "text/plain", "Check the name and password (at least 8 characters).");
    return;
  }
  staNama = n;
  staSandi = s;
  simpanan.putString("staNama", staNama);
  simpanan.putString("staSandi", staSandi);
  server.send(200, "text/plain", "OK");
  jadwalkan();
}

void wifiUlang() {
  if (!permintaanSah()) return;
  if (!staNama.length()) {
    server.send(400, "text/plain", "No saved network yet.");
    return;
  }
  server.send(200, "text/plain", "OK");
  jadwalkan();
}

void wifiLupa() {
  if (!permintaanSah()) return;
  staNama = "";
  staSandi = "";
  simpanan.remove("staNama");
  simpanan.remove("staSandi");
  server.send(200, "text/plain", "OK");
  jadwalkan();
}

// panggil di setup(), setelah muat()
void wifiMulai() {
  WiFi.persistent(false);           // kredensial disimpan sendiri di Preferences
  WiFi.setHostname(NAMA_MDNS);
  WiFi.mode(WIFI_AP_STA);
  WiFi.setAutoReconnect(false);     // coba ulang diatur di wifiLoop()
  WiFi.setSleep(false);
  WiFi.softAP(AP_NAMA, AP_SANDI);

  staNama = simpanan.getString("staNama", "");
  staSandi = simpanan.getString("staSandi", "");
  sambungkan();

  if (MDNS.begin(NAMA_MDNS)) MDNS.addService("http", "tcp", 80);

  const char* kepalaPenting[] = {"X-Meow"};
  server.collectHeaders(kepalaPenting, 1);
  server.on("/wifi", []() { server.send_P(200, "text/html; charset=utf-8", HALAMAN_WIFI); });
  server.on("/wifi/status", wifiStatus);
  server.on("/wifi/simpan", HTTP_POST, wifiSimpan);
  server.on("/wifi/ulang", HTTP_POST, wifiUlang);
  server.on("/wifi/lupa", HTTP_POST, wifiLupa);
}

// panggil di loop(); tidak pakai delay
void wifiLoop() {
  unsigned long now = millis();

  if (jadwalAksi) {
    if ((long)(now - jadwalAksi) < 0) return;
    jadwalAksi = 0;
    mencoba = tadiTersambung = false;
    if (staNama.length()) sambungkan(); else WiFi.disconnect();
    return;
  }

  if (WiFi.status() == WL_CONNECTED) {
    mencoba = false;
    tadiTersambung = true;
    jeda = JEDA_AWAL;
    return;
  }
  if (!staNama.length()) return;

  if (tadiTersambung) {             // baru saja putus
    tadiTersambung = false;
    WiFi.disconnect();
    cobaLagi = now + 5000;
  } else if (mencoba) {
    if (now - mulaiCoba > BATAS_SAMBUNG) {   // gagal, berhenti supaya AP stabil
      mencoba = false;
      WiFi.disconnect();
      cobaLagi = now + jeda;
      jeda = min(jeda * 2, JEDA_MAKS);
    }
  } else if ((long)(now - cobaLagi) >= 0) {
    sambungkan();
  }
}