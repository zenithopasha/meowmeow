#pragma once
// Tampilan cuaca baru (OLED + web). Di-include SETELAH "cuaca.h".

// jam asli untuk slot -1,+1,+2,+3 dihitung dari waktu ambil data; -1 = belum tahu
int jamSlot(int i) {
  if (!cuacaTerakhirOk) return -1;
  const int geser[4] = {-1, 1, 2, 3};
  time_t t = cuacaTerakhirOk;
  struct tm w;
  localtime_r(&t, &w);
  return (w.tm_hour + geser[i] + 24) % 24;
}

bool jamMalam(int h) { return h >= 0 && (h < 6 || h >= 18); }

bool sekarangMalam() {
  time_t s = time(nullptr);
  if (s < 1700000000) return false;
  struct tm w;
  localtime_r(&s, &w);
  return jamMalam(w.tm_hour);
}

const char* kodePendek(int k, bool malam) {
  if (k == 0) return malam ? "CLR" : "SUN";
  if (k <= 2) return "FAIR";
  if (k == 45 || k == 48) return "FOG";
  if (k >= 53 && k <= 57) return "DRZL";
  if (apakahHujan(k) && k < 95) return "RAIN";
  if (k >= 71 && k <= 77) return "SNOW";
  if (k >= 95) return "STRM";
  return "CLDY";
}

void tulisTengah(int cx, int y, const char* s, uint16_t warna) {
  display.setTextSize(1);
  display.setTextColor(warna);
  display.setCursor(cx - (int)(strlen(s) * 6 - 1) / 2, y);
  display.print(s);
}

// 24 jam digambar "14:00" dengan titik dua sempit supaya muat di kartu
void tulisJam(int cx, int y, int h) {
  char b[6];
  if (h < 0) { tulisTengah(cx, y, "--", W); return; }
  if (!jam24) {
    snprintf(b, sizeof(b), "%d%s", h % 12 ? h % 12 : 12, h < 12 ? "AM" : "PM");
    tulisTengah(cx, y, b, W);
    return;
  }
  snprintf(b, sizeof(b), "%02d", h);
  display.setTextSize(1);
  display.setTextColor(W);
  display.setCursor(cx - 12, y);
  display.print(b);
  display.drawPixel(cx, y + 2, W);
  display.drawPixel(cx, y + 4, W);
  display.setCursor(cx + 2, y);
  display.print("00");
}

// ikon animasi: s = 1 kecil, 2 besar
void ikonCuaca(int cx, int cy, int k, bool malam, int s) {
  unsigned long ms = millis();
  if (k == 45 || k == 48) {
    for (int i = 0; i < 3; i++) {
      int dx = round(sin(ms / 400.0f + i * 2) * s);
      display.drawFastHLine(cx - 4 * s + dx, cy - 2 * s + i * 2 * s, 8 * s + 1, W);
    }
    return;
  }
  if (k == 0 && !malam) {
    int r = 1 + s + (s > 1 ? (ms / 500) % 2 : 0);
    display.fillCircle(cx, cy, r, W);
    for (int i = 0; i < 8; i++) {
      float a = ms / 1200.0f + i * PI / 4;
      display.drawLine(cx + round(cos(a) * (r + 2)), cy + round(sin(a) * (r + 2)),
                       cx + round(cos(a) * (r + 1 + s)), cy + round(sin(a) * (r + 1 + s)), W);
    }
    return;
  }
  if (k == 0) {                                   // bulan sabit + bintang
    display.fillCircle(cx, cy, 2 + 2 * s, W);
    display.fillCircle(cx + s + 1, cy - s, 1 + 2 * s, K);
    if ((ms / 400) % 3) display.drawPixel(cx + 3 * s + 1, cy - 2 * s, W);
    if ((ms / 550) % 3) display.drawPixel(cx + 4 * s, cy + s, W);
    return;
  }
  if (k <= 2) display.fillCircle(cx + 3 * s, cy - 2 * s, 1 + s, W);
  int x = cx + round(sin(ms / 600.0f + cx) * s);  // awan melayang
  display.fillCircle(x - 3 * s, cy + s, 1 + s, W);
  display.fillCircle(x, cy - s / 2, 2 + s, W);
  display.fillCircle(x + 3 * s, cy + s, 1 + s, W);
  display.fillRect(x - 3 * s, cy + s, 6 * s + 1, s + 2, W);
  if (k >= 95) {
    if ((ms / 200) % 4) {
      display.drawLine(cx + s, cy + s + 3, cx - s, cy + 2 * s + 3, W);
      display.drawLine(cx - s, cy + 2 * s + 3, cx + s, cy + 2 * s + 3, W);
      display.drawLine(cx + s, cy + 2 * s + 3, cx - 1, cy + 3 * s + 4, W);
    }
  } else if (apakahHujan(k) || (k >= 71 && k <= 77)) {
    bool salju = k >= 71 && k <= 77;
    for (int i = 0; i < 3; i++) {
      int rx = x - 2 * s + i * 2 * s;
      int ry = cy + s + 3 + (ms / (salju ? 220 : 90) + i * 2) % (2 * s + 1);
      if (salju) display.drawPixel(rx, ry, W);
      else display.drawLine(rx, ry, rx - 1, ry + s, W);
    }
  }
}

