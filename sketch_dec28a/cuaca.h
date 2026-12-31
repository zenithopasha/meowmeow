#pragma once
// Cuaca Open-Meteo (Pekalongan, Yogyakarta, Bergantian, Custom) + Siklus Layar & UI Tab.
// Di-include SETELAH "jam.h".
#include <HTTPClient.h>

struct InfoCuaca {
  bool valid = false;
  bool dariCache = false;
  char nama[20] = "";
  float suhu = 0;
  float maxHari = 0;
  float minHari = 0;
  int kode = 0;
  char jam[4][4] = {"-1h","+1h","+2h","+3h"};
  int kodeJam[4] = {3, 80, 81, 81};
  float suhuJam[4] = {26, 25, 25, 24};
};

const int MAKS_KOTA = 6;
struct KotaCfg {
  char nama[20] = "";
  float lat = 0;
  float lon = 0;
};

KotaCfg daftarKota[MAKS_KOTA];
int jumlahKota = 0;
InfoCuaca slotCuaca[MAKS_KOTA];
int cuacaKotaMode = -1;     // -1=Bergantian semua kota, 0..N-1=pilih kota tertentu
int cuacaTema = 0;          // 0=Classic Card, 1=Cartoon
bool cuacaFahrenheit = false;
bool cuacaHujanKucing = true;

int cuacaSlotAktif = 0;
bool tabCuaca = false;
unsigned long tabCuacaAkhir = 0;
bool paksaCuaca = false;
unsigned long paksaCuacaMulai = 0;
unsigned long cuacaTerakhirAmbil = 0;
unsigned long cuacaCobaLagi = 0;
uint32_t cuacaTerakhirOk = 0;
bool perluAmbilCuaca = true;

bool cuacaDilihat() {
  if (tabCuaca && millis() - tabCuacaAkhir > 5000) tabCuaca = false;
  return tabCuaca;
}

bool apakahHujan(int k) {
  return (k >= 53 && k <= 67) || (k >= 80 && k <= 82) || (k >= 95 && k <= 99);
}

const char* teksCuaca(int k) {
  if (k == 0) return "CLEAR";
  if (k <= 2) return "PTLY CLD";
  if (k == 3) return "CLOUDY";
  if (k == 45 || k == 48) return "FOG";
  if (k >= 53 && k <= 57) return "DRIZZLE";
  if ((k >= 61 && k <= 67) || (k >= 80 && k <= 82)) return "RAIN";
  if (k >= 71 && k <= 77) return "SNOW";
  if (k >= 95) return "STORM";
  return "CLOUDY";
}

float konvSuhu(float c) {
  return cuacaFahrenheit ? (c * 9.0f / 5.0f + 32.0f) : c;
}

const InfoCuaca& cuacaAktif() {
  if (jumlahKota <= 0) return slotCuaca[0];
  int idx = (cuacaKotaMode >= 0 && cuacaKotaMode < jumlahKota)
              ? cuacaKotaMode
              : (cuacaSlotAktif % jumlahKota);
  return slotCuaca[idx];
}

// Sakamoto algorithm -> 0=Sun..6=Sat
const char* namaHariDariTanggal(const char* tgl) {
  static const char* HARI[] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
  int y = 2026, m = 1, d = 1;
  if (sscanf(tgl, "%d-%d-%d", &y, &m, &d) != 3) return "Day";
  static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (m < 3) y -= 1;
  int w = (y + y/4 - y/100 + y/400 + t[m-1] + d) % 7;
  return HARI[w];
}

bool ambilAngkaSetelah(const String &s, int dari, const char* kunci, float &hasil) {
  int p = s.indexOf(kunci, dari);
  if (p < 0) return false;
  p += strlen(kunci);
  while (p < (int)s.length() && (s[p] == ' ' || s[p] == ':')) p++;
  hasil = s.substring(p, p + 16).toFloat();
  return true;
}

bool ambilArrayFloat(const String &s, int dari, const char* kunci, float* out, int n) {
  int p = s.indexOf(kunci, dari);
  if (p < 0) return false;
  p = s.indexOf('[', p);
  if (p < 0) return false;
  p++;
  for (int i = 0; i < n; i++) {
    out[i] = s.substring(p, p + 16).toFloat();
    int koma = s.indexOf(',', p);
    if (koma < 0 && i < n - 1) return false;
    p = koma + 1;
  }
  return true;
}

bool ambilArrayTanggal(const String &s, int dari, char out[4][4]) {
  int p = s.indexOf("\"time\":[", dari);
  if (p < 0) return false;
  p += 8;
  for (int i = 0; i < 5; i++) {
    int q1 = s.indexOf('"', p);
    int q2 = s.indexOf('"', q1 + 1);
    if (q1 < 0 || q2 < 0) return false;
    if (i >= 1) {
      String tgl = s.substring(q1 + 1, q2);
      strncpy(out[i - 1], namaHariDariTanggal(tgl.c_str()), 3);
      out[i - 1][3] = '\0';
    }
    p = q2 + 1;
  }
  return true;
}

bool fetchCuacaSlot(int idx, const char* nama, float lat, float lon) {
  if (WiFi.status() != WL_CONNECTED) return false;
  HTTPClient http;
  http.setTimeout(3500);
  char url[260];
  snprintf(url, sizeof(url),
    "http://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
    "&current=temperature_2m,weather_code&hourly=temperature_2m,weather_code"
    "&daily=temperature_2m_max,temperature_2m_min&past_hours=1&forecast_hours=4"
    "&timezone=Asia%%2FJakarta&forecast_days=1", lat, lon);
  if (!http.begin(url)) return false;
  int code = http.GET();
  if (code != 200) { http.end(); return false; }
  String body = http.getString();
  http.end();

  int pCur = body.indexOf("\"current\":{");
  int pHr  = body.indexOf("\"hourly\":{");
  int pDay = body.indexOf("\"daily\":{");
  if (pCur < 0 || pHr < 0 || pDay < 0) return false;

  float curT = 0, curK = 0;
  if (!ambilAngkaSetelah(body, pCur, "\"temperature_2m\":", curT)) return false;
  if (!ambilAngkaSetelah(body, pCur, "\"weather_code\":", curK)) return false;

  float hSuhu[5], hKode[5], dMax[1], dMin[1];
  if (!ambilArrayFloat(body, pHr, "\"temperature_2m\":", hSuhu, 5)) return false;
  if (!ambilArrayFloat(body, pHr, "\"weather_code\":", hKode, 5)) return false;
  if (!ambilArrayFloat(body, pDay, "\"temperature_2m_max\":", dMax, 1)) return false;
  if (!ambilArrayFloat(body, pDay, "\"temperature_2m_min\":", dMin, 1)) return false;

  InfoCuaca &dst = slotCuaca[idx];
  strncpy(dst.nama, nama, sizeof(dst.nama) - 1);
  dst.nama[sizeof(dst.nama) - 1] = '\0';
  dst.suhu = curT;
  dst.kode = (int)roundf(curK);
  dst.maxHari = dMax[0];
  dst.minHari = dMin[0];
  // index 0 = -1h, index 2..4 = +1h..+3h
  const char* lbl[4] = {"-1h","+1h","+2h","+3h"};
  const int mapIdx[4] = {0, 2, 3, 4};
  for (int i = 0; i < 4; i++) {
    strncpy(dst.jam[i], lbl[i], 3); dst.jam[i][3] = '\0';
    dst.kodeJam[i] = (int)roundf(hKode[mapIdx[i]]);
    dst.suhuJam[i] = hSuhu[mapIdx[i]];
  }
  dst.valid = true;
  dst.dariCache = false;
  char kCache[8];
  snprintf(kCache, sizeof(kCache), "cC%d", idx);
  simpanan.putBytes(kCache, &dst, sizeof(InfoCuaca));
  return true;
}

void isiContohCuaca(InfoCuaca &dst, const char* nama, float suhu, float mx, float mn, int kode) {
  dst.valid = true;
  dst.dariCache = true;
  strncpy(dst.nama, nama, sizeof(dst.nama) - 1);
  dst.nama[sizeof(dst.nama) - 1] = '\0';
  dst.suhu = suhu; dst.maxHari = mx; dst.minHari = mn; dst.kode = kode;
  const char* lbl[4] = {"-1h","+1h","+2h","+3h"};
  const int kh[4] = {3, kode, kode, 61};
  const float sh[4] = {suhu + 1, suhu, suhu - 1, suhu - 1};
  for (int i = 0; i < 4; i++) {
    strncpy(dst.jam[i], lbl[i], 3); dst.jam[i][3] = '\0';
    dst.kodeJam[i] = kh[i];
    dst.suhuJam[i] = sh[i];
  }
}

