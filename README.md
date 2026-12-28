# meowmeow <3

Kucing kecil di layar OLED, menggunakan ESP32. Kucingnya bisa berkedip, menggoyang ekor, menggerakkan telinga, dan ganti ekspresi. Kalian juga bisa mengaturnya dari HP, termasuk mengirim foto ke layarnya.

## Fitur

- 7 ekspresi dengan ucapan dan ikon masing-masing
- Ganti ekspresi otomatis tiap 4 detik, atau pilih sendiri dari HP
- Kirim foto ke OLED: geser, zoom, dan putar dulu di browser
- Wi-Fi dari ESP32 sendiri, tanpa router dan tanpa internet

| No | Ekspresi | Di layar |
|----|----------|----------|
| 0 | Santai | `meow~` |
| 1 | Senang | `im happy!` |
| 2 | Marah | `im angry!` |
| 3 | Sedih | `im sad..` |
| 4 | Tidur | `zzz..` |
| 5 | Kaget | `whoa!` |
| 6 | Goda | `meww <3` |

## Yang dibutuhkan

- Board ESP32 yang punya GPIO 8 dan 9 bebas (atau ganti pinnya di kode)
- OLED SSD1306 128x64, I2C, alamat `0x3C`
- 4 kabel jumper dan kabel USB

## Rangkaian

| OLED | ESP32 |
|------|-------|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO 8 |
| SCL | GPIO 9 |

## Cara upload

1. Pasang Arduino IDE.
2. Lewat Boards Manager, pasang **esp32** by Espressif Systems.
3. Lewat Library Manager, pasang **Adafruit SSD1306** dan **Adafruit GFX Library**.
4. Buka `sketch_dec28a/sketch_dec28a.ino`. File `halaman.h` harus ada di folder yang sama.
5. Pilih board dan port, lalu klik **Upload**.

## Cara pakai

1. Nyalakan ESP32.
2. Sambungkan HP ke Wi-Fi:
   - Nama: `meowmeow`
   - Password: `meowmeowjuara1`
3. Buka `http://192.168.4.1` di browser. Kalau HP bilang Wi-Fi ini tidak punya internet, tetap tersambung.
4. Pilih ekspresi, atau tekan **Ganti sendiri** untuk mode otomatis.

### Kirim foto

1. Tekan **Pilih foto** (JPG atau PNG).
2. Geser, zoom, atau putar sampai pas. Pratinjaunya hitam putih seperti di OLED.
3. Tekan **Kirim ke kucing**.

Foto yang kontras hasilnya paling jelas. Foto tetap tampil sampai kamu memilih ekspresi lagi, dan hilang kalau ESP32 mati.

## Pengaturan di kode

| Yang diubah | Bagian di `.ino` |
|-------------|------------------|
| Pin I2C | `SDA_PIN`, `SCL_PIN` |
| Alamat OLED | `OLED_ADDR` |
| Kunci satu ekspresi untuk tes | `TES_MOOD` (0 sampai 6, `-1` untuk normal) |
| Nama dan password Wi-Fi | `WiFi.softAP(...)` di `setup()` |
| Ucapan kucing | `UCAPAN` (maksimal 7 huruf per baris) |
| Bentuk wajah | `EKSPRESI` |

Kalau kamu mengubah ucapan, ubah juga daftar `E` di `halaman.h` supaya halaman web cocok.

Password di atas bisa dibaca siapa saja yang melihat repo ini, jadi ganti sebelum dipakai di tempat ramai. Password baru minimal 8 karakter.

## API

| Method | Alamat | Fungsi |
|--------|--------|--------|
| GET | `/` | Halaman kontrol |
| GET | `/status` | Kondisi saat ini, contoh `{"m":-1,"foto":false}` |
| GET | `/mood?m=2` | Pilih ekspresi (`-1` sampai `6`) |
| POST | `/foto` | Kirim foto di field `d`: 2048 karakter hex (128x64, 1 bit per piksel) |

## Struktur file

```
sketch_dec28a/
├── sketch_dec28a.ino   # animasi kucing dan server
└── halaman.h           # halaman web kontrol
```

## Kalau ada masalah

- **Layar gelap dan Wi-Fi tidak muncul:** program berhenti kalau OLED gagal dimulai. Cek kabel dan alamat I2C.
- **Halaman tidak terbuka:** pastikan HP masih tersambung ke `meowmeow`. Coba matikan data seluler.
