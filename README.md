# DIY E-Ink Display — Full Custom Build

Two parts:
1. **`server/`** — a small web app you run on your ZimaOS box. Gives you a webpage
   to upload images from your phone/laptop.
2. **`firmware/`** — code that runs on your Seeed XIAO. Every 15 minutes it wakes
   up, downloads whatever you last uploaded, and shows it on the e-ink screen.

---

## Part 1: Server (on ZimaOS)

### Step 1 — Get the files onto your ZimaOS box
- Easiest: SSH into ZimaOS, then `git clone` this project (or copy the `server/`
  folder over with `scp`, or upload via ZimaOS's file manager).

### Step 2 — Build and run with Docker Compose
SSH into ZimaOS, `cd` into the `server/` folder, then run:

```bash
docker compose up -d --build
```

This builds the image and starts it in the background. It'll keep running even
after reboots (`restart: unless-stopped`).

### Step 3 — Find your ZimaOS box's IP address
```bash
ip addr show | grep inet
```
Look for something like `192.168.1.50`. Write this down — you'll need it in two
places later.

### Step 4 — Open the upload page
From your phone or laptop (on the same WiFi), go to:
```
http://YOUR_ZIMAOS_IP:5000
```
You should see the upload page. Try uploading a photo — you'll see a
black/white/red dithered preview appear.

That's the server done. It now has an endpoint at
`http://YOUR_ZIMAOS_IP:5000/api/image/raw` that always returns whatever was most
recently uploaded, pre-processed into the exact format the display needs.

---

## Part 2: Firmware (on the Seeed XIAO)

### Step 1 — Install tools
- Install [VS Code](https://code.visualstudio.com)
- Install the [PlatformIO extension](https://platformio.org/install/ide?install=vscode)

### Step 2 — Open the firmware project
Open the `firmware/` folder in VS Code (File → Open Folder). PlatformIO should
detect the `platformio.ini` automatically.

### Step 3 — Wire up your hardware
Connect the breakout board to your Seeed XIAO. Note which physical pins you used
for CS, DC, RST, and BUSY.

### Step 4 — Edit the config section at the top of `src/main.cpp`
```cpp
const char* WIFI_SSID     = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* SERVER_URL    = "http://YOUR_ZIMAOS_IP:5000/api/image/raw";

#define PIN_CS   5   // <- change to match your wiring
#define PIN_DC   17
#define PIN_RST  16
#define PIN_BUSY 4
```
Use the same IP address from Part 1, Step 3.

### Step 5 — Flash it
- Plug the XIAO into your computer via USB-C.
- In VS Code, click the PlatformIO checkmark icon (bottom toolbar) to build.
- Click the right-arrow icon (Upload) to flash.
- Open the Serial Monitor (plug icon) to watch it connect to WiFi and fetch the
  image — useful for debugging if something's wrong.

### Step 6 — Test it
Upload a new image on the web page, then either wait 15 minutes or just reset
the XIAO (press its reset button) to force an immediate refresh. The new image
should appear on the display.

---

## How it fits together

```
[Your phone/laptop]
       |  (open browser, upload photo)
       v
[ZimaOS server :5000]  --  dithers image to black/white/red, stores it
       ^
       |  (HTTP GET every 15 min)
       v
[Seeed XIAO + e-ink display]  --  draws it, then deep-sleeps
```

## Troubleshooting

- **Nothing shows on the display**: open the Serial Monitor and check whether
  WiFi connected and whether the HTTP GET returned code 200. If it hung on the
  display itself with a busy timeout, double check your wiring, especially that
  the flex cable is the right way round (metal contacts up).
- **Colors look wrong/inverted**: this can happen with e-ink panels depending on
  manufacturing batch. Try flipping the `invert` behavior in `main.cpp`'s pixel
  mapping (swap what codes 1 and 2 mean).
- **Image takes a long time to update**: this is normal for this panel — it does
  not support partial/fast refresh, so every update is a full 5-10+ second
  refresh cycle.
- **Server unreachable from the device**: make sure both are on the same WiFi
  network, and that nothing on your router blocks device-to-device traffic
  (some "guest" WiFi networks isolate devices from each other on purpose).