void simpanDaftarKota() {
  simpanan.putInt("kJml", jumlahKota);
  simpanan.putBytes("kList", daftarKota, sizeof(KotaCfg) * jumlahKota);
}

void segarkanSemuaCuaca() {
  if (WiFi.status() != WL_CONNECTED || jumlahKota <= 0) return;
  bool ok = true;
  if (cuacaKotaMode >= 0 && cuacaKotaMode < jumlahKota) {
    ok = fetchCuacaSlot(cuacaKotaMode, daftarKota[cuacaKotaMode].nama, daftarKota[cuacaKotaMode].lat, daftarKota[cuacaKotaMode].lon);
  } else {
    for (int i = 0; i < jumlahKota; i++) {
      if (!fetchCuacaSlot(i, daftarKota[i].nama, daftarKota[i].lat, daftarKota[i].lon)) ok = false;
    }
  }
  perluAmbilCuaca = false;
  if (ok) {
    cuacaTerakhirAmbil = millis();
    cuacaCobaLagi = 0;
    time_t now = time(nullptr);
    if (now > 1700000000) cuacaTerakhirOk = now;
  } else {
    cuacaCobaLagi = millis() + 15000UL;   // gagal: coba lagi 15 detik lagi
  }
}

// ===== Ikon & Kartu Cuaca OLED 128x64 =====
void gambarIkonBesar(int x, int y, int k) {
  unsigned long ms = millis();
  bool hujan = apakahHujan(k);
  if (k == 0) {
    float putar = (ms % 8000) / 8000.0f * TWO_PI;
    int r = 4 + ((ms / 600) % 2);
    display.fillCircle(x + 9, y + 10, r, W);
    for (int i = 0; i < 8; i++) {
      float a = putar + i * PI / 4.0f;
      display.drawLine(x + 9 + roundf(cosf(a)*6), y + 10 + roundf(sinf(a)*6),
                       x + 9 + roundf(cosf(a)*8), y + 10 + roundf(sinf(a)*8), W);
    }
    return;
  }
  int dx = roundf(sinf(ms / 650.0f) * 1.5f);
  if (k <= 2) {
    display.fillCircle(x + 13, y + 7, 3, W);
  }
  int cx = x + dx;
  display.fillCircle(cx + 6, y + 12, 3, W);
  display.fillCircle(cx + 10, y + 10, 4, W);
  display.fillCircle(cx + 14, y + 12, 3, W);
  display.fillRect(cx + 6, y + 11, 9, 4, W);
  if (k >= 95) {
    if ((ms / 250) % 3 != 0) {
      display.drawLine(cx + 10, y + 16, cx + 8, y + 19, W);
      display.drawLine(cx + 8, y + 19, cx + 12, y + 19, W);
      display.drawLine(cx + 12, y + 19, cx + 9, y + 22, W);
    }
  } else if (hujan) {
    int faseH = (ms / 90) % 5;
    for (int i = 0; i < 3; i++) {
      int rx = cx + 6 + i * 4;
      int ry = y + 16 + ((faseH + i * 2) % 5);
      display.drawLine(rx, ry, rx - 1, ry + 2, W);
    }
  }
}

void gambarIkonKecil(int x, int y, int k, uint16_t c) {
  if (k == 0) {
    display.fillCircle(x + 5, y + 4, 3, c);
    return;
  }
  if (k <= 2) display.fillCircle(x + 7, y + 2, 2, c);
  display.fillCircle(x + 3, y + 5, 2, c);
  display.fillCircle(x + 6, y + 4, 2, c);
  display.fillRect(x + 3, y + 5, 5, 3, c);
  if (apakahHujan(k)) {
    display.drawPixel(x + 3, y + 9, c);
    display.drawPixel(x + 5, y + 9, c);
    display.drawPixel(x + 7, y + 9, c);
  }
}

void renderCuacaKlasik(const InfoCuaca &c) {
  gambarIkonBesar(1, 2, c.kode);

  // Nama kota & kondisi di tengah atas (dibatasi agar tidak menabrak suhu di x=84)
  display.setTextSize(1);
  display.setTextColor(W);
  char kota[11];
  strncpy(kota, c.nama, 10);
  kota[10] = '\0';
  display.setCursor(22, 3);
  display.print(kota);
  display.setCursor(22, 14);
  display.print(teksCuaca(c.kode));

  // Suhu besar di kanan atas + High/Low
  int tNow = (int)roundf(konvSuhu(c.suhu));
  int tMax = (int)roundf(konvSuhu(c.maxHari));
  int tMin = (int)roundf(konvSuhu(c.minHari));
  char buf[8];
  snprintf(buf, sizeof(buf), "%d", tNow);
  display.setTextSize(2);
  int tw = strlen(buf) * 12;
  display.setCursor(108 - tw, 4);
  display.print(buf);
  display.drawCircle(110, 6, 2, W);

  display.setTextSize(1);
  snprintf(buf, sizeof(buf), "%d", tMax);
  display.setCursor(115, 3);
  display.print(buf);
  snprintf(buf, sizeof(buf), "%d", tMin);
  display.setCursor(115, 14);
  display.print(buf);

  // Garis putus-putus pemisah
  for (int x = 2; x < 126; x += 4) display.drawPixel(x, 26, W);

  // 4 kartu per jam (-1h, +1h, +2h, +3h)
  for (int i = 0; i < 4; i++) {
    int x = 2 + i * 31;
    bool hujan = apakahHujan(c.kodeJam[i]);
    display.drawRoundRect(x, 29, 29, 33, 5, W);
    if (hujan) {
      display.fillRoundRect(x + 1, 46, 27, 15, 3, W);
      display.fillRect(x + 1, 46, 27, 4, W);
    }
    display.setTextSize(1);
    display.setTextColor(W);
    display.setCursor(x + 6, 31);
    display.print(c.jam[i]);

    gambarIkonKecil(x + 9, 39, c.kodeJam[i], W);

    snprintf(buf, sizeof(buf), "%d", (int)roundf(konvSuhu(c.suhuJam[i])));
    int bw = strlen(buf) * 6;
    display.setTextColor(hujan ? K : W);
    display.setCursor(x + (29 - bw - 3) / 2, 52);
    display.print(buf);
    display.drawCircle(x + (29 - bw - 3) / 2 + bw + 1, 53, 1, hujan ? K : W);
  }
}

