#include <Wire.h>
#include <Adafruit_GFX.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>

// ===== PILIH JENIS OLED: 1 = SH1106, 0 = SSD1306 =====
#define PAKAI_SH1106 0

#if PAKAI_SH1106
  #include <Adafruit_SH110X.h>
#else
  #include <Adafruit_SSD1306.h>
#endif

WebServer server(80);
Preferences simpanan;    // memori yang tetap ada walau alat dicabut
int pilihan = -1;        // -1 otomatis, 0-6 dipilih dari HP
int tampilan = 0;        // 0 kucing, 1 mochi (mata robot), dipilih dari HP

#define SDA_PIN 8
#define SCL_PIN 9
#define OLED_ADDR 0x3C
#define TES_MOOD -1      // -1 berganti otomatis, 0-6 kunci satu ekspresi

#if PAKAI_SH1106
  #define W SH110X_WHITE
  #define K SH110X_BLACK
  Adafruit_SH1106G display(128, 64, &Wire, -1);
#else
  #define W SSD1306_WHITE
  #define K SSD1306_BLACK
  Adafruit_SSD1306 display(128, 64, &Wire, -1);
#endif

bool mulaiLayar() {
#if PAKAI_SH1106
  return display.begin(OLED_ADDR, true);
#else
  return display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
#endif
}

struct Muka {
  float atas;    // kelopak atas turun (0-1)
  float bawah;   // kelopak bawah naik (0-1)
  float miring;  // + marah, - sedih
  float pupil;   // ukuran pupil
  float senyum;  // + senyum, - cemberut
  float mulut;   // bukaan mulut
  float nunduk;  // kepala turun (piksel)
  float wink;    // kedip sebelah (0-1)
};

const Muka EKSPRESI[] = {
  {0.00, 0.00,  0.0, 1.7,  1.0, 0.0,  0.0, 0},  // 0 santai
  {0.00, 0.65,  0.0, 2.0,  2.0, 1.5, -1.0, 0},  // 1 senang
  {0.30, 0.10,  1.0, 1.1, -1.2, 0.0,  0.5, 0},  // 2 marah
  {0.20, 0.00, -1.0, 2.4, -1.5, 0.0,  2.0, 0},  // 3 sedih
  {1.00, 0.00,  0.0, 1.5,  0.5, 0.0,  2.0, 0},  // 4 tidur
  {0.00, 0.00,  0.0, 2.8,  0.0, 2.5, -1.0, 0},  // 5 kaget
  {0.10, 0.15,  0.0, 2.4,  2.0, 0.0,  0.0, 1},  // 6 goda
};

// ucapan dua baris untuk tiap ekspresi, maksimal 7 huruf per baris
const char* UCAPAN[][2] = {
  {"meow~", ""}, {"im", "happy!"}, {"im", "angry!"}, {"im", "sad.."},
  {"zzz..", ""}, {"whoa!", ""}, {"meww", "<3"}
};

String teksKu = "";      // ucapan dari HP, kosong = ucapan bawaan
String baris1 = "", baris2 = "";   // teksKu dipotong 2 baris, maksimal 7 huruf

// buang karakter yang tidak didukung, lalu bagi jadi dua baris
void pasangTeks(const String &masuk) {
  teksKu = "";
  for (unsigned int i = 0; i < masuk.length() && teksKu.length() < 15; i++) {
    char c = masuk[i];
    if (isalnum((unsigned char)c) || (c && strchr(" .,:!?-~<", c))) teksKu += c;
  }
  teksKu.trim();
  int potong = 7, lanjut = 7;
  if (teksKu.length() > 7) {
    int spasi = teksKu.lastIndexOf(' ', 7);
    if (spasi > 0) { potong = spasi; lanjut = spasi + 1; }
  }
  baris1 = teksKu.substring(0, potong);
  baris2 = teksKu.substring(lanjut, lanjut + 7);
}

// sentuhan dari HP: 0 lepas, 1 disentuh (mata mengikuti jari), 2 dielus (merem)
int elus = 0;
float jariX = 0, jariY = 0;      // posisi jari, -1 sampai 1
unsigned long sentuhAkhir = 0, senangSampai = 0;
bool sedangManja = false;
int moodAsal = 0;

