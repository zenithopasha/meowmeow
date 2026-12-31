# meowmeow

An ESP32 draws a small cat on a 128 by 64 OLED. The cat blinks and wags its tail. The ears follow the mood, and the face changes every 4 seconds. From your phone you pick a face, type a short line, pet the screen, or send a photo. The same page shows a clock and the weather after the board joins your home Wi-Fi.

The OLED cycles Cat, Clock, Weather, and Photo. You set the order and the hold time in the Display tab.

## What it does

- Two faces: Cat, or Mochi with robot eyes
- Seven moods, with built-in lines or a line you type (15 characters, 7 per row)
- Auto switch every 4 seconds, or one mood you lock
- Petting on the page: the eyes follow your finger, a long press closes them, then the face stays happy for 3 seconds
- A black and white 128 by 64 photo that covers the cat, or joins the Display cycle
- The board keeps its own hotspot up and can join your home Wi-Fi so the clock and weather can update
- An NTP clock in WIB, Orbital or Flip Clock, 12 hour or 24 hour
- Open-Meteo weather for up to six cities, Classic Card or Cartoon
- Raindrops over the cat while the city on screen is raining
- The ESP32 stores the face, the line, the photo, the home network, the clock, the cities, and the display order after you unplug it

| No | Mood | On screen |
|----|------|-----------|
| 0 | Chill | `meow~` |
| 1 | Happy | `im happy!` |
| 2 | Angry | `im angry!` |
| 3 | Sad | `im sad..` |
| 4 | Sleep | `zzz..` |
| 5 | Shocked | `whoa!` |
| 6 | Tease | `meww <3` |

Mochi uses `mochi~`, `mochi happy!`, and the matching lines for the other moods. A line you type replaces the built-in one. **Default words** clears it.

## You need

- An ESP32 with GPIO 8 and GPIO 9 free for I2C. You can change the pins in the sketch.
- A 128 by 64 I2C OLED at address `0x3C`. The sketch targets an SSD1306. For an SH1106, set `PAKAI_SH1106` to `1`.
- Four jumper wires and a USB cable.
- A home Wi-Fi network if you want the clock and weather. The cat, the photo, and the hotspot run on their own.

## Wiring

| OLED | ESP32 |
|------|-------|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO 8 |
| SCL | GPIO 9 |

## Upload

1. Install Arduino IDE.
2. In Boards Manager, install **esp32** by Espressif Systems.
3. In Library Manager, install **Adafruit SSD1306** and **Adafruit GFX Library**. If you set `PAKAI_SH1106` to `1`, install **Adafruit SH110X** too.
4. Open `sketch_dec28a/sketch_dec28a.ino`. Keep every `.h` file in that same folder.
5. Pick the board and port, then click **Upload**.

## Use it

1. Power the ESP32. A dark screen and a missing hotspot mean the OLED failed to start, and the sketch is sitting in a loop.
2. Join the board's Wi-Fi.
   - Name: `Meowmochi`
   - Password: `meowmeowjuara1`
3. Open `http://192.168.4.1`. Stay on that Wi-Fi even when the phone warns about a missing internet link.
4. After the board joins your home network, open the same page at `http://mochi.local` or at the address shown on the WiFi tab.

The page has Moods, Photo, WiFi, Clock, Weather, and Display.

### Face and words

Tap **Cat** or **Mochi**. Tap a mood, or tap **Auto switch** to let the face rotate. Type under **Meow something** and press **Say it**. Touch the face on the page to pet it. A pet holds the OLED on the cat and pauses the screen cycle.

### Photo

1. Press **Choose photo** and pick a JPG or PNG.
2. Drag, zoom, or press **Rotate 90°** until the crop looks right. The preview is black and white, like the OLED.
3. Press **Send to meow**. The photo covers the cat until you tap a mood.
4. **Add to Display slide** puts that photo in the screen cycle. **Stay** covers the cat with it. The delete action clears the photo and takes Photo out of the cycle.

A high-contrast photo is easier to read on the OLED. The photo stays in memory until you delete it from the page.

### Home Wi-Fi

On the WiFi tab, enter the network name and password, then press **Save and connect**. The `Meowmochi` hotspot stays up, so you can open the page from there if the home link drops. A locked network needs a password of 8 characters or more. **Forget network** clears the saved network.

### Clock

The clock syncs from `pool.ntp.org` and `time.google.com` to **WIB (UTC+7)**. It needs the home Wi-Fi link.

| Schedule | What you get |
|----------|----------------|
| Follow Display order | The clock takes its turn in the cycle |
| When the minute changes | The clock appears for the hold time you set, starting two seconds before the new minute |
| Every few seconds | The clock appears on a gap of 10 to 3600 seconds and holds for 3 to 30 seconds |
| Always | The clock stays up during the hours you allow |
| Off | The clock stays out of the cycle |

**Active from** and **Until** set the hours. Equal values mean the whole day. Themes are **Orbital** and **Flip Clock**.

### Weather