// Tema 2: Kartun beranimasi + layout pill atas (lokasi) & kartu bawah
void renderCuacaKartun(const InfoCuaca &c) {
  unsigned long ms = millis();
  // Pill atas: pin + kota + suhu 1 jam lalu
  display.drawRoundRect(2, 1, 124, 15, 6, W);
  display.fillCircle(10, 7, 2, W);
  display.drawPixel(10, 10, W);
  display.setTextSize(1);
  display.setTextColor(W);
  char kota[11];
  strncpy(kota, c.nama, 10);
  kota[10] = '\0';
  display.setCursor(17, 5);
  display.print(kota);
  char lalu[10];
  snprintf(lalu, sizeof(lalu), "-1h:%d", (int)roundf(konvSuhu(c.suhuJam[0])));
  display.setCursor(86, 5);
  display.print(lalu);
  display.drawCircle(86 + strlen(lalu) * 6 + 2, 6, 1, W);

  // Kartu bawah
  display.drawRoundRect(2, 18, 124, 45, 8, W);
  char buf[8];
  snprintf(buf, sizeof(buf), "%d", (int)roundf(konvSuhu(c.suhu)));
  display.setTextSize(2);
  display.setCursor(9, 24);
  display.print(buf);
  int tw = strlen(buf) * 12;
  display.drawCircle(11 + tw, 26, 2, W);
  display.setTextSize(1);
  display.setCursor(15 + tw, 24);
  display.print(cuacaFahrenheit ? "F" : "C");

  display.setCursor(9, 42);
  display.print(teksCuaca(c.kode));
  snprintf(buf, sizeof(buf), "+1h:%d", (int)roundf(konvSuhu(c.suhuJam[1])));
  display.setCursor(9, 52);
  display.print(buf);

  // Karakter awan kartun beranimasi di kanan (x=76..120, y=22..58)
  int dx = roundf(sinf(ms / 700.0f) * 2.0f);
  int dy = roundf(cosf(ms / 500.0f) * 1.0f);
  int cx = 82 + dx, cy = 36 + dy;

  // Matahari / bulan mengintip di belakang awan
  if (c.kode <= 2) {
    display.fillCircle(cx + 25, cy - 8, 6, W);
  }
  // Badan awan kartun
  display.fillCircle(cx + 7, cy + 5, 7, W);
  display.fillCircle(cx + 16, cy, 9, W);
  display.fillCircle(cx + 25, cy + 5, 7, W);
  display.fillRoundRect(cx + 2, cy + 4, 28, 9, 4, W);

  // Mata kartun besar yang melirik & berkedip
  bool kedip = (ms % 3600) < 160;
  int lirikX = roundf(sinf(ms / 1100.0f) * 1.5f);
  for (int e = 0; e < 2; e++) {
    int ex = cx + 10 + e * 10, ey = cy + 5;
    if (kedip) {
      display.drawFastHLine(ex - 3, ey, 6, K);
    } else {
      display.fillCircle(ex, ey, 3, K);
      display.fillCircle(ex + lirikX, ey, 2, K);
      display.drawPixel(ex + lirikX - 1, ey - 1, W);
    }
  }

  // Rintik hujan di bawah awan jika hujan
  if (apakahHujan(c.kode)) {
    int fh = (ms / 90) % 6;
    for (int i = 0; i < 4; i++) {
      int rx = cx + 5 + i * 7;
      int ry = cy + 14 + ((fh + i * 2) % 6);
      display.drawLine(rx, ry, rx - 1, ry + 3, W);
    }
  }
}

// Efek rintik hujan di atas gambar kucing (HANYA saat kota aktif sedang hujan)
void gambarHujanKucing() {
  if (!cuacaHujanKucing) return;
  const InfoCuaca &c = cuacaAktif();
  if (!c.valid || !apakahHujan(c.kode)) return;
  unsigned long t = millis() / 45;
  for (int i = 0; i < 12; i++) {
    int x = (i * 11 + (int)(t * 2 + i * 5)) % 128;
    int y = (int)(t * 3 + i * 17) % 64;
    display.drawLine(x, y, x - 2, y + 4, W);
  }
}

// ===== Penentu Layar Aktif (0=Cat, 1=Clock, 2=Weather, 3=Photo, 4=WiFi) =====
extern bool wifiDilihat();
extern bool paksaWifi;
extern unsigned long paksaWifiMulai;

int pilihLayarSekarang(bool adaManja) {
  if (adaManja) return 0;
  if (jamDilihat()) return 1;
  if (cuacaDilihat()) return 2;
  if (wifiDilihat()) return 4;

  if (paksaJam) {
    if (millis() - paksaMulai < (unsigned long)jamLama * 1000UL) return 1;
    paksaJam = false;
  }
  if (paksaCuaca) {
    if (millis() - paksaCuacaMulai < 6000UL) return 2;
    paksaCuaca = false;
  }
  if (paksaWifi) {
    if (millis() - paksaWifiMulai < 6000UL) return 4;
    paksaWifi = false;
  }

  time_t sekarang = time(nullptr);
  struct tm t;
  bool waktuValid = sekarang >= 1700000000;
  if (waktuValid) localtime_r(&sekarang, &t);

  // Override jadwal khusus jam jika bukan mode siklus (4)
  if (waktuValid && jamMode != 4 && jamMode != 0 && waktunyaJam(t)) return 1;

  // Bangun daftar layar yang aktif sesuai urutan
  int aktif[5], n = 0;
  for (int i = 0; i < 5; i++) {
    int id = layarUrutan[i];
    if (id > 4 || !layarAktif[id]) continue;
    if (id == 1 && (!waktuValid || jamMode == 0 || !jamAktifSekarang(t))) continue;
    if (id == 3 && !adaFoto) continue;
    aktif[n++] = id;
  }
  if (n == 0) return 0;
  if (n == 1) return aktif[0];

  unsigned long totalMs = 0;
  for (int i = 0; i < n; i++) totalMs += (unsigned long)layarDurasi[aktif[i]] * 1000UL;
  if (totalMs == 0) return aktif[0];

  unsigned long pos = millis() % totalMs, ak = 0;
  for (int i = 0; i < n; i++) {
    ak += (unsigned long)layarDurasi[aktif[i]] * 1000UL;
    if (pos < ak) return aktif[i];
  }
  return aktif[0];
}

// ===== JSON & Endpoint Cuaca + Display =====
String jsonCuaca() {
  const InfoCuaca &c = cuacaAktif();
  String j = "{\"valid\":" + String(c.valid ? "true" : "false") +
             ",\"cache\":" + String(c.dariCache ? "true" : "false") +
             ",\"okAt\":" + String(cuacaTerakhirOk) +
             ",\"tema\":" + String(cuacaTema) +
             ",\"kotaMode\":" + String(cuacaKotaMode) +
             ",\"f\":" + String(cuacaFahrenheit ? 1 : 0) +
             ",\"hujanKucing\":" + String(cuacaHujanKucing ? 1 : 0) +
             ",\"nama\":\"" + amanJson(c.nama) + "\"" +
             ",\"suhu\":" + String((int)roundf(konvSuhu(c.suhu))) +
             ",\"max\":" + String((int)roundf(konvSuhu(c.maxHari))) +
             ",\"min\":" + String((int)roundf(konvSuhu(c.minHari))) +
             ",\"kode\":" + String(c.kode) +
             ",\"kondisi\":\"" + String(teksCuaca(c.kode)) + "\"" +
             ",\"hujan\":" + String(apakahHujan(c.kode) ? "true" : "false") +
             ",\"daftar\":[";
  for (int i = 0; i < jumlahKota; i++) {
    if (i) j += ",";
    j += "\"" + amanJson(daftarKota[i].nama) + "\"";
  }
  j += "],\"hari\":[";
  for (int i = 0; i < 4; i++) {
    if (i) j += ",";
    j += "{\"h\":\"" + String(c.jam[i]) + "\",\"k\":" + String(c.kodeJam[i]) +
         ",\"t\":" + String((int)roundf(konvSuhu(c.suhuJam[i]))) +
         ",\"r\":" + String(apakahHujan(c.kodeJam[i]) ? "true" : "false") + "}";
  }
  j += "]}";
  return j;
}

void cuacaStatus() { server.send(200, "application/json", jsonCuaca()); }

void cuacaLihat() {
  tabCuaca = server.arg("s") != "0";
  tabCuacaAkhir = millis();
  if (cuacaKotaMode < 0 && jumlahKota > 0 && server.hasArg("slot")) {
    cuacaSlotAktif = abs((int)server.arg("slot").toInt()) % jumlahKota;
  }
  server.send(200, "application/json", jsonCuaca());
}

void cuacaAtur() {
  if (!permintaanSah()) return;
  if (server.hasArg("coba")) {
    paksaCuaca = true;
    paksaCuacaMulai = millis();
    server.send(200, "text/plain", "OK");
    return;
  }
  int modeBaru = angkaArg("kotaMode", cuacaKotaMode, -1, max(0, jumlahKota - 1));
  bool gantiKota = modeBaru != cuacaKotaMode;
  cuacaKotaMode = modeBaru;
  cuacaTema = angkaArg("tema", cuacaTema, 0, 1);
  cuacaFahrenheit = angkaArg("f", cuacaFahrenheit, 0, 1);
  cuacaHujanKucing = angkaArg("hujanKucing", cuacaHujanKucing, 0, 1);
  simpanan.putInt("cKotaM", cuacaKotaMode);
  simpanan.putInt("cTema", cuacaTema);
  simpanan.putBool("cFahr", cuacaFahrenheit);
  simpanan.putBool("cHuj", cuacaHujanKucing);
  if (gantiKota) perluAmbilCuaca = true;
  server.send(200, "text/plain", "OK");
}