// geser masuk dari bawah saat layar cuaca baru muncul
int geserMasuk(unsigned long umur, int i) {
  float p = constrain(((long)umur - i * 90) / 320.0f, 0.0f, 1.0f);
  return round(powf(1.0f - p, 3.0f) * 36);
}

void renderKlasikBaru(const InfoCuaca &c, unsigned long umur) {
  unsigned long ms = millis();
  ikonCuaca(11, 10, c.kode, sekarangMalam(), 2);

  char kota[11];
  int n = strlen(c.nama);
  if (n <= 10) strcpy(kota, c.nama);
  else {                                          // nama panjang berjalan
    for (int i = 0; i < 10; i++) {
      int p = (ms / 350 + i) % (n + 3);
      kota[i] = p < n ? c.nama[p] : ' ';
    }
    kota[10] = '\0';
  }
  display.setTextSize(1);
  display.setTextColor(W);
  display.setCursor(23, 3);
  display.print(kota);
  display.setCursor(23, 14);
  display.print(teksCuaca(c.kode));

  char buf[8];
  snprintf(buf, sizeof(buf), "%d", (int)roundf(konvSuhu(c.suhu)));
  display.setTextSize(2);
  display.setCursor(108 - (int)strlen(buf) * 12, 4);
  display.print(buf);
  display.drawCircle(110, 6, 2, W);
  display.setTextSize(1);
  display.setCursor(115, 3);
  display.print((int)roundf(konvSuhu(c.maxHari)));
  display.setCursor(115, 14);
  display.print((int)roundf(konvSuhu(c.minHari)));

  for (int x = (ms / 150) % 4; x < 128; x += 4) display.drawPixel(x, 26, W);

  for (int i = 0; i < 4; i++) {
    int x = i * 32 + 1, y = 29 + geserMasuk(umur, i);
    int h = jamSlot(i), k = c.kodeJam[i];
    bool malam = jamMalam(h), hujan = apakahHujan(k);
    display.drawRoundRect(x, y, 30, 35, 5, W);
    tulisJam(x + 15, y + 3, h);
    ikonCuaca(x + 15, y + 17, k, malam, 1);
    if (hujan) display.fillRoundRect(x + 2, y + 24, 26, 9, 2, W);
    tulisTengah(x + 15, y + 25, kodePendek(k, malam), hujan ? K : W);
  }
}