Muka m = EKSPRESI[0];
int mood = 0;
unsigned long lalu = 0, gantiMood = 0, gantiArah = 0, kedipMulai = 0;
float kx = 0, ky = 0, kxT = 0, kyT = 0;     // gerak kepala
float lx = 0, ly = 0, lxT = 0, lyT = 0;     // gerak pupil
float fase = 0;

float ikut(float v, float t, float laju, float dt) {
  return v + (t - v) * (1.0f - exp(-laju * dt));
}

// koordinat gambar asli (1024x1024) diubah ke layar 128x64
int sx(float ix) { return (int)round(64 + (ix - 512) * 0.0715f); }
int sy(float iy) { return (int)round((iy - 95) * 0.0715f); }

void garis(const int p[][2], int n, float dx, float dy) {
  for (int i = 0; i < n - 1; i++)
    display.drawLine(sx(p[i][0]) + round(dx), sy(p[i][1]) + round(dy),
                     sx(p[i+1][0]) + round(dx), sy(p[i+1][1]) + round(dy), W);
}

// per ekspresi:       santai senang marah sedih tidur kaget goda
const float EKOR_LAJU[] = {3.0, 8.0, 13.0, 1.2, 1.0, 0.5, 6.0};
const float EKOR_AYUN[] = {2.5, 3.5,  4.0, 1.0, 0.8, 0.0, 3.5};
const float EKOR_LEMAS[] = {0,  0,    0,   4.0, 2.0, -1.0, 0};
const float KUPING[]    = {0.0, -0.5, 1.5, 3.0, 2.0, -1.0, 0.0};  // + turun
float ekorLaju = 3, ekorAyun = 2.5, ekorLemas = 0, ekorFase = 0, kuping = 0;

// garis telinga: makin ke ujung makin ikut bergerak
void garisKuping(const int p[][2], int n, float dx, float dy) {
  float kedut = (millis() % 2700 < 150) ? 1.5f : 0.0f;   // kedutan telinga kiri
  int x0 = 0, y0 = 0;
  for (int i = 0; i < n; i++) {
    float bobot = constrain((300 - p[i][1]) / 200.0f, 0.0f, 1.0f);
    float turun = kuping + (p[i][0] < 512 ? kedut : 0);
    int x1 = sx(p[i][0]) + round(dx);
    int y1 = sy(p[i][1]) + round(dy + bobot * turun);
    if (i > 0) display.drawLine(x0, y0, x1, y1, W);
    x0 = x1;
    y0 = y1;
  }
}

void hiasan() {                        // hati dan kilau saat senang atau goda
  if (mood != 1 && mood != 6) return;
  const int titik[] = {14, 32, 98, 118};
  for (int i = 0; i < 4; i++) {
    int naik = (millis() / 80 + i * 7) % 24;
    int x = titik[i], y = 60 - naik;
    if (i % 2 == 0) {                  // hati kecil
      display.fillRect(x - 2, y - 1, 2, 2, W);
      display.fillRect(x + 1, y - 1, 2, 2, W);
      display.fillTriangle(x - 2, y, x + 2, y, x, y + 3, W);
    } else {                           // kilau
      int r = (naik / 4) % 2 + 2;
      display.drawFastHLine(x - r, y, 2 * r + 1, W);
      display.drawFastVLine(x, y - r, 2 * r + 1, W);
    }
  }
}