void cuacaSegarkan() {
  if (!permintaanSah()) return;
  perluAmbilCuaca = true;
  server.send(200, "text/plain", "OK");
}

void cuacaCari() {
  if (!permintaanSah()) return;
  if (jumlahKota >= MAKS_KOTA) {
    server.send(400, "text/plain", "City list full (max 6). Remove one first.");
    return;
  }
  String q = server.arg("q");
  q.trim();
  if (q.length() < 2 || WiFi.status() != WL_CONNECTED) {
    server.send(400, "text/plain", "Connect Wi-Fi and enter city name.");
    return;
  }
  String enc;
  for (unsigned int i = 0; i < q.length(); i++) {
    char ch = q[i];
    if (isalnum((unsigned char)ch) || ch == '-' || ch == '_') enc += ch;
    else if (ch == ' ') enc += "%20";
  }
  HTTPClient http;
  http.setTimeout(3500);
  String url = "http://geocoding-api.open-meteo.com/v1/search?name=" + enc + "&count=1&language=en&format=json";
  if (!http.begin(url) || http.GET() != 200) {
    http.end();
    server.send(502, "text/plain", "City lookup failed.");
    return;
  }
  String body = http.getString();
  http.end();
  int p = body.indexOf("\"results\":[");
  int pn = body.indexOf("\"name\":\"", p);
  float lat = 0, lon = 0;
  if (p < 0 || pn < 0 || !ambilAngkaSetelah(body, p, "\"latitude\":", lat) || !ambilAngkaSetelah(body, p, "\"longitude\":", lon)) {
    server.send(404, "text/plain", "City not found.");
    return;
  }
  int pnEnd = body.indexOf('"', pn + 8);
  String namaBaru = body.substring(pn + 8, pnEnd);
  int idx = jumlahKota++;
  strncpy(daftarKota[idx].nama, namaBaru.c_str(), sizeof(daftarKota[idx].nama) - 1);
  daftarKota[idx].nama[sizeof(daftarKota[idx].nama) - 1] = '\0';
  daftarKota[idx].lat = lat;
  daftarKota[idx].lon = lon;
  isiContohCuaca(slotCuaca[idx], daftarKota[idx].nama, 28, 30, 24, 2);
  simpanDaftarKota();
  perluAmbilCuaca = true;
  server.send(200, "text/plain", daftarKota[idx].nama);
}

void cuacaHapus() {
  if (!permintaanSah()) return;
  if (jumlahKota <= 1) {
    server.send(400, "text/plain", "Keep at least 1 city.");
    return;
  }
  int idx = angkaArg("idx", -1, 0, jumlahKota - 1);
  if (idx < 0 || idx >= jumlahKota) {
    server.send(400, "text/plain", "Invalid city.");
    return;
  }
  for (int i = idx; i < jumlahKota - 1; i++) {
    daftarKota[i] = daftarKota[i + 1];
    slotCuaca[i] = slotCuaca[i + 1];
    char kCache[8];
    snprintf(kCache, sizeof(kCache), "cC%d", i);
    simpanan.putBytes(kCache, &slotCuaca[i], sizeof(InfoCuaca));
  }
  jumlahKota--;
  if (cuacaKotaMode == idx) cuacaKotaMode = -1;
  else if (cuacaKotaMode > idx) cuacaKotaMode--;
  if (cuacaSlotAktif >= jumlahKota) cuacaSlotAktif = 0;
  simpanDaftarKota();
  simpanan.putInt("cKotaM", cuacaKotaMode);
  server.send(200, "text/plain", "OK");
}

void displayStatus() {
  String j = "{\"aktif\":[" + String(layarAktif[0]?1:0) + "," + String(layarAktif[1]?1:0) + "," + String(layarAktif[2]?1:0) + "," + String(layarAktif[3]?1:0) + "," + String(layarAktif[4]?1:0) + "]" +
             ",\"urutan\":[" + String(layarUrutan[0]) + "," + String(layarUrutan[1]) + "," + String(layarUrutan[2]) + "," + String(layarUrutan[3]) + "," + String(layarUrutan[4]) + "]" +
             ",\"durasi\":[" + String(layarDurasi[0]) + "," + String(layarDurasi[1]) + "," + String(layarDurasi[2]) + "," + String(layarDurasi[3]) + "," + String(layarDurasi[4]) + "]" +
             ",\"transisi\":" + String(transisiAktif ? 1 : 0) + "}";
  server.send(200, "application/json", j);
}

void displayAtur() {
  if (!permintaanSah()) return;
  for (int i = 0; i < 5; i++) {
    char kA[8], kU[8], kD[8];
    snprintf(kA, sizeof(kA), "a%d", i);
    snprintf(kU, sizeof(kU), "u%d", i);
    snprintf(kD, sizeof(kD), "d%d", i);
    layarAktif[i] = angkaArg(kA, layarAktif[i], 0, 1);
    layarUrutan[i] = angkaArg(kU, layarUrutan[i], 0, 4);
    layarDurasi[i] = angkaArg(kD, layarDurasi[i], 3, 120);
    char sA[8], sU[8], sD[8];
    snprintf(sA, sizeof(sA), "lAkt%d", i);
    snprintf(sU, sizeof(sU), "lUrt%d", i);
    snprintf(sD, sizeof(sD), "lDur%d", i);
    simpanan.putBool(sA, layarAktif[i]);
    simpanan.putInt(sU, layarUrutan[i]);
    simpanan.putInt(sD, layarDurasi[i]);
  }
  transisiAktif = angkaArg("transisi", transisiAktif, 0, 1);
  simpanan.putBool("transisi", transisiAktif);
  server.send(200, "text/plain", "OK");
}