// karakter: matahari (cerah siang), bulan tidur (cerah malam), selain itu awan
void karakterCuaca(int cx, int cy, int k, bool malam) {
  unsigned long ms = millis();
  cy += round(sin(ms / 350.0f));
  if (k == 0 && !malam) {
    display.fillCircle(cx, cy, 9, W);
    for (int i = 0; i < 8; i++) {
      float a = ms / 1500.0f + i * PI / 4;
      display.drawLine(cx + round(cos(a) * 11), cy + round(sin(a) * 11),
                       cx + round(cos(a) * 13), cy + round(sin(a) * 13), W);
    }
  } else if (k == 0) {
    display.fillCircle(cx, cy, 12, W);
    int z = (ms / 300) % 6;
    display.setTextSize(1);
    display.setTextColor(W);
    display.setCursor(cx - 28, 26 - z);
    display.print("z");
    if (z > 2) display.drawPixel(cx + 20, cy - 8, W);
    display.drawPixel(cx + 24, cy + 6, W);
  } else {
    if (k <= 2) {
      if (malam) {
        display.fillCircle(cx + 19, cy - 6, 5, W);
        display.fillCircle(cx + 22, cy - 8, 4, K);
      } else {
        display.fillCircle(cx + 18, cy - 6, 5, W);
        for (int i = 0; i < 8; i++) {
          float a = ms / 900.0f + i * PI / 4;
          display.drawPixel(cx + 18 + round(cos(a) * 8), cy - 6 + round(sin(a) * 8), W);
        }
      }
    }
    display.fillCircle(cx - 11, cy + 3, 7, W);
    display.fillCircle(cx, cy - 3, 10, W);
    display.fillCircle(cx + 11, cy + 3, 7, W);
    display.fillRoundRect(cx - 18, cy + 2, 37, 9, 4, W);
  }

  bool tidur = k == 0 && malam;
  bool kedip = (ms % 3600) < 160;
  int lirik = round(sin(ms / 1100.0f));
  for (int e = -1; e <= 1; e += 2) {
    int ex = cx + e * 5, ey = cy;
    if (tidur || kedip) display.drawFastHLine(ex - 2, ey, 5, K);
    else {
      display.fillCircle(ex + lirik, ey, 2, K);
      display.drawPixel(ex + lirik - 1, ey - 1, W);
    }
  }
  if (k >= 95) {                                  // badai: cemberut
    display.drawFastHLine(cx - 2, cy + 5, 5, K);
    display.drawPixel(cx - 3, cy + 6, K);
    display.drawPixel(cx + 3, cy + 6, K);
  } else if (apakahHujan(k) || tidur) {
    display.fillCircle(cx, cy + 5, tidur ? 1 : 2, K);
  } else {                                        // senyum
    display.drawFastHLine(cx - 2, cy + 6, 5, K);
    display.drawPixel(cx - 3, cy + 5, K);
    display.drawPixel(cx + 3, cy + 5, K);
  }

  if (apakahHujan(k)) {
    for (int i = 0; i < 5; i++) {
      int rx = cx - 13 + i * 7;
      int ry = cy + 12 + (ms / 80 + i * 2) % 4;
      display.drawLine(rx, ry, rx - 1, ry + 2, W);
    }
    if (k >= 95 && (ms / 180) % 5 == 0) {
      display.drawLine(cx + 24, cy - 2, cx + 20, cy + 5, W);
      display.drawLine(cx + 20, cy + 5, cx + 25, cy + 5, W);
      display.drawLine(cx + 25, cy + 5, cx + 21, cy + 13, W);
    }
  }
}

void renderKartunBaru(const InfoCuaca &c, unsigned long umur) {
  display.drawRoundRect(0, 0, 128, 13, 5, W);
  char kota[11];
  strncpy(kota, c.nama, 10);
  kota[10] = '\0';
  display.setTextSize(1);
  display.setTextColor(W);
  display.setCursor(4, 3);
  display.print(kota);
  const char* kondisi = teksCuaca(c.kode);
  display.setCursor(125 - (int)strlen(kondisi) * 6, 3);
  display.print(kondisi);

  char buf[8];
  snprintf(buf, sizeof(buf), "%d", (int)roundf(konvSuhu(c.suhu)));
  int tw = strlen(buf) * 12;
  display.setTextSize(2);
  display.setCursor(4, 20);
  display.print(buf);
  display.drawCircle(6 + tw, 22, 2, W);
  display.setTextSize(1);
  display.setCursor(11 + tw, 20);
  display.print(cuacaFahrenheit ? "F" : "C");

  karakterCuaca(92, 27, c.kode, sekarangMalam());

  for (int i = 0; i < 4; i++) {
    int x = i * 32, y = 45 + geserMasuk(umur, i);
    int h = jamSlot(i), k = c.kodeJam[i];
    bool hujan = apakahHujan(k);
    if (i) for (int j = 0; j < 18; j += 3) display.drawPixel(x, y + j, W);
    tulisJam(x + 16, y, h);
    if (hujan) display.fillRoundRect(x + 3, y + 9, 27, 10, 3, W);
    tulisTengah(x + 16, y + 10, kodePendek(k, jamMalam(h)), hujan ? K : W);
  }
}