void badan(float goyang) {
  const int kiri[][2] = {{435,595},{420,650},{395,750},{360,830},{350,900},{362,950}};
  const int kanan[][2] = {{590,595},{605,650},{630,750},{670,830},{672,900},{662,950}};
  const int paha1[][2] = {{410,785},{435,860},{442,955}};
  const int paha2[][2] = {{615,785},{590,860},{582,955}};
  const int kaki1[][2] = {{490,790},{495,955}};
  const int kaki2[][2] = {{535,790},{525,955}};
  const int lantai[][2] = {{250,957},{790,957}};
  const int kalung[][2] = {{440,605},{510,620},{585,605}};
  garis(kiri, 6, 0, 0);   garis(kanan, 6, 0, 0);
  garis(paha1, 3, 0, 0);  garis(paha2, 3, 0, 0);
  garis(kaki1, 2, 0, 0);  garis(kaki2, 2, 0, 0);
  garis(lantai, 2, 0, 0); garis(kalung, 3, 0, 0);
  display.fillCircle(sx(512), sy(652), 2, W);
  display.drawPixel(sx(512), sy(652) + 1, K);

  const int ekor[][2] = {{665,935},{730,925},{790,880},{815,800},{800,720},{780,680},{800,645},{855,630},
    {860,590},{820,580},{775,610},{740,660},{735,720},{760,790},{755,840},{720,880},{672,895}};
  for (int i = 0; i < 16; i++) {
    float a = goyang * constrain((880 - ekor[i][1]) / 300.0f, 0.0f, 1.0f);
    float b = goyang * constrain((880 - ekor[i+1][1]) / 300.0f, 0.0f, 1.0f);
    float ta = ekorLemas * constrain((880 - ekor[i][1]) / 300.0f, 0.0f, 1.0f);
    float tb = ekorLemas * constrain((880 - ekor[i+1][1]) / 300.0f, 0.0f, 1.0f);
    display.drawLine(sx(ekor[i][0]) + round(a), sy(ekor[i][1]) + round(ta),
                     sx(ekor[i+1][0]) + round(b), sy(ekor[i+1][1]) + round(tb), W);
  }
}

// mata digambar per kolom supaya bentuknya bisa berubah bertahap
void mata(int cx, int cy, bool kiri, float atas) {
  for (int dx = -4; dx <= 4; dx++) {
    float h = 4.0f * sqrt(1.0f - (dx * dx) / 22.0f);
    float dalam = kiri ? dx : -dx;
    float y0 = -h + atas * 8 + m.miring * (dalam + 4) * 0.4f * (m.miring > 0 ? 1 : 0)
               - m.miring * (4 - dalam) * 0.4f * (m.miring < 0 ? 1 : 0);
    float y1 = h - m.bawah * 8 * (1.0f - (dx * dx) / 30.0f);
    if (y1 - y0 < 1) {                           // tertutup: tinggal garis
      display.drawPixel(cx + dx, cy + round(constrain(y1, -2.0f, 2.0f)), W);
      continue;
    }
    for (int y = round(y0); y <= round(y1); y++) {
      float px = dx - lx, py = y - ly;
      bool hitam = px * px + py * py <= m.pupil * m.pupil;
      display.drawPixel(cx + dx, cy + y, hitam ? K : W);
    }
  }
  if (atas < 0.4f && m.bawah < 0.4f)             // kilau mata
    display.drawPixel(cx + round(lx) - 1, cy + round(ly) - 1, W);
  int arah = kiri ? -1 : 1;                      // bulu mata
  int yb = cy + round(atas * 3);
  display.drawLine(cx + arah * 5, yb - 2, cx + arah * 6, yb - 4, W);
}