// ===== Tab Web Lengkap (Moods, Photo, WiFi, Clock, Weather, Display) tanpa iframe =====
const char TAB_LENGKAP[] = R"HTML(<style>
nav{flex-wrap:wrap}
nav .btn{min-width:0;padding:8px 10px;font-size:12px}
#hWifi [hidden],#hJam [hidden],#hCuaca [hidden],#hDisp [hidden]{display:none}
#hWifi input,#hWifi button,#hJam input,#hJam select,#hJam button,#hCuaca input,#hCuaca select,#hCuaca button,#hDisp button{width:100%}
#hWifi input,#hJam input,#hJam select,#hCuaca input,#hCuaca select,#hDisp select{box-sizing:border-box;min-height:48px;margin:0 0 8px;padding:0 16px;font:16px var(--font);color:var(--teks);background:#1c1c1c;border:1px solid var(--garis);border-radius:24px;color-scheme:dark}
#hWifi .btn,#hJam .btn,#hCuaca .btn,#hDisp .btn{margin-bottom:8px}
#hJam label,#hCuaca label,#hDisp label{display:block;margin:8px 0 4px;color:var(--redup)}
.dua{display:grid;grid-template-columns:1fr 1fr;gap:8px}
#hWifi dl{display:grid;grid-template-columns:auto 1fr;gap:6px 16px;margin:16px 0}
#hWifi dt{color:var(--redup)}
#hWifi dd{margin:0;text-align:right;overflow-wrap:anywhere}
#j_info,#c_info{margin-top:12px;min-height:2em}
#hDisp .baris{display:grid;grid-template-columns:36px 1fr auto 28px;align-items:center;gap:10px;padding:10px 14px;margin-bottom:8px;border:1px solid var(--garis);border-radius:22px;background:rgb(0 0 0/.28);transition:transform .15s,background .15s;user-select:none}
#hDisp .baris.drag{opacity:.92;background:rgb(255 255 255/.14);border-color:#fff;transition:none;z-index:2;position:relative}
#hDisp .baris strong{white-space:nowrap;font-size:15px}
#hDisp .baris .chk{width:36px;height:36px;min-height:36px;margin:0;padding:0;border-radius:50%;justify-content:center;font-size:16px;font-weight:700}
#hDisp .baris .dur{display:inline-flex;align-items:center;justify-content:center;gap:2px;width:auto;min-width:64px;height:36px;min-height:36px;margin:0;padding:0 12px;border-radius:18px;cursor:text}
#hDisp .baris .dur input{width:34px;min-height:0;margin:0;padding:0;border:0;background:transparent;text-align:right;font:600 14px var(--font);color:var(--teks);outline:none;-moz-appearance:textfield}
#hDisp .baris .dur input::-webkit-outer-spin-button,#hDisp .baris .dur input::-webkit-inner-spin-button{-webkit-appearance:none;margin:0}
#hDisp .baris .dur span{color:var(--redup);font-size:13px}
#hDisp .grip{touch-action:none;cursor:grab;text-align:center;font-size:20px;line-height:1;padding:6px 0}
#layar.jam #k,#layar.jam #c,#layar.jam #lc,#layar.cuaca #k,#layar.cuaca #c,#layar.cuaca #lj{display:none!important}
#layar:not(.jam) #lj,#layar:not(.cuaca) #lc{display:none}
#layar #lj,#layar #lc{width:92%;height:auto;image-rendering:auto}
</style>
<script>
(() => {
  const nav = document.querySelector('nav'), main = document.querySelector('main'), el = id => document.getElementById(id);
  nav.querySelectorAll('a').forEach(a => a.remove());
  main.insertAdjacentHTML('beforeend', `
<section id="hWifi" hidden>
<dl>
<dt>Own Wi-Fi</dt><dd id="w_ap">-</dd>
<dt>Home Wi-Fi</dt><dd id="w_sta">-</dd>
<dt>Network</dt><dd id="w_nama">-</dd>
<dt>Address</dt><dd id="w_ip">-</dd>
<dt>Signal</dt><dd id="w_rssi">-</dd>
</dl>
<h2>Change network</h2>
<input id="w_ssid" type="text" maxlength="32" placeholder="Network name" autocomplete="off">
<input id="w_sandi" type="password" maxlength="63" placeholder="Password (empty if open)">
<button type="button" class="btn tengah" id="w_simpan">Save and connect</button>
<button type="button" class="btn tengah" id="w_ulang">Reconnect</button>
<button type="button" class="btn tengah" id="w_lupa">Forget network</button>
<p id="w_pesan" role="status"></p>
</section>

<section id="hJam" hidden>
<p id="j_info" role="status">Loading...</p>
<form id="j_atur">
<label for="j_tema">Clock theme</label>
<select id="j_tema"><option value="0">Orbital (circle & stars)</option><option value="1">Flip Clock (retro cards)</option></select>
<label for="j_mode">Schedule</label>
<select id="j_mode">
<option value="4">Follow Display order</option>
<option value="1">When the minute changes</option>
<option value="2">Every few seconds</option>
<option value="3">Always</option>
<option value="0">Off</option>
</select>
<div id="j_bSelang"><label for="j_selang">Appear every (seconds, 10 to 3600)</label>
<input id="j_selang" type="number" min="10" max="3600" required></div>
<div id="j_bLama"><label for="j_lama">Stay for (seconds, 3 to 30)</label>
<input id="j_lama" type="number" min="3" max="30" required></div>
<div class="dua">
<div><label for="j_dari">Active from</label><select id="j_dari"></select></div>
<div><label for="j_sampai">Until</label><select id="j_sampai"></select></div>
</div>
<label for="j_f24">Format</label>
<select id="j_f24"><option value="0">12 hour (AM/PM)</option><option value="1">24 hour</option></select>
<button type="submit" class="btn tengah" disabled id="j_simpan">Save</button>
<button type="button" class="btn tengah" disabled id="j_coba">Show now</button>
<p id="j_pesan" role="status"></p>
</form>
</section>

<section id="hCuaca" hidden>
<p id="c_info" role="status">Loading...</p>
<label for="c_tema">Weather theme</label>
<select id="c_tema">
<option value="0">Classic Card (hourly)</option>
<option value="1">Cartoon (Green Glass)</option>
</select>
<label for="c_kota">Display mode</label>
<select id="c_kota"><option value="-1">All saved cities (rotate)</option></select>
<label for="c_cari">Saved cities (add / remove)</label>
<div class="dua">
<input id="c_cari" type="text" maxlength="30" placeholder="Add city (e.g. Bandung)">
<button type="button" class="btn tengah" id="c_btnCari">Add city</button>
</div>
<div id="c_daftar" style="display:flex;flex-wrap:wrap;gap:6px;margin-bottom:8px"></div>
<div class="dua">
<div><label for="c_unit">Unit</label><select id="c_unit"><option value="0">Celsius (°C)</option><option value="1">Fahrenheit (°F)</option></select></div>
<div><label for="c_hujan">Rain on Cat</label><select id="c_hujan"><option value="1">On (when raining)</option><option value="0">Off</option></select></div>
</div>
<button type="button" class="btn tengah" id="c_simpan">Save</button>
<div class="dua">
<button type="button" class="btn tengah" id="c_segar">Refresh</button>
<button type="button" class="btn tengah" id="c_coba">Show now</button>
</div>
<p id="c_pesan" role="status"></p>
</section>

<section id="hDisp" hidden>
<h2>Screen order & visibility</h2>
<p>Turn screens ON/OFF, set their order, and choose how many seconds each stays.</p>
<div id="d_list"></div>
<label for="d_trans">Transition animation</label>
<select id="d_trans">
<option value="1">Slide transition (smooth)</option>
<option value="0">Instant cut</option>
</select>
<button type="button" class="btn tengah" id="d_simpan">Save display settings</button>
<p id="d_pesan" role="status"></p>
</section>`);

  [['hWifi', 'WiFi'], ['hJam', 'Clock'], ['hCuaca', 'Weather'], ['hDisp', 'Display']].forEach(([id, nama]) => {
    const t = document.createElement('button');
    t.type = 'button'; t.className = 'btn'; t.textContent = nama;
    t.dataset.hal = id; t.setAttribute('aria-pressed', false);
    nav.append(t);
  });

  // ===== WiFi =====
  let tabAktif = 'ekspresi';
  async function cekWifi() {
    try {
      const d = await (await fetch('/wifi/status', {cache: 'no-store', signal: AbortSignal.timeout(3000)})).json();
      el('w_ap').textContent = d.ap + ' (' + d.apip + ')';
      el('w_sta').textContent = d.sta;
      el('w_nama').textContent = d.ssid || 'Not set';
      el('w_ip').textContent = d.ip || '-';
      el('w_rssi').textContent = d.ip ? d.rssi + ' dBm' : '-';
    } catch (e) { el('w_sta').textContent = 'No reply from device'; }
  }
  async function postPesan(url, data, pesanEl, okMsg) {
    try {
      const r = await fetch(url, {method: 'POST', headers: {'X-Meow': '1'},
        body: new URLSearchParams(data), signal: AbortSignal.timeout(5000)});
      el(pesanEl).textContent = r.ok ? okMsg : await r.text();
      return r.ok;
    } catch (e) { el(pesanEl).textContent = 'No reply from device.'; return false; }
  }
  el('w_simpan').onclick = async () => {
    if (await postPesan('/wifi/simpan', {ssid: el('w_ssid').value, sandi: el('w_sandi').value},
        'w_pesan', 'Saved. Connecting...')) el('w_sandi').value = '';
  };
  el('w_ulang').onclick = () => postPesan('/wifi/ulang', {}, 'w_pesan', 'Reconnecting.');
  el('w_lupa').onclick = () => { if (confirm('Forget this network?')) postPesan('/wifi/lupa', {}, 'w_pesan', 'Network forgotten.'); };

  // ===== Clock =====
  for (const id of ['j_dari', 'j_sampai'])
    for (let h = 0; h < 24; h++) el(id).add(new Option(String(h).padStart(2, '0') + ':00', h));
  function sesuaikanJam() {
    el('j_bSelang').hidden = el('j_mode').value !== '2';
    el('j_bLama').hidden = ['0','3','4'].includes(el('j_mode').value);
    el('j_selang').disabled = el('j_bSelang').hidden;
  }
  el('j_mode').onchange = sesuaikanJam;
  let jamTerisi = false, infoJam = null, selisih = 0, lama = '', baru = '', mulai = 0;
  el('j_atur').onsubmit = async e => {
    e.preventDefault();
    const d = {};
    for (const k of ['tema', 'mode', 'selang', 'lama', 'dari', 'sampai', 'f24']) d[k] = el('j_' + k).value;
    if (await postPesan('/jam/atur', d, 'j_pesan', 'Saved.') && infoJam) {
      infoJam.f24 = d.f24 === '1' ? 1 : 0;
      infoJam.tema = Number(d.tema);
    }
  };
  el('j_coba').onclick = () => postPesan('/jam/atur', {coba: 1}, 'j_pesan', 'Showing on screen.');

  const layar = el('layar');
  const kanvasJ = document.createElement('canvas');
  kanvasJ.width = 512; kanvasJ.height = 256; kanvasJ.id = 'lj';
  layar.append(kanvasJ);
  const dj = kanvasJ.getContext('2d');

  async function laporJam() {
    try {
      const r = await (await fetch('/jam/lihat?s=' + (tabAktif === 'hJam' ? 1 : 0), {cache: 'no-store', signal: AbortSignal.timeout(3000)})).json();
      infoJam = r; selisih = r.waktu ? r.waktu * 1000 - Date.now() : 0;
      if (!jamTerisi) {
        for (const k of ['tema', 'mode', 'selang', 'lama', 'dari', 'sampai', 'f24']) el('j_' + k).value = r[k];
        sesuaikanJam(); jamTerisi = true;
        el('j_simpan').disabled = el('j_coba').disabled = false;
      }
      el('j_info').textContent = !r.waktu ? 'Waiting for internet time.' :
        'Internet: ' + (r.internet ? 'yes' : 'no') + '. Last sync: ' +
        (r.sinkron ? new Date(r.sinkron * 1000).toLocaleString('id-ID', {timeZone: 'Asia/Jakarta'}) : 'never');
    } catch (e) { el('j_info').textContent = 'No reply from device.'; }
  }

  function gambarJamWeb() {
    if (tabAktif !== 'hJam') return;
    requestAnimationFrame(gambarJamWeb);
    dj.setTransform(4, 0, 0, 4, 0, 0);
    dj.clearRect(0, 0, 128, 64);
    dj.fillStyle = dj.strokeStyle = '#fff';
    dj.textAlign = 'center';
    if (!infoJam || !infoJam.waktu) { dj.font = '8px monospace'; dj.fillText('Waiting for time', 64, 35); return; }
    const w = new Date(Date.now() + selisih + 7 * 3600000), j = w.getUTCHours();
    const t = String(infoJam.f24 ? j : j % 12 || 12).padStart(2, '0') + String(w.getUTCMinutes()).padStart(2, '0');
    if (t !== baru) { lama = baru || t; baru = t; mulai = performance.now(); }
    const raw = Math.min((performance.now() - mulai) / 550, 1);
    const geser = (1 - Math.pow(1 - raw, 3)) * 28;
    const isFlip = infoJam.tema === 1;
    if (isFlip) {
      dj.lineWidth = 1;
      [4, 67].forEach(x => { dj.beginPath(); dj.roundRect(x, 6, 57, 52, 7); dj.stroke(); });
      dj.font = 'bold 29px Arial, sans-serif';
      [23, 43, 85, 105].forEach((x, i) => {
        dj.save(); dj.beginPath(); dj.rect(x - 9, 19, 19, 27); dj.clip();
        if (lama[i] === baru[i] || geser >= 28) dj.fillText(baru[i], x, 44);
        else { dj.fillText(baru[i], x, 16 + geser); dj.fillText(lama[i], x, 44 + geser); }
        dj.restore();
      });
      if (!infoJam.f24) { dj.font = '7px monospace'; dj.textAlign = 'left'; dj.fillText(j < 12 ? 'AM' : 'PM', 9, 15); }
      dj.fillStyle = '#000'; dj.fillRect(5, 32, 55, 1); dj.fillRect(68, 32, 55, 1);
    } else {
      [[4,6],[15,50],[9,30],[26,12],[112,9],[122,34],[104,55],[117,58],[22,60]].forEach(([x, y], i) => {
        if ((Math.floor(performance.now() / 400) + i * 3) % 7) dj.fillRect(x, y, 1, 1);
      });
      dj.lineWidth = 1; dj.beginPath(); dj.arc(64, 32, 29, 0, 7); dj.stroke();
      const a = (performance.now() % 8000) / 8000 * 2 * Math.PI, bx = 29 * Math.cos(a), by = 29 * Math.sin(a);
      dj.beginPath(); dj.arc(64 + bx, 32 + by, 3, 0, 7); dj.fill();
      dj.fillStyle = '#000'; dj.beginPath(); dj.arc(64 - bx, 32 - by, 3, 0, 7); dj.fill(); dj.stroke();
      dj.fillRect(17, 20, 94, 29);
      dj.fillStyle = '#fff'; dj.font = 'bold 29px Arial, sans-serif';
      [28, 47, 80, 99].forEach((x, i) => {
        dj.save(); dj.beginPath(); dj.rect(x - 9, 21, 19, 27); dj.clip();
        if (lama[i] === baru[i] || geser >= 28) dj.fillText(baru[i], x, 46);
        else { dj.fillText(baru[i], x, 18 + geser); dj.fillText(lama[i], x, 46 + geser); }
        dj.restore();
      });
      dj.fillRect(62, 23, 4, 4); dj.fillRect(62, 42, 4, 4);
      dj.font = '8px monospace';
      if (!infoJam.f24) dj.fillText(j < 12 ? 'AM' : 'PM', 64, 37);
      dj.fillText(w.toLocaleDateString('en-US', {month: 'short', day: 'numeric', timeZone: 'UTC'}), 64, 16);
    }
  }

  // ===== Weather =====
  const kanvasC = document.createElement('canvas');
  kanvasC.width = 512; kanvasC.height = 256; kanvasC.id = 'lc';
  layar.append(kanvasC);
  const dc = kanvasC.getContext('2d');
  let cuacaTerisi = false, slotAlt = 0, infoCuaca = null;

  function gambarCuacaWeb(c) {
    if (!c) c = infoCuaca;
    dc.setTransform(4, 0, 0, 4, 0, 0);
    dc.clearRect(0, 0, 128, 64);
    if (!c || !c.valid) { dc.fillStyle = '#fff'; dc.font = '8px monospace'; dc.textAlign = 'center'; dc.fillText('Loading weather...', 64, 35); return; }
    const ms = performance.now();
    if (c.tema === 1) {
      // Tema 2: Green Glass + Cartoon Cloud
      const bg = dc.createLinearGradient(0, 0, 128, 64);
      bg.addColorStop(0, '#183816'); bg.addColorStop(0.5, '#437825'); bg.addColorStop(1, '#122613');
      dc.fillStyle = bg; dc.fillRect(0, 0, 128, 64);
      dc.strokeStyle = 'rgba(255,255,255,.45)'; dc.fillStyle = 'rgba(255,255,255,.08)'; dc.lineWidth = 0.8;
      dc.beginPath(); dc.roundRect(2, 2, 124, 15, 6); dc.fill(); dc.stroke();
      dc.beginPath(); dc.roundRect(2, 19, 124, 43, 8); dc.fill(); dc.stroke();
      dc.fillStyle = '#fff'; dc.textAlign = 'left'; dc.font = '6px sans-serif';
      dc.fillText('📍 ' + c.nama.slice(0, 12), 7, 11);
      dc.textAlign = 'right'; dc.fillText('-1h: ' + c.hari[0].t + '°', 120, 11);
      dc.textAlign = 'left'; dc.font = 'bold 16px sans-serif';
      dc.fillText(c.suhu + '°' + (c.f ? 'F' : 'C'), 10, 38);
      dc.font = '7px sans-serif'; dc.fillStyle = '#d4f0c7';
      dc.fillText(c.kondisi, 10, 48);
      dc.font = '6px monospace'; dc.fillText('+1h: ' + c.hari[1].t + '°  +2h: ' + c.hari[2].t + '°', 10, 57);
      // Kartun awan beranimasi
      const dx = Math.sin(ms / 700) * 2, dy = Math.cos(ms / 500) * 1;
      const cx = 82 + dx, cy = 36 + dy;
      if (c.kode <= 2) { dc.fillStyle = '#ffbe3b'; dc.beginPath(); dc.arc(cx + 24, cy - 7, 6, 0, 7); dc.fill(); }
      dc.fillStyle = 'rgba(235,245,235,.92)';
      dc.beginPath(); dc.arc(cx + 7, cy + 5, 7, 0, 7); dc.arc(cx + 16, cy, 9, 0, 7); dc.arc(cx + 25, cy + 5, 7, 0, 7); dc.fill();
      dc.fillRect(cx + 4, cy + 4, 24, 8);
      const kedip = (ms % 3600) < 160, lx = Math.sin(ms / 1100) * 1.2;
      [cx + 11, cx + 20].forEach(ex => {
        if (kedip) { dc.strokeStyle = '#111'; dc.beginPath(); dc.moveTo(ex - 2.5, cy + 4); dc.lineTo(ex + 2.5, cy + 4); dc.stroke(); }
        else {
          dc.fillStyle = '#fff'; dc.beginPath(); dc.arc(ex, cy + 4, 3.5, 0, 7); dc.fill();
          dc.fillStyle = '#111'; dc.beginPath(); dc.arc(ex + lx, cy + 4, 2, 0, 7); dc.fill();
        }
      });
      if (c.hujan) {
        dc.strokeStyle = '#7cd4ff'; dc.lineWidth = 1;
        const fh = (ms / 90) % 6;
        for (let i = 0; i < 4; i++) {
          const rx = cx + 6 + i * 6, ry = cy + 13 + ((fh + i * 2) % 6);
          dc.beginPath(); dc.moveTo(rx, ry); dc.lineTo(rx - 1, ry + 3); dc.stroke();
        }
      }
      return;
    }
    dc.fillStyle = dc.strokeStyle = '#fff';
    const dx = c.kode > 0 ? Math.sin(ms / 650) * 1.5 : 0;
    if (c.kode === 0) { dc.beginPath(); dc.arc(10, 12, 4.5, 0, 7); dc.fill(); }
    else {
      if (c.kode <= 2) { dc.beginPath(); dc.arc(14, 8, 3, 0, 7); dc.fill(); }
      dc.beginPath(); dc.arc(7 + dx, 13, 3.5, 0, 7); dc.arc(12 + dx, 11, 4.5, 0, 7); dc.arc(16 + dx, 13, 3, 0, 7); dc.fill();
    }
    dc.textAlign = 'left'; dc.font = 'bold 8px sans-serif';
    dc.fillText(c.nama.slice(0, 10), 22, 10);
    dc.font = '6px monospace'; dc.fillText(c.kondisi, 22, 20);
    dc.textAlign = 'right'; dc.font = 'bold 16px sans-serif';
    dc.fillText(c.suhu + '°', 110, 17);
    dc.font = '6px monospace';
    dc.fillText(c.max + '°', 126, 10);
    dc.fillText(c.min + '°', 126, 20);
    for (let x = 2; x < 126; x += 4) dc.fillRect(x, 26, 1, 1);
    c.hari.forEach((h, i) => {
      const x = 2 + i * 31;
      dc.lineWidth = 1; dc.strokeStyle = '#fff';
      dc.beginPath(); dc.roundRect(x, 29, 29, 33, 5); dc.stroke();
      if (h.r) { dc.fillStyle = '#fff'; dc.fillRect(x + 1, 47, 27, 14); }
      dc.fillStyle = '#fff'; dc.textAlign = 'center'; dc.font = '6px monospace';
      dc.fillText(h.h, x + 14.5, 37);
      dc.beginPath(); dc.arc(x + 14.5, 43, 2.5, 0, 7); dc.fill();
      dc.fillStyle = h.r ? '#000' : '#fff';
      dc.fillText(h.t + '°', x + 14.5, 58);
    });
  }
  function animCuacaWeb() {
    if (tabAktif !== 'hCuaca') return;
    requestAnimationFrame(animCuacaWeb);
    gambarCuacaWeb(infoCuaca);
  }

  function renderKotaList(r) {
    const sel = el('c_kota'), box = el('c_daftar');
    const prev = sel.value;
    sel.innerHTML = '<option value="-1">All saved cities (rotate)</option>';
    box.innerHTML = '';
    (r.daftar || []).forEach((nama, i) => {
      sel.add(new Option(nama, i));
      const chip = document.createElement('span');
      chip.style.cssText = 'display:inline-flex;align-items:center;gap:6px;padding:4px 10px;border:1px solid var(--garis);border-radius:16px;font-size:13px;background:rgb(0 0 0/.28)';
      chip.textContent = nama;
      if (r.daftar.length > 1) {
        const del = document.createElement('button');
        del.type = 'button'; del.textContent = '×';
        del.style.cssText = 'width:20px;height:20px;min-height:0;margin:0;padding:0;border:0;border-radius:50%;background:rgb(255 255 255/.18);color:#fff;cursor:pointer;font-size:14px;line-height:1';
        del.onclick = async () => {
          if (await postPesan('/cuaca/hapus', {idx: i}, 'c_pesan', 'Removed ' + nama + '.')) {
            cuacaTerisi = false; setTimeout(laporCuaca, 200);
          }
        };
        chip.append(del);
      }
      box.append(chip);
    });
    sel.value = cuacaTerisi ? prev : String(r.kotaMode);
  }

  async function laporCuaca() {
    try {
      const r = await (await fetch('/cuaca/lihat?s=' + (tabAktif === 'hCuaca' ? 1 : 0) + '&slot=' + slotAlt, {cache: 'no-store', signal: AbortSignal.timeout(3000)})).json();
      infoCuaca = r;
      renderKotaList(r);
      if (!cuacaTerisi) {
        el('c_tema').value = r.tema;
        el('c_kota').value = r.kotaMode;
        el('c_unit').value = r.f;
        el('c_hujan').value = r.hujanKucing;
        cuacaTerisi = true;
      }
      const jamOk = r.okAt ? ' · ' + new Date(r.okAt * 1000).toLocaleTimeString('id-ID', {hour:'2-digit',minute:'2-digit',timeZone:'Asia/Jakarta'}) : '';
      el('c_info').textContent = r.valid ? (r.nama + ': ' + r.suhu + (r.f ? '°F ' : '°C ') + r.kondisi + (r.cache ? ' (cached)' : jamOk)) : 'Waiting for Wi-Fi / weather data...';
      gambarCuacaWeb(r);
    } catch (e) { el('c_info').textContent = 'No reply from device.'; }
  }
  el('c_simpan').onclick = async () => {
    if (await postPesan('/cuaca/atur', {tema: el('c_tema').value, kotaMode: el('c_kota').value, f: el('c_unit').value, hujanKucing: el('c_hujan').value}, 'c_pesan', 'Saved.'))
      setTimeout(laporCuaca, 400);
  };
  el('c_btnCari').onclick = async () => {
    el('c_pesan').textContent = 'Searching...';
    if (await postPesan('/cuaca/cari', {q: el('c_cari').value}, 'c_pesan', 'City added.')) {
      el('c_cari').value = ''; cuacaTerisi = false; setTimeout(laporCuaca, 800);
    }
  };
  el('c_segar').onclick = async () => {
    if (await postPesan('/cuaca/segarkan', {}, 'c_pesan', 'Refreshing...')) setTimeout(laporCuaca, 1200);
  };
  el('c_coba').onclick = () => postPesan('/cuaca/atur', {coba: 1}, 'c_pesan', 'Showing on screen.');

  // ===== Display Order =====
  const NAMA_LAYAR = ['Cat', 'Clock', 'Weather', 'Photo', 'WiFi'];
  let dispState = {aktif:[1,1,1,0,0], urutan:[0,1,2,3,4], durasi:[20,6,6,6,8], transisi:1};
  function renumDisp() {
    [...el('d_list').children].forEach((r, i) => {
      const id = Number(r.dataset.id);
      dispState.urutan[i] = id;
      r.querySelector('strong').textContent = (i + 1) + '. ' + NAMA_LAYAR[id];
    });
  }
  function renderDisp() {
    const box = el('d_list'); box.innerHTML = '';
    dispState.urutan.forEach((id, idx) => {
      const row = document.createElement('div'); row.className = 'baris'; row.dataset.id = id;
      const on = !!dispState.aktif[id];
      row.innerHTML = `<button type="button" class="btn chk" aria-pressed="${on}" aria-label="Toggle ${NAMA_LAYAR[id]}">${on ? '✓' : ''}</button>
        <strong>${idx + 1}. ${NAMA_LAYAR[id]}</strong>
        <label class="btn dur"><input type="number" min="3" max="120" value="${dispState.durasi[id]}" aria-label="Seconds"><span>s</span></label>
        <span class="grip" aria-label="Slide to reorder">≡</span>`;
      const chk = row.querySelector('.chk'), num = row.querySelector('input'), grip = row.querySelector('.grip');
      chk.onclick = () => {
        dispState.aktif[id] = dispState.aktif[id] ? 0 : 1;
        chk.setAttribute('aria-pressed', !!dispState.aktif[id]);
        chk.textContent = dispState.aktif[id] ? '✓' : '';
      };
      num.onchange = () => { dispState.durasi[id] = Math.max(3, Math.min(120, Number(num.value) || 6)); };
      let startY = 0, dragging = false;
      grip.onpointerdown = e => {
        e.preventDefault(); grip.setPointerCapture(e.pointerId);
        startY = e.clientY; dragging = true; row.classList.add('drag');
      };
      grip.onpointermove = e => {
        if (!dragging) return;
        let dy = e.clientY - startY;
        const h = row.offsetHeight + 8;
        if (dy < -h / 2 && row.previousElementSibling) {
          box.insertBefore(row, row.previousElementSibling);
          startY -= h; dy += h; renumDisp();
        } else if (dy > h / 2 && row.nextElementSibling) {
          box.insertBefore(row.nextElementSibling, row);
          startY += h; dy -= h; renumDisp();
        }
        row.style.transform = `translateY(${dy}px)`;
      };
      const endDrag = () => { if (!dragging) return; dragging = false; row.classList.remove('drag'); row.style.transform = ''; };
      grip.onpointerup = endDrag;
      grip.onpointercancel = endDrag;
      box.append(row);
    });
    el('d_trans').value = dispState.transisi;
  }
  async function muatDisp() {
    try {
      dispState = await (await fetch('/display/status', {cache: 'no-store', signal: AbortSignal.timeout(3000)})).json();
      renderDisp();
    } catch (e) {}
  }
  el('d_simpan').onclick = () => {
    const d = {transisi: el('d_trans').value};
    for (let i = 0; i < 5; i++) { d['a'+i] = dispState.aktif[i]; d['u'+i] = dispState.urutan[i]; d['d'+i] = dispState.durasi[i]; }
    postPesan('/display/atur', d, 'd_pesan', 'Saved display settings.');
  };
  el('kirim').insertAdjacentHTML('beforeend',
    '<div class="dua" style="margin-top:8px">' +
    '<button type="button" class="btn tengah" id="p_stay">Stay on saved photo</button>' +
    '<button type="button" class="btn tengah" id="p_slide">Add to Display slide</button>' +
    '</div>' +
    '<button type="button" class="btn tengah" id="p_hapus" style="width:100%;margin-top:8px">Remove saved photo</button>');
  el('p_stay').onclick = async () => {
    try {
      const r = await fetch('/foto/stay', {method: 'POST', headers: {'X-Meow': '1'}});
      say(r.ok ? 'Locked on saved photo.' : await r.text());
    } catch (e) { say('No reply from device.'); }
  };
  el('p_slide').onclick = async () => {
    try {
      const r = await fetch('/foto/slide', {method: 'POST', headers: {'X-Meow': '1'}});
      say(r.ok ? 'Saved photo added to Display slide.' : await r.text());
    } catch (e) { say('No reply from device.'); }
  };
  el('p_hapus').onclick = async () => {
    if (!confirm('Remove saved photo?')) return;
    try {
      const r = await fetch('/foto/hapus', {method: 'POST', headers: {'X-Meow': '1'}});
      if (r.ok) {
        el('c').getContext('2d').clearRect(0, 0, 128, 64);
        sudahKirim = false;
        tampil(-1, false);
        say('Saved photo removed.');
      } else say(await r.text());
    } catch (e) { say('No reply from device.'); }
  };

  setInterval(() => {
    if (document.hidden) return;
    if (tabAktif === 'hWifi') cekWifi();
    if (tabAktif === 'hJam') laporJam();
    if (tabAktif === 'hCuaca') { slotAlt = (slotAlt + 1) % 6; laporCuaca(); }
  }, 2000);

  const menu = nav.querySelectorAll('button');
  menu.forEach(m => m.onclick = () => menu.forEach(x => {
    x.setAttribute('aria-pressed', x === m);
    el(x.dataset.hal).hidden = x !== m;
    if (x === m) {
      const prev = tabAktif;
      tabAktif = x.dataset.hal;
      layar.classList.toggle('jam', tabAktif === 'hJam');
      layar.classList.toggle('cuaca', tabAktif === 'hCuaca');
      if (prev === 'hJam' && tabAktif !== 'hJam') laporJam();
      if (prev === 'hCuaca' && tabAktif !== 'hCuaca') laporCuaca();
      if (tabAktif === 'hWifi') cekWifi();
      if (tabAktif === 'hJam') { laporJam(); gambarJamWeb(); }
      if (tabAktif === 'hCuaca') { laporCuaca(); animCuacaWeb(); }
      if (tabAktif === 'hDisp') muatDisp();
    }
  }));
})();
</script>)HTML";