The board fetches weather from [Open-Meteo](https://open-meteo.com/) in timezone `Asia/Jakarta`. Open-Meteo serves this forecast for free. The first boot uses **Pekalongan**, **Yogyakarta**, and **Sleman**. You can add cities up to six, and you can remove one as long as one city remains.

- **All saved cities** swaps the city every 6 seconds
- You can lock a single city
- **Classic Card** shows hours at −1, +1, +2, and +3. **Cartoon** uses the Green Glass look
- Units are °C or °F
- **Rain on Cat** draws drops for weather codes 53 to 67, 80 to 82, and 95 to 99
- Before the home Wi-Fi connects, the weather screen shows the sample numbers stored on the board

### Display

The four screens are Cat, Clock, Weather, and Photo.

Defaults are Cat for 20 seconds, Clock for 6, Weather for 6, and Photo off until you add a photo to the slide. You can turn a screen off, drag it to a new place in the order, and set a hold of 3 to 120 seconds. The change between screens can slide or cut.

Petting the cat, opening the Clock tab, or opening the Weather tab pulls that screen forward while you are looking at it.

## Settings in the sketch

| Change | Where |
|--------|--------|
| SSD1306 or SH1106 | `PAKAI_SH1106` in `sketch_dec28a.ino` |
| I2C pins | `SDA_PIN`, `SCL_PIN` |
| OLED address | `OLED_ADDR` |
| Lock one mood for a test | `TES_MOOD` (`-1` for normal, `0` to `6` to lock) |
| Hotspot name, password, mDNS name | `AP_NAMA`, `AP_SANDI`, `NAMA_MDNS` in `jaringan.h` |
| Built-in lines | `UCAPAN` |
| Face shapes | `EKSPRESI` |
| Default cities | `cuacaMulai()` in `cuaca.h` |

If you change a built-in line, update the matching entry in `halaman.h` so the button text matches.

The hotspot password sits in this repo. Change it before you use the board in a public place. A new password needs 8 characters or more.

## API

Routes that change Wi-Fi, the clock, the weather, the photo slide, or the display need the header `X-Meow: 1`. The page on the board sends that header.

| Method | Path | Role |
|--------|------|------|
| GET | `/` | Control page |
| GET | `/font.css` | Page font |
| GET | `/bg.jpg` | Page background |
| GET | `/status` | Mood and photo, for example `{"m":-1,"mood":0,"g":0,"u":"","foto":false}` |
| GET | `/mood?m=2` | Pick a mood (`-1` to `6`) |
| GET | `/tampilan?g=1` | Face: `0` cat, `1` mochi |
| GET | `/ucap?t=hai` | Custom line |
| GET | `/elus?s=1&x=0&y=0` | Touch: `s` is 0 release, 1 touch, or 2 pet. `x` and `y` run from `-1` to `1` |
| POST | `/foto` | Field `d` is 2048 hex characters (128 by 64, 1 bit per pixel). The photo covers the cat |
| GET | `/foto` | Stored photo as hex |
| POST | `/foto/slide` | Put the photo in the Display cycle |
| POST | `/foto/stay` | Cover the cat with the photo |
| POST | `/foto/hapus` | Delete the photo |
| GET | `/wifi` | Standalone Wi-Fi page. The main page already has this tab |
| GET | `/wifi/status` | Hotspot and home Wi-Fi state |
| POST | `/wifi/simpan` | `ssid`, `sandi` |
| POST | `/wifi/ulang` | Reconnect |
| POST | `/wifi/lupa` | Forget the home network |
| GET | `/jam` | Standalone clock page |
| GET | `/jam/status` | Time and clock settings |
| GET | `/jam/lihat` | Show the clock now, then return status |
| POST | `/jam/atur` | `tema`, `mode`, `selang`, `lama`, `dari`, `sampai`, `f24` |
| GET | `/cuaca/status` | Cities, temperature, weather codes, forecast |
| GET | `/cuaca/lihat` | Show weather now. `slot` picks a city while cities rotate |
| POST | `/cuaca/atur` | `kotaMode`, `tema`, `f`, `hujanKucing` |
| POST | `/cuaca/segarkan` | Fetch a fresh forecast |
| POST | `/cuaca/cari` | Add a city by name (`q`) |
| POST | `/cuaca/hapus` | Remove a city (`idx`) |
| GET | `/display/status` | Active screens, order, durations, transition |
| POST | `/display/atur` | `a0` to `a3`, `u0` to `u3`, `d0` to `d3`, `trans` |

## Files

```
sketch_dec28a/
├── sketch_dec28a.ino   # cat, mochi, photo, server
├── halaman.h           # Moods and Photo page
├── font.h              # font CSS
├── bg.h                # page background
├── jaringan.h          # hotspot and home Wi-Fi
├── jam.h               # NTP clock and its schedule
├── cuaca.h             # Open-Meteo, cities, screen cycle, extra tabs
└── animasicuaca.h      # weather drawing on the OLED and on the page

3D MODEL PROJECT MEOW MEOW/
└── keychain shells at 22 mm and 28 mm (STEP, STL, wiring drawings)
```

## If something fails

- Dark screen and no `Meowmochi` network: the sketch stops after the OLED fails to start. Check the wires, `PAKAI_SH1106`, and the I2C address.
- Blank page: stay joined to `Meowmochi` and open `http://192.168.4.1`. Turn off mobile data if the phone keeps leaving that Wi-Fi.
- `mochi.local` fails: put the phone on the same home network as the ESP32, or use the IP address on the WiFi tab.
- Stuck clock or stale weather: join the home Wi-Fi first. The WiFi tab shows Connected and a signal reading after the join works. A home network that cannot reach the internet leaves the clock and weather on their last values.
- Rain is falling in the forecast and the cat stays dry: Rain on Cat draws drops for codes 53 to 67, 80 to 82, and 95 to 99. Codes 51 and 52 leave the cat dry. The Rain on Cat option has to be on.