void renderCuacaBuffer() {
  static unsigned long akhir = 0, mulai = 0;
  unsigned long ms = millis();
  if (ms - akhir > 300) mulai = ms;               // layar baru muncul
  akhir = ms;
  display.clearDisplay();
  const InfoCuaca &c = cuacaAktif();
  if (!c.valid) {
    tulisTengah(64, 28, "Loading weather...", W);
    return;
  }
  if (cuacaTema == 1) renderKartunBaru(c, ms - mulai);
  else renderKlasikBaru(c, ms - mulai);
}

// ===== Web: salinan persis gambar OLED (128x64, satu warna) =====
const char SKRIP_CUACA[] = R"HTML(<style>
#layar #lc{display:none!important}
#layar #lc2{display:none;width:92%;height:auto}
#layar.cuaca #lc2{display:block}
</style>
<script>
(() => {
  const layar = document.getElementById('layar'), kv = document.createElement('canvas');
  kv.id = 'lc2'; kv.width = 128; kv.height = 64; layar.append(kv);
  const d = kv.getContext('2d'), opsi = document.querySelector('#c_tema option[value="1"]');
  if (opsi) opsi.textContent = 'Cartoon';
  const W = '#bfeaff', K = '#000', R = Math.round, PI = Math.PI;
  const px = (x,y,w=W) => { d.fillStyle = w; d.fillRect(x,y,1,1); };
  const kotak = (x,y,p,l,w=W) => { d.fillStyle = w; d.fillRect(x,y,p,l); };
  const disk = (x,y,r,w=W) => { for (let j=-r;j<=r;j++) for (let i=-r;i<=r;i++) if (i*i+j*j <= r*r+r*.8) px(x+i,y+j,w); };
  function garis(x0,y0,x1,y1,w=W) {
    const n = Math.max(Math.abs(x1-x0), Math.abs(y1-y0), 1);
    for (let i=0;i<=n;i++) px(R(x0+(x1-x0)*i/n), R(y0+(y1-y0)*i/n), w);
  }
  function rr(x,y,p,l,r,isi,w=W) {
    const di = (i,j) => i>=0 && j>=0 && i<p && j<l && Math.hypot(Math.max(r-i,i-(p-1-r),0), Math.max(r-j,j-(l-1-r),0)) <= r+.4;
    for (let j=0;j<l;j++) for (let i=0;i<p;i++)
      if (di(i,j) && (isi || !(di(i-1,j)&&di(i+1,j)&&di(i,j-1)&&di(i,j+1)))) px(x+i,y+j,w);
  }
  function teks(s,x,y,w=W,z=1) {
    d.fillStyle = w;
    [...String(s)].forEach((h,i) => (HURUF[h]||[]).forEach((b,j) => {
      for (let k=0;k<5;k++) if (b & (16>>k)) d.fillRect(x+(i*6+k)*z, y+j*z, z, z);
    }));
  }
  const tengah = (cx,y,s,w=W) => teks(s, cx-Math.floor((s.length*6-1)/2), y, w);
  const hujanKah = k => (k>=53&&k<=67)||(k>=80&&k<=82)||(k>=95&&k<=99);
  const malamKah = h => h>=0 && (h<6||h>=18);
  const pendek = (k,m) => k===0 ? (m?'CLR':'SUN') : k<=2 ? 'FAIR' : k===45||k===48 ? 'FOG' : k>=53&&k<=57 ? 'DRZL' :
    hujanKah(k)&&k<95 ? 'RAIN' : k>=71&&k<=77 ? 'SNOW' : k>=95 ? 'STRM' : 'CLDY';
  let data = null, f24 = 0, mulai = 0, kunci = '';
  function tulisJam(cx,y,h) {
    if (h<0) return tengah(cx,y,'--');
    if (!f24) return tengah(cx,y,(h%12||12)+(h<12?'AM':'PM'));
    teks(String(h).padStart(2,'0'),cx-12,y); px(cx,y+2); px(cx,y+4); teks('00',cx+2,y);
  }
  function ikon(cx,cy,k,m,s,ms) {
    if (k===45||k===48) { for (let i=0;i<3;i++) kotak(cx-4*s+R(Math.sin(ms/400+i*2)*s), cy-2*s+i*2*s, 8*s+1, 1); return; }
    if (k===0&&!m) {
      const r = 1+s+(s>1 ? Math.floor(ms/500)%2 : 0); disk(cx,cy,r);
      for (let i=0;i<8;i++) { const a=ms/1200+i*PI/4, C=Math.cos(a), S=Math.sin(a);
        garis(cx+R(C*(r+2)), cy+R(S*(r+2)), cx+R(C*(r+1+s)), cy+R(S*(r+1+s))); }
      return;
    }
    if (k===0) {
      disk(cx,cy,2+2*s); disk(cx+s+1,cy-s,1+2*s,K);
      if (Math.floor(ms/400)%3) px(cx+3*s+1,cy-2*s);
      if (Math.floor(ms/550)%3) px(cx+4*s,cy+s);
      return;
    }
    if (k<=2) disk(cx+3*s,cy-2*s,1+s);
    const x = cx+R(Math.sin(ms/600+cx)*s);
    disk(x-3*s,cy+s,1+s); disk(x,cy-Math.floor(s/2),2+s); disk(x+3*s,cy+s,1+s); kotak(x-3*s,cy+s,6*s+1,s+2);
    if (k>=95) {
      if (Math.floor(ms/200)%4) { garis(cx+s,cy+s+3,cx-s,cy+2*s+3); garis(cx-s,cy+2*s+3,cx+s,cy+2*s+3); garis(cx+s,cy+2*s+3,cx-1,cy+3*s+4); }
    } else if (hujanKah(k)||(k>=71&&k<=77)) {
      const salju = k>=71&&k<=77;
      for (let i=0;i<3;i++) { const rx=x-2*s+i*2*s, ry=cy+s+3+(Math.floor(ms/(salju?220:90))+i*2)%(2*s+1);
        if (salju) px(rx,ry); else garis(rx,ry,rx-1,ry+s); }
    }
  }
  const geser = (umur,i) => R(Math.pow(1-Math.min(Math.max((umur-i*90)/320,0),1),3)*36);
  function klasik(c,jam,malam,ms,umur) {
    ikon(11,10,c.kode,malam,2,ms);
    const n = c.nama.length;
    teks(n<=10 ? c.nama : [...Array(10)].map((_,i) => c.nama[(Math.floor(ms/350)+i)%(n+3)]||' ').join(''), 23, 3);
    teks(c.kondisi,23,14);
    teks(c.suhu, 108-String(c.suhu).length*12, 4, W, 2); rr(108,4,5,5,2,false);
    teks(c.max,115,3); teks(c.min,115,14);
    for (let x=Math.floor(ms/150)%4;x<128;x+=4) px(x,26);
    c.hari.forEach((h,i) => {
      const x=i*32+1, y=29+geser(umur,i), m=malamKah(jam[i]), hj=hujanKah(h.k);
      rr(x,y,30,35,5,false); tulisJam(x+15,y+3,jam[i]); ikon(x+15,y+17,h.k,m,1,ms);
      if (hj) rr(x+2,y+24,26,9,2,true);
      tengah(x+15,y+25,pendek(h.k,m),hj?K:W);
    });
  }
  function karakter(cx,cy,k,m,ms) {
    cy += R(Math.sin(ms/350));
    if (k===0&&!m) {
      disk(cx,cy,9);
      for (let i=0;i<8;i++) { const a=ms/1500+i*PI/4, C=Math.cos(a), S=Math.sin(a);
        garis(cx+R(C*11),cy+R(S*11),cx+R(C*13),cy+R(S*13)); }
    } else if (k===0) {
      disk(cx,cy,12);
      const z = Math.floor(ms/300)%6;
      teks('z',cx-28,26-z); if (z>2) px(cx+20,cy-8); px(cx+24,cy+6);
    } else {
      if (k<=2) {
        if (m) { disk(cx+19,cy-6,5); disk(cx+22,cy-8,4,K); }
        else { disk(cx+18,cy-6,5); for (let i=0;i<8;i++) { const a=ms/900+i*PI/4; px(cx+18+R(Math.cos(a)*8), cy-6+R(Math.sin(a)*8)); } }
      }
      disk(cx-11,cy+3,7); disk(cx,cy-3,10); disk(cx+11,cy+3,7); rr(cx-18,cy+2,37,9,4,true);
    }
    const tidur = k===0&&m, kedip = ms%3600<160, lirik = R(Math.sin(ms/1100));
    [-5,5].forEach(e => {
      if (tidur||kedip) kotak(cx+e-2,cy,5,1,K);
      else { disk(cx+e+lirik,cy,2,K); px(cx+e+lirik-1,cy-1); }
    });
    if (k>=95) { kotak(cx-2,cy+5,5,1,K); px(cx-3,cy+6,K); px(cx+3,cy+6,K); }
    else if (hujanKah(k)||tidur) disk(cx,cy+5,tidur?1:2,K);
    else { kotak(cx-2,cy+6,5,1,K); px(cx-3,cy+5,K); px(cx+3,cy+5,K); }
    if (hujanKah(k)) {
      for (let i=0;i<5;i++) { const rx=cx-13+i*7, ry=cy+12+(Math.floor(ms/80)+i*2)%4; garis(rx,ry,rx-1,ry+2); }
      if (k>=95 && Math.floor(ms/180)%5===0) { garis(cx+24,cy-2,cx+20,cy+5); garis(cx+20,cy+5,cx+25,cy+5); garis(cx+25,cy+5,cx+21,cy+13); }
    }
  }
  function kartun(c,jam,malam,ms,umur) {
    rr(0,0,128,13,5,false); teks(c.nama.slice(0,10),4,3); teks(c.kondisi,125-c.kondisi.length*6,3);
    const tw = String(c.suhu).length*12;
    teks(c.suhu,4,20,W,2); rr(4+tw,20,5,5,2,false); teks(c.f?'F':'C',11+tw,20);
    karakter(92,27,c.kode,malam,ms);
    c.hari.forEach((h,i) => {
      const x=i*32, y=45+geser(umur,i), hj=hujanKah(h.k);
      if (i) for (let j=0;j<18;j+=3) px(x,y+j);
      tulisJam(x+16,y,jam[i]);
      if (hj) rr(x+3,y+9,27,10,3,true);
      tengah(x+16,y+10,pendek(h.k,malamKah(jam[i])),hj?K:W);
    });
  }
  let lalu = 0;
  function anim(ms) {
    requestAnimationFrame(anim);
    if (!layar.classList.contains('cuaca')) { kunci = ''; return; }
    if (ms-lalu < 33) return;
    lalu = ms;
    d.clearRect(0,0,128,64);
    if (!data || !data.valid) return tengah(64,28,'Loading weather...');
    if (kunci !== data.nama+data.tema) { kunci = data.nama+data.tema; mulai = ms; }
    const jamWIB = t => new Date(t+7*3600000).getUTCHours();
    const jam = [-1,1,2,3].map(o => data.okAt ? (jamWIB(data.okAt*1000)+o+24)%24 : -1);
    (data.tema === 1 ? kartun : klasik)(data, jam, malamKah(jamWIB(Date.now())), ms, ms-mulai);
  }
  async function ambil() {
    if (layar.classList.contains('cuaca') && !document.hidden) try {
      const o = {cache: 'no-store'};
      data = await (await fetch('/cuaca/status', o)).json();
      f24 = (await (await fetch('/jam/status', o)).json()).f24;
    } catch (e) {}
    setTimeout(ambil, 1000);
  }
  ambil();
  requestAnimationFrame(anim);
})();
</script>)HTML";

void halamanCuacaBaru() {
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html; charset=utf-8", "");
  server.sendContent_P(HALAMAN);
  server.sendContent_P(TAB_LENGKAP);
  server.sendContent_P(SKRIP_CUACA);
  server.sendContent("");
}