void kepala(float atas) {
  const int luar[][2] = {{320,350},{320,270},{330,200},{345,105},{360,105},{405,185},{445,255},{475,300},
    {550,300},{580,255},{620,185},{665,105},{680,105},{695,200},{705,290},{705,500},{670,540},{620,575},
    {560,590},{460,590},{400,575},{350,540},{318,500},{320,350}};
  const int kuping1[][2] = {{352,145},{395,240},{415,295},{375,335}};
  const int kuping2[][2] = {{672,145},{628,240},{608,295},{650,335}};
  garisKuping(luar, 24, kx, ky);
  garisKuping(kuping1, 4, kx * 1.3f, ky);
  garisKuping(kuping2, 4, kx * 1.3f, ky);

  const int kumis[6][4] = {{245,445,330,455},{255,515,325,495},{295,570,340,535},
                           {780,445,700,455},{775,515,700,498},{730,570,690,540}};
  for (auto &k : kumis)
    display.drawLine(sx(k[0]) + round(kx), sy(k[1]) + round(ky),
                     sx(k[2]) + round(kx), sy(k[3]) + round(ky), W);

  // wajah bergeser sedikit lebih jauh, jadi terlihat menoleh
  float fx = kx * 1.6f, fy = ky * 1.3f;
  int ey = sy(455) + round(fy);
  mata(sx(410) + round(fx), ey, true, atas);
  mata(sx(614) + round(fx), ey, false, max(atas, m.wink));

  // air mata menetes di pipi saat sedih
  if (mood == 3 && m.miring < -0.7f) {
    for (int i = 0; i < 2; i++) {
      int mx = sx(i == 0 ? 395 : 629) + round(fx);
      int turun = (millis() / 90 + i * 6) % 12;
      int my = ey + 7 + turun;
      display.drawPixel(mx, my - 2, W);
      display.fillRect(mx - 1, my - 1, 3, 2, W);
      display.drawPixel(mx, my + 1, W);
    }
  }

  int cx = sx(512) + round(fx);
  int y = sy(510) + round(fy);
  display.drawFastHLine(cx - 1, y, 3, W);        // hidung
  for (int x = -4; x <= 4; x++) {
    float s = sin(abs(x) / 4.0f * PI);           // bentuk mulut kucing
    int t = y + 2 + round(m.senyum * s * 0.9f - (m.senyum < 0 ? m.senyum * (abs(x) / 4.0f) : 0));
    display.drawPixel(cx + x, t, W);
  }
  if (m.mulut > 0.5f)
    display.fillCircle(cx, y + 4, round(m.mulut * 0.8f), W);
}

void hati(int x, int y) {
  display.fillCircle(x - 3, y - 2, 3, W);
  display.fillCircle(x + 3, y - 2, 3, W);
  display.fillTriangle(x - 6, y - 1, x + 6, y - 1, x, y + 6, W);
}

void emoji(int x, int y) {
  switch (mood) {
    case 0:                                        // not musik
      display.fillCircle(x - 2, y + 4, 2, W);
      display.drawFastVLine(x, y - 5, 10, W);
      display.drawLine(x, y - 5, x + 4, y - 2, W);
      break;
    case 1:                                        // wajah senyum
      display.drawCircle(x, y, 7, W);
      display.fillRect(x - 3, y - 3, 2, 2, W);
      display.fillRect(x + 2, y - 3, 2, 2, W);
      display.drawLine(x - 4, y + 1, x - 2, y + 3, W);
      display.drawFastHLine(x - 2, y + 3, 5, W);
      display.drawLine(x + 2, y + 3, x + 4, y + 1, W);
      break;
    case 2:                                        // tanda marah
      for (int i = -1; i <= 1; i += 2)
        for (int j = -1; j <= 1; j += 2) {
          display.drawFastHLine(i < 0 ? x - 7 : x + 3, y + j * 2, 5, W);
          display.drawFastVLine(x + i * 3, j < 0 ? y - 6 : y + 2, 5, W);
        }
      break;
    case 3:                                        // wajah sedih
      display.drawCircle(x, y, 8, W);
      display.drawLine(x - 5, y - 1, x - 2, y - 2, W);   // mata sayu
      display.drawLine(x + 2, y - 2, x + 5, y - 1, W);
      display.drawLine(x - 3, y + 5, x - 1, y + 3, W);   // mulut cemberut
      display.drawFastHLine(x - 1, y + 3, 3, W);
      display.drawLine(x + 1, y + 3, x + 3, y + 5, W);
      break;
    case 4:                                        // bulan sabit
      display.fillCircle(x, y, 7, W);
      display.fillCircle(x + 4, y - 2, 6, K);
      break;
    case 5:                                        // tanda seru
      display.fillRect(x - 1, y - 7, 3, 9, W);
      display.fillRect(x - 1, y + 4, 3, 3, W);
      break;
    case 6:                                        // hati
      hati(x, y);
      break;
  }
}