void halamanTabLengkap() {
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html; charset=utf-8", "");
  server.sendContent_P(HALAMAN);
  server.sendContent_P(TAB_LENGKAP);
  server.sendContent("");
}

void cuacaMulai() {
  jumlahKota = simpanan.getInt("kJml", 0);
  if (jumlahKota < 1 || jumlahKota > MAKS_KOTA ||
      simpanan.getBytesLength("kList") != (size_t)(sizeof(KotaCfg) * jumlahKota)) {
    jumlahKota = 3;
    strncpy(daftarKota[0].nama, "Pekalongan", 20); daftarKota[0].lat = -6.8886f; daftarKota[0].lon = 109.6753f;
    strncpy(daftarKota[1].nama, "Yogyakarta", 20); daftarKota[1].lat = -7.7956f; daftarKota[1].lon = 110.3695f;
    strncpy(daftarKota[2].nama, "Sleman",     20); daftarKota[2].lat = -7.7162f; daftarKota[2].lon = 110.3556f;
    simpanDaftarKota();
  } else {
    simpanan.getBytes("kList", daftarKota, sizeof(KotaCfg) * jumlahKota);
  }

  cuacaKotaMode = constrain(simpanan.getInt("cKotaM", -1), -1, jumlahKota - 1);
  cuacaTema = constrain(simpanan.getInt("cTema", 0), 0, 1);
  cuacaFahrenheit = simpanan.getBool("cFahr", false);
  cuacaHujanKucing = simpanan.getBool("cHuj", true);

  for (int i = 0; i < jumlahKota; i++) {
    char kCache[8];
    snprintf(kCache, sizeof(kCache), "cC%d", i);
    if (simpanan.getBytesLength(kCache) == sizeof(InfoCuaca)) {
      simpanan.getBytes(kCache, &slotCuaca[i], sizeof(InfoCuaca));
      slotCuaca[i].dariCache = true;
    } else {
      isiContohCuaca(slotCuaca[i], daftarKota[i].nama, 29, 31, 25, 2);
    }
  }

  server.on("/cuaca/status", cuacaStatus);
  server.on("/cuaca/lihat", cuacaLihat);
  server.on("/cuaca/atur", HTTP_POST, cuacaAtur);
  server.on("/cuaca/segarkan", HTTP_POST, cuacaSegarkan);
  server.on("/cuaca/cari", HTTP_POST, cuacaCari);
  server.on("/cuaca/hapus", HTTP_POST, cuacaHapus);
  server.on("/display/status", displayStatus);
  server.on("/display/atur", HTTP_POST, displayAtur);
}

void cuacaLoop() {
  static unsigned long altTimer = 0;
  if (cuacaKotaMode < 0 && jumlahKota > 1 && !tabCuaca && millis() - altTimer > 6000) {
    altTimer = millis();
    cuacaSlotAktif = (cuacaSlotAktif + 1) % jumlahKota;
  }
  if (WiFi.status() != WL_CONNECTED) return;
  unsigned long now = millis();
  bool waktunyaCoba = cuacaCobaLagi && (long)(now - cuacaCobaLagi) >= 0;
  bool waktunyaRutin = !cuacaCobaLagi && (!cuacaTerakhirAmbil || now - cuacaTerakhirAmbil > 300000UL);
  if (perluAmbilCuaca || waktunyaCoba || waktunyaRutin) {
    segarkanSemuaCuaca();
  }
}