void ucapan(unsigned long t) {
  int huruf = t / 90;                              // muncul satu per satu
  display.setTextColor(W);
  for (int b = 0; b < 2; b++) {
    display.setCursor(0, 14 + b * 10);
    const char* isi = UCAPAN[mood][b];
    if (teksKu.length()) isi = (b == 0 ? baris1 : baris2).c_str();
    for (const char* c = isi; *c && huruf > 0; c++, huruf--)
      display.print(*c);
  }
}

// ===== tampilan mochi: dua mata besar, gerakannya ikut nilai di m =====
// per ekspresi:       santai senang marah sedih tidur kaget goda
const float MATA_L[] = {30, 32, 32, 28, 32, 34, 30};  // lebar
const float MATA_T[] = {28, 26, 28, 26, 28, 32, 28};  // tinggi
const char* UCAPAN_MOCHI[] = {"mochi~", "mochi happy!", "mochi angry!", "mochi sad..",
                              "mochi zzz..", "mochi!", "mochi <3"};
float mataL = 30, mataT = 28;

void mataMochi(int cx, int cy, bool kiri, float tutup) {
  int l = round(mataL);
  int t = max(3, (int)round(mataT * (1.0f - tutup)));
  int x = cx - l / 2, y = cy - t / 2;
  display.fillRoundRect(x, y, l, t, min(10, t / 2), W);
  if (elus == 2) {                                // dielus: merem senang ^ ^
    display.fillRect(cx - l / 2, cy - mataT / 2 - 1, l + 1, mataT + 2, K);
    for (int i = 0; i < 4; i++) {
      display.drawLine(cx - 13, cy + 4 + i, cx, cy - 6 + i, W);
      display.drawLine(cx, cy - 6 + i, cx + 13, cy + 4 + i, W);
    }
    return;
  }
  if (t <= 5) return;                             // terpejam: tinggal garis

  int potong = round(fabs(m.miring) * 13);        // kelopak miring
  if (potong > 1) {
    int dalam = kiri ? x + l : x - 1;
    int luar  = kiri ? x - 1 : x + l;
    int ujung = m.miring > 0 ? dalam : luar;      // marah: dalam, sedih: luar
    display.fillTriangle(dalam, y - 1, luar, y - 1, ujung, y + potong, K);
  }
  int naik = round(m.bawah * t * 0.7f);           // pipi naik: mata jadi ^ ^
  if (naik > 4) display.fillCircle(cx, y + t + 22 - naik, 22, K);
}

// mulut: lengkung ikut m.senyum, terbuka ikut m.mulut
void mulutMochi(int cx, int cy) {
  if (m.mulut > 0.5f) {
    bool tawa = m.senyum > 0.5f;                  // tawa: setengah lingkaran, kaget: bulat
    int r = round(m.mulut * (tawa ? 4.0f : 2.0f));
    display.fillCircle(cx, cy, r, W);
    if (tawa) display.fillRect(cx - r, cy - r, 2 * r + 1, r, K);
    return;
  }
  int lama = 0;
  for (int x = -8; x <= 8; x++) {
    int y = cy + round(m.senyum * 2.0f * (0.5f - (x * x) / 64.0f));
    if (x > -8) {
      display.drawLine(cx + x - 1, lama, cx + x, y, W);
      display.drawLine(cx + x - 1, lama + 1, cx + x, y + 1, W);   // tebal 2 piksel
    }
    lama = y;
  }
}

void mochi(float kedip, unsigned long t) {
  int dx = round(kx * 2 + lx);
  int cy = 20 + round(constrain(ky + ly, -3.0f, 3.0f));
  float tutup = max(m.atas, kedip);
  mataMochi(38 + dx, cy, true, tutup);
  mataMochi(90 + dx, cy, false, max(tutup, m.wink));

  mulutMochi(64 + dx, cy + 23);

  if (mood == 3 && m.miring < -0.7f) {            // air mata
    int turun = (t / 90) % 8;
    display.fillCircle(30 + dx, cy + 16 + turun, 2, W);
    display.fillCircle(98 + dx, cy + 16 + (turun + 4) % 8, 2, W);
  }

  // ucapan di bawah tengah, muncul satu per satu
  const char* teks = teksKu.length() ? teksKu.c_str() : UCAPAN_MOCHI[mood];
  int huruf = (t - gantiMood) / 90;
  display.setTextColor(W);
  display.setCursor(64 - (int)strlen(teks) * 3, 56);
  for (const char* c = teks; *c && huruf > 0; c++, huruf--) display.print(*c);
}

uint8_t foto[1024];          // 128x64, 1 bit per piksel
bool tampilFoto = false;
bool adaFoto = false;

// simpan pilihan terakhir (dipanggil hanya saat ada perintah dari HP)
void simpan() {
  simpanan.putInt("pilihan", pilihan);
  simpanan.putInt("tampilan", tampilan);
  simpanan.putBool("adaFoto", tampilFoto);
}

void gambarFoto() {
  display.clearDisplay();
  display.drawBitmap(0, 0, foto, 128, 64, W);
  display.display();
}

// kembalikan keadaan terakhir saat alat dinyalakan
void muat() {
  simpanan.begin("meowmeow", false);
  pilihan = constrain((int)simpanan.getInt("pilihan", -1), -1, 6);
  tampilan = constrain((int)simpanan.getInt("tampilan", 0), 0, 1);
  adaFoto = simpanan.getBytes("foto", foto, sizeof(foto)) == sizeof(foto);
  tampilFoto = simpanan.getBool("adaFoto", false) && adaFoto;
  pasangTeks(simpanan.getString("teks", ""));
  if (tampilFoto) gambarFoto();
}

// halaman web mengambil foto yang tersimpan untuk pratinjau
void kirimBalikFoto() {
  String hex;
  hex.reserve(2048);
  char dua[3];
  for (int i = 0; i < 1024; i++) {
    snprintf(dua, sizeof(dua), "%02x", foto[i]);
    hex += dua;
  }
  server.send(200, "text/plain", hex);
}

//menambahkan ui ux di halaman.h

#include "halaman.h"
#include "font.h"
#include "bg.h"
#include "jaringan.h"
#include "jam.h"
#include "cuaca.h"
#include "animasicuaca.h"
#include "wifi_layar.h"

void latar() {
  server.sendHeader("Cache-Control", "max-age=86400");
  server.send_P(200, "image/jpeg", (const char*)BG_JPG, sizeof(BG_JPG));
}

void terimaFoto() {
  String d = server.arg("d");
  if (d.length() != 2048) {
    server.send(400, "text/plain", "Invalid photo data");
    return;
  }
  char dua[3] = {0, 0, 0};
  for (int i = 0; i < 1024; i++) {
    dua[0] = d[2 * i];
    dua[1] = d[2 * i + 1];
    foto[i] = strtol(dua, nullptr, 16);
  }
  adaFoto = true;
  tampilFoto = true;
  gambarFoto();
  simpanan.putBytes("foto", foto, sizeof(foto));
  simpan();
  server.send(200, "text/plain", "OK");
}

void fotoSlide() {
  if (!adaFoto) {
    server.send(400, "text/plain", "Send a photo first.");
    return;
  }
  tampilFoto = false;
  simpan();
  layarAktif[3] = true;
  simpanan.putBool("lAkt3", true);
  server.send(200, "text/plain", "OK");
}

void fotoStay() {
  if (!adaFoto) {
    server.send(400, "text/plain", "Send a photo first.");
    return;
  }
  tampilFoto = true;
  gambarFoto();
  simpan();
  server.send(200, "text/plain", "OK");
}

void fotoHapus() {
  memset(foto, 0, sizeof(foto));
  adaFoto = false;
  tampilFoto = false;
  simpan();
  simpanan.remove("foto");
  layarAktif[3] = false;
  simpanan.putBool("lAkt3", false);
  server.send(200, "text/plain", "OK");
}

// halaman utama, ditambah tombol Clock kalau belum ada
void halaman() {
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html; charset=utf-8", "");
  server.sendContent_P(HALAMAN);
  server.sendContent("<script>if(!document.querySelector('a[href=\"/jam\"]'))"
    "document.querySelector('nav').insertAdjacentHTML('beforeend',"
    "'<a class=\"btn\" href=\"/jam\" style=\"text-decoration:none\">Clock</a>')</script>");
  server.sendContent("");
}

void fontCss() {
  server.sendHeader("Cache-Control", "max-age=86400");
  server.send_P(200, "text/css", FONT_CSS);
}

void aturMood() {
  if (server.hasArg("m")) {
    pilihan = constrain((int)server.arg("m").toInt(), -1, 6);
    tampilFoto = false;
    simpan();
  }
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "text/plain", "OK");
}

void aturTampilan() {
  if (server.hasArg("g")) {
    tampilan = constrain((int)server.arg("g").toInt(), 0, 1);
    tampilFoto = false;
    simpan();
  }
  server.send(200, "text/plain", "OK");
}

void aturUcapan() {
  if (server.hasArg("t")) {
    pasangTeks(server.arg("t"));
    simpanan.putString("teks", teksKu);
    tampilFoto = false;
    gantiMood = millis();   // teks diketik ulang dari awal
    simpan();
  }
  server.send(200, "text/plain", "OK");
}

void aturElus() {
  int s = constrain((int)server.arg("s").toInt(), 0, 2);
  jariX = constrain(server.arg("x").toFloat(), -1.0f, 1.0f);
  jariY = constrain(server.arg("y").toFloat(), -1.0f, 1.0f);
  if (elus && !s) senangSampai = millis() + 3000;   // dilepas: senang 3 detik
  elus = s;
  sentuhAkhir = millis();
  server.send(200, "text/plain", "OK");
}

void setup() {
  delay(500);
  Wire.begin(SDA_PIN, SCL_PIN);
  if (!mulaiLayar()) {
    while (true) delay(1000);
  }
  muat();
  randomSeed(micros());
  lalu = millis();

  wifiMulai();
  jamMulai();
  cuacaMulai();
  wifiLayarMulai();
  server.on("/", halamanUtamaLengkap);
  server.on("/font.css", fontCss);
  server.on("/bg.jpg", latar);
  server.on("/status", status);
  server.on("/mood", aturMood);
  server.on("/tampilan", aturTampilan);
  server.on("/ucap", aturUcapan);
  server.on("/elus", aturElus);
  server.on("/foto", HTTP_POST, terimaFoto);
  server.on("/foto", HTTP_GET, kirimBalikFoto);
  server.on("/foto/slide", HTTP_POST, fotoSlide);
  server.on("/foto/stay", HTTP_POST, fotoStay);
  server.on("/foto/hapus", HTTP_POST, fotoHapus);
  server.begin();
}

void loop() {
  server.handleClient();
  wifiLoop();
  jamLoop();
  cuacaLoop();
  wifiLayarLoop();

  static bool fotoTertutup = false;
  if (tampilFoto) {
    static unsigned long fotoTick = 0;
    if (millis() - fotoTick >= 30) {
      fotoTick = millis();
      if (jamDilihat() || paksaJam) {
        if (renderJamBuffer()) { display.display(); fotoTertutup = true; }
      } else if (cuacaDilihat() || paksaCuaca) {
        renderCuacaBuffer(); display.display(); fotoTertutup = true;
      } else if (wifiDilihat() || paksaWifi) {
        renderWifiBuffer(); display.display(); fotoTertutup = true;
      } else if (fotoTertutup) {
        gambarFoto(); fotoTertutup = false;
      }
    }
    return;   // foto tetap tampil sampai ekspresi dipilih
  }
  fotoTertutup = false;
  unsigned long now = millis();
  if (now - lalu < 30) return;
  float dt = min((now - lalu) / 1000.0f, 0.1f);
  lalu = now;

  // kalau sinyal "lepas" hilang, anggap sudah dilepas
  if (elus && now - sentuhAkhir > 1500) { elus = 0; senangSampai = now + 3000; }
  bool manja = elus == 2 || (!elus && (long)(senangSampai - now) > 0);
  if (manja != sedangManja) {
    if (manja) moodAsal = mood; else mood = moodAsal;
    sedangManja = manja;
    gantiMood = now;
  }

  if (!manja && now - gantiMood > 4000) {
    mood = (mood + 1) % 7;
    gantiMood = now;
  }
  if (TES_MOOD >= 0) mood = TES_MOOD;
  if (pilihan >= 0) mood = pilihan;
  if (manja) mood = 1;

  if (now - gantiArah > 1600) {
    gantiArah = now;
    bool diam = (mood == 4 || mood == 5);
    kxT = diam ? 0 : random(-2, 3);
    kyT = random(-1, 2);
    lxT = diam ? 0 : random(-2, 3);
    lyT = diam ? 0 : random(-1, 2);
  }

  if (elus) {             // kepala dan mata mengikuti jari
    kxT = lxT = jariX * 2;
    kyT = lyT = jariY * 2;
  }

  const Muka &t = EKSPRESI[mood];
  float laju = 5;
  m.atas   = ikut(m.atas,   elus == 2 ? 1.0f : t.atas, elus == 2 ? 12 : laju, dt);
  m.bawah  = ikut(m.bawah,  t.bawah,  laju, dt);
  m.miring = ikut(m.miring, t.miring, laju, dt);
  m.pupil  = ikut(m.pupil,  t.pupil,  laju, dt);
  m.senyum = ikut(m.senyum, t.senyum, laju, dt);
  m.mulut  = ikut(m.mulut,  t.mulut,  laju, dt);
  m.nunduk = ikut(m.nunduk, t.nunduk, 3, dt);
  m.wink   = ikut(m.wink,   t.wink,   8, dt);

  fase += dt * (mood == 4 ? 1.5f : 3.0f);
  if (fase > TWO_PI * 100) fase = 0;
  kx = ikut(kx, kxT, 4, dt);
  ky = ikut(ky, kyT * 0.5f + m.nunduk + sin(fase) * 0.6f, 6, dt);
  lx = ikut(lx, lxT, 10, dt);
  ly = ikut(ly, lyT, 10, dt);

  // kedipan halus tiap 3,5 detik
  if (now - kedipMulai > 3500) kedipMulai = now;
  float kedip = 0;
  if (now - kedipMulai < 250) kedip = sin(PI * (now - kedipMulai) / 250.0f);

  int layarTarget = pilihLayarSekarang(elus || sedangManja);
  if (layarTarget != layarLalu) {
    mulaiGeserLayar();
    layarLalu = layarTarget;
  }

  if (layarTarget == 1 && renderJamBuffer()) {
    terapkanTransisi();
    display.display();
    return;
  }
  if (layarTarget == 2) {
    renderCuacaBuffer();
    terapkanTransisi();
    display.display();
    return;
  }
  if (layarTarget == 3) {
    display.clearDisplay();
    display.drawBitmap(0, 0, foto, 128, 64, W);
    terapkanTransisi();
    display.display();
    return;
  }
  if (layarTarget == 4) {
    renderWifiBuffer();
    terapkanTransisi();
    display.display();
    return;
  }

  display.clearDisplay();
  ekorLaju  = ikut(ekorLaju,  EKOR_LAJU[mood],  3, dt);
  ekorAyun  = ikut(ekorAyun,  EKOR_AYUN[mood],  3, dt);
  ekorLemas = ikut(ekorLemas, EKOR_LEMAS[mood], 3, dt);
  kuping    = ikut(kuping,    KUPING[mood],     6, dt);
  ekorFase += dt * ekorLaju;
  if (ekorFase > TWO_PI) ekorFase -= TWO_PI;
  mataL = ikut(mataL, MATA_L[mood], 6, dt);
  mataT = ikut(mataT, MATA_T[mood], 6, dt);
  if (tampilan == 1) {
    mochi(kedip, now);
    if (manja) {                       // hati naik di kiri dan kanan
      int naik = (now / 80) % 24;
      hati(9, 52 - naik);
      hati(119, 52 - (naik + 12) % 24);
    }
    emoji(119, 9);
  } else {
    badan(sin(ekorFase) * ekorAyun);
    kepala(max(m.atas, kedip));
    ucapan(now - gantiMood);
    hiasan();
    emoji(107, 22 + round(sin(fase) * 2));
  }
  gambarHujanKucing();
  terapkanTransisi();
  display.display();
}
