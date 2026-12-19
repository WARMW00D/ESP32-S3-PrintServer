# ESP32-S3-PrintServer

> **Quiet diagnostics:** USB GET_PORT_STATUS instead of background PJL. Manual PJL available in AirPrint/IPP settings. [Test instructions](AIRPRINT_TEST.md).


> **AirPrint / IPP**: URF and PWG Raster, CP2025 RGB/mono, PCL Mode 2/3, IEEE1284 identity and USB GET_PORT_STATUS. S3 1.3.2 was physically tested with CP2025; the shared later implementation was tested on C6 including Windows IPP. S3 1.3.6 USB identity and Windows TCP/IP discovery were verified in a live capture; full release regression testing and Apple client verification remain pending. [Test instructions](AIRPRINT_TEST.md).

**Version 1.3.6**

[Русская версия](README_ru.md)

Turn a plain USB printer into a WiFi network printer using an ESP32-S3 as a
USB Host bridge — no Raspberry Pi, no dedicated PC required.

The ESP32-S3's native USB-OTG peripheral acts as a **USB Host**, talks
directly to the printer over its USB Printer Class interface, and exposes it
on your local network as a standard **Raw/JetDirect (port 9100)** and
**LPR/LPD (port 515)** printer — the same protocols real network printers
and print servers use. Any computer on the network (Windows, macOS, Linux)
can add it as a normal TCP/IP printer, install the manufacturer's driver,
and print to it wirelessly.

Built and tested against, for example, an **HP LaserJet P2015**, but should
work with any printer exposing a standard bidirectional USB Printer Class
(07/01) interface.

![Portal](Portal.png)

*Portal preview reconstructed from the firmware UI with example device data.*

## Apple AirPrint (iPhone, iPad and Mac)

The ESP32 exposes a driverless IPP print endpoint with Bonjour (mDNS) discovery and the AirPrint URF raster format. It advertises `_ipp._tcp` with the `_universal` subtype when AirPrint is enabled. The USB printer does not need its own Wi-Fi or AirPrint implementation.

**Setup**

1. Connect the USB printer to the print server and connect the Apple device to the same Wi-Fi/LAN.
2. Open the print server web portal → **AirPrint / IPP** (`http://BOARD_IP/airprint`).
3. Enable **AirPrint (URF / Bonjour)**. Leave the printer profile on **Auto**, or choose **HP CP2025 RGB** for tested color printing. Select duplex only if the physical printer supports it, then click **Save**.
4. On iPhone/iPad, open a document or photo, choose **Share → Print → Printer**, then select the detected printer model. On macOS, use **System Settings → Printers & Scanners → Add Printer** and select AirPrint if offered. No printer-specific driver is required for the AirPrint path.

The endpoint is `ipp://BOARD_IP:631/ipp/print`. Supported formats are `image/urf` (when AirPrint is enabled) and `image/pwg-raster`. The client renders the document; the ESP32 converts raster rows to PCL 5. The connected printer must support the PCL 5 commands used by the selected profile; support is not limited to HP, but compatibility with other models is unverified. A4, 300/600 dpi, black-and-white and CP2025 RGB color are supported within the configured profile. No native PDF/JPEG interpreter, Apple certification, or universal printer compatibility is claimed.

**Verification without an iPhone:** from the sketch directory, substitute the board IP:

```powershell
python -m pip install zeroconf pymupdf
python tools/airprint_smoke.py --discover
python tools/airprint_smoke.py 192.168.1.100
python tools/airprint_pdf.py 192.168.1.100 test.pdf --color --dpi 600
```

The URF protocol, Bonjour discovery, monochrome/color output and streaming were tested using PC scripts and a physical CP2025 on earlier test builds. Apple iOS/iPadOS/macOS printing itself has **not yet been verified on Apple hardware**. See [AIRPRINT_TEST.md](AIRPRINT_TEST.md) for troubleshooting and detailed limitations.

## Android printing (IPP)

The new endpoint `ipp://BOARD_IP:631/ipp/print` accepts **PWG Raster** and
converts scanlines into PCL 5 for **HP LaserJet P2015 and Color LaserJet CP2025**. It advertises
`_ipp._tcp` via mDNS. Printing via Android Default Print Service and HP Print Service Plugin
has been verified; no Mopria or IPP Everywhere certification is claimed.

Current scope: **A4 portrait, 300/600 dpi (600 default), monochrome or CP2025 RGB, simplex or HP P2015d duplex, one copy, one active job**,
including multi-page documents. Supported PWG types are `black_1`,
`sgray_1`, `sgray_8` and `srgb_8` (color profile), with ordered dithering for gray and 6.35 mm margins.

### New in 1.2.3 — Wi-Fi client power saving

Wi-Fi modem sleep is enabled with `WiFi.setSleep(true)` when the device enters station/client mode. The standalone configuration access point is not changed.

### New in 1.2.2 — OLED diagnostics (test)

The SSD1306 is probed at 0x3C and 0x3D before initialization. The status dashboard shows the I²C response, address and display state. Test OLED flashes all pixels for approximately 500 ms, then restores the IP and restarts the 30-minute burn-in protection timer. A missing display can be retried using the button. I²C ACK does not prove pixel operation; verify visually. Hardware and firmware build not yet verified.

### New in 1.2.1 — USB and LPR reliability (test)

RAW retains write failures in the final job log even if the USB queue drains successfully. LPR validates framed file lengths and zero terminators, rejects failed transfers with a nonzero ACK, and waits for USB completion before acknowledging a data file. The legacy Windows streaming fallback remains available without a final success ACK. The existing USB queue and IPP compression are unchanged. Physical printing is not confirmed by an ACK. This test revision has not been built or hardware-tested.

### New in 1.2.0 — HP raster compression

IPP converts PWG Raster to PCL 5 using lossless raster compression mode 2
(TIFF PackBits), trims trailing white bytes and skips blank rows using Raster
Y Offset. PCL output is buffered in 1 KiB blocks, and raster processing is
batched to reduce overhead. This reduces USB traffic, especially on text pages.
RAW 9100 and LPR 515 remain unchanged: driver-generated data passes through
without recompression. The new compression code has not yet been validated
on physical hardware.

Connect the phone to the same Wi-Fi network or the ESP32 access point,
enable Android Default Print Service or Mopria, and select the detected USB printer model.
Add the board's IP manually if discovery fails. Start with
[test.pdf](test.pdf); see [LOCAL_TEST_en.md](LOCAL_TEST_en.md).

IPP owns USB while a job is active, preventing RAW/LPR/PJL interleaving.
IPP status/cancel sockets are serviced between bounded raster-processing batches. Existing RAW/LPR
handlers still block the main loop during their jobs; buffered USB
writes and the final flush can wait for the printer.

**AirPrint is supported (not Apple-certified); Bluetooth and native PDF/JPEG are not implemented.** The Android print service must rasterize PDFs. Cancellation
cannot retract pages already sent or printed. A completed IPP job means the
USB transfer succeeded, not that physical paper output was confirmed.
The portal password does not protect port 631.

## Windows printing — automatic IPP or manufacturer driver

**Driverless IPP (for compatible PCL 5 printers)**

1. Connect the USB printer and the PC to the same trusted LAN.
2. In Windows Settings → Printers & scanners → Add device, select the USB printer's detected model (e.g. HP Color LaserJet CP2025). The mDNS hostname of the bridge is unchanged.
3. Windows may take some time to install **Microsoft IPP Class Driver**. The printer properties may show that driver as the model; this is normal. Color, A4 and 300/600 dpi come from IPP capabilities.
4. Print the bundled [test.pdf](test.pdf). The firmware converts PWG Raster / URF to PCL 5; no printer-specific driver is required for this mode. The printer must support the PCL 5 commands used by the selected profile (PCL 5e for monochrome or compatible PCL 5c color). This is not restricted to HP, but other models and emulations need individual testing. PCL XL-only, PostScript-only and host-based printers are not supported by this raster converter.

**Manufacturer's printer driver (optional, RAW port 9100)**

Windows may identify a Standard TCP/IP port as **Generic Network Card**, even though the bridge exposes the real USB IEEE 1284 model via SNMP. Select the driver matching your printer manually:

1. Add a printer manually using its TCP/IP address → TCP/IP Device; use the bridge IP.
2. Select Standard TCP/IP Port, protocol **RAW**, port **9100**. Generic Network Card is acceptable.
3. Choose the **manufacturer and exact printer model** (or a compatible driver recommended by the manufacturer). If the driver is missing, install a compatible signed driver from Windows Update or the printer manufacturer's website. Select a printer language supported by the actual device.
4. For an existing RAW queue, change the driver in Printer properties → Advanced → Driver. Verify that the port remains RAW 9100.
5. The manufacturer's driver generates printer-ready data in the language supported by the printer, and the bridge forwards those bytes unchanged. Do **not** replace the Microsoft IPP Class Driver on an existing IPP queue with a conventional manufacturer driver; create a separate RAW 9100 queue instead. SNMP community is `public` (read-only); if Windows incorrectly reports offline, disable SNMP status monitoring in the port settings.

Automatic OEM-driver selection is not guaranteed. The Microsoft IPP driver installation and PWG Raster printing were verified on C6; the HP CP202X PS driver was selectable manually as a test example (successful printing through that standalone RAW queue has not been confirmed). Replacing the driver on an IPP queue with HP CP202X PS was tested and failed; use a separate RAW 9100 queue instead. Android Default Print Service and HP print plugin printing were verified; HP plugin printer-info retrieval still fails. The PPM port-count type has been corrected: a Windows TCP/IP capture on S3 1.3.6 confirmed successful discovery of RAW 9100, the actual IEEE 1284 Device ID and ready status. OEM auto-selection still did not occur; the driver can be selected manually. A future comparison with a real network printer may clarify driver matching.

### Test PDF and debug option

[Test PDF (English)](test.pdf) is a one-page A4 color calibration sheet. Photograph: **Vultilion**, [source](https://www.flickr.com/photos/vultilion/6056698931/), [CC BY 2.0](https://creativecommons.org/licenses/by/2.0/), cropped. The image is also distributed as `flower.jpg` in scikit-learn's sample dataset.

`PRINTSERVER_DEBUG` defaults to `0` in the sketch. Set it to `1` for verbose IPP status requests, SNMP OID traces, SSDP traffic and detailed timing/profile output. Startup, errors and job summaries remain visible by default. See [AIRPRINT_TEST.md](AIRPRINT_TEST.md).

## Features

- **USB Host bridge** — ESP32-S3's native USB-OTG port drives the printer
  directly; no PC/Pi needed once flashed.
- **Two network print protocols** — Raw/AppSocket on port 9100 and LPR/LPD
  on port 515, both running simultaneously.
- **Real printer identification** — reads the actual USB string descriptors
  (manufacturer/product/serial) reported by the device during enumeration,
  no guessing from VID/PID tables.
- **USB status monitoring / manual PJL** — polls USB Printer Class GET_PORT_STATUS without sending print data; detailed PJL is manual only.
- **Web dashboard** — a small dark-themed control panel served by the board
  itself: printer state, USB connection details, WiFi info, free memory,
  and step-by-step printer-setup instructions for Windows and macOS with
  the live IP/model substituted in automatically.
- **WiFi setup with network scanning** — the setup page can scan for nearby
  networks and list them (with signal strength and lock icon for secured
  ones) instead of requiring the SSID to be typed by hand; manual entry is
  still available for hidden networks.
- **WPA2-Enterprise (802.1X) support** — in addition to regular WPA2-PSK
  (or open) networks, the setup page can also join PEAP/TTLS+MSCHAPv2
  WPA2-Enterprise networks (e.g. `eduroam` or a corporate WiFi with a
  RADIUS server), using an Identity/Username/Password prompt instead of
  a plain network password.
- **Bilingual UI (RU/EN)** — a single button toggles the whole portal
  between Russian and English; the choice is saved to flash (NVS) and
  survives reboots.
- **Optional portal password** — the whole web interface (dashboard, setup
  page, and every API route) can be protected with an HTTP Basic Auth
  password (login `admin`), settable from either the setup page or the
  dashboard. Left blank, the portal stays open — this is opt-in, not
  required.
- **Optional 0.91" I2C OLED status display** — shows a boot splash and then
  the board's current IP address (home-network IP once connected, or the
  access point's `192.168.4.1` while it isn't), auto-sized to make the best
  use of the small screen via `Adafruit_GFX`'s own text-measurement API.
  Fully optional and gated behind a single `#define` — leave it disabled
  and neither the extra libraries nor the wiring are needed at all.
- **Reliable large-job transfer** — print data is sent through the USB
  Host library's asynchronous write queue with a generous, configurable
  timeout, rather than a single fixed-length blocking write. This avoids
  silently corrupting large jobs (e.g. image-heavy PCL XL jobs) when the
  printer briefly stalls to process data internally — a failure is now
  reported honestly instead of being retried in a way that could duplicate
  bytes on the wire.
- **mDNS + SSDP/UPnP discovery** — the board announces itself on the
  network so it shows up automatically where supported.
- **WiFi setup portal with a real fallback** — on first boot (or after a
  settings reset) the board starts its own access point with a captive
  setup page; no hard-coded credentials in the source. **Printing works
  immediately through this access point too** (`192.168.4.1`), even before
  — or entirely without — configuring a home network, and it keeps working
  as a fallback any time the configured network becomes unreachable.

## Hardware

- An ESP32-S3 board with a native USB-OTG port (tested on an N16R8 module:
  16 MB flash / 8 MB PSRAM).
- A USB Host cable connecting the board's OTG port to the printer's USB-B
  port. **Note:** most ESP32-S3 dev boards have *two* USB-C connectors —
  only one of them is wired to the native USB-OTG peripheral and can act
  as a host; the other is a UART-to-USB bridge used for flashing and is
  not usable for this purpose.
- **Solder jumpers.** Many ESP32-S3 boards ship with two solder-bridge
  pads on the PCB that need to be bridged (shorted) with a blob of solder
  before USB Host mode works at all:
  - the **OTG** jumper — enables the native USB-OTG port for Host mode;
    without it the port stays in device-only mode and no printer will
    ever be detected;
  - the **RGB** jumper — powers the onboard addressable RGB LED, used
    here for at-a-glance status (not required for printing itself, but
    worth bridging if you want the status LED to work).

  Check your specific board's silkscreen/schematic for the exact pad
  labels and location — naming varies slightly between vendors.
- **Optional: a 0.91" I2C OLED display** (SSD1306, 128×32) if you want the
  IP address shown on a screen rather than only checked via the web
  dashboard. Four wires (VCC/GND/SDA/SCL) to any free GPIO pins that don't
  conflict with the ones already used by the reset button and the RGB LED.

![Device-1](ESP32-S3-PrintServer-device-1.png)
![Device-2](ESP32-S3-PrintServer-device-2.png)

## Known-good / known-tricky printers

Any printer with a genuine PCL, PostScript, or similar printer-side
language and a standard USB Printer Class interface should work well,
since the print job is just a pre-rendered byte stream relayed as-is.

Cheap **"GDI" / host-based printers** (e.g. many Canon printers using the
proprietary CAPT protocol) generate the raster data on the PC and often
rely on a tight, low-latency, bidirectional exchange with the printer
during printing. Bridging that reliably over WiFi is a fundamentally
different — and harder — problem than relaying a finished PCL/PostScript
stream, and hasn't been tested here. Your mileage may vary.

## Arduino IDE setup

Board package: **esp32 by Espressif Systems**.

> **Important — core version.** Arduino-ESP32 core **3.3.11** (based on
> ESP-IDF 5.5.5) has a confirmed regression that breaks the native USB Host
> driver on the ESP32-S3 (`HUB: Root port reset failed`, no device ever
> enumerates — see
> [espressif/arduino-esp32#12783](https://github.com/espressif/arduino-esp32/issues/12783)).
> Use **3.3.10** (or whichever version fixes this upstream) via Boards
> Manager until that regression is resolved.

Board settings used during development:

| Setting | Value |
|---|---|
| Board | ESP32S3 Dev Module |
| USB CDC On Boot | Disabled |
| USB Mode | USB-OTG (TinyUSB) |
| Upload Mode | UART0 / Hardware CDC |
| Flash Size | 16MB |
| Partition Scheme | 16M Flash (3MB APP / 9.9MB FATFS) |
| PSRAM | OPI PSRAM |

## Libraries

- [EspUsbHost](https://github.com/tanakamasayuki/EspUsbHost) — Arduino
  wrapper around ESP-IDF's native `usb_host.h` USB Host stack.
- Standard ESP32 Arduino core libraries: `WiFi`, `WiFiUdp`, `ESPmDNS`,
  `Preferences`, `WebServer`.
- Only if the optional OLED display is enabled (`ENABLE_OLED_DISPLAY 1`):
  `Adafruit_SSD1306` and `Adafruit_GFX` (both installable via the Arduino
  Library Manager). With the display disabled, neither is required.

## Quick start

1. Install the board settings above in Arduino IDE, including the core
   version note.
2. Flash the sketch.
3. On first boot the board starts an access point called
   `PrintServer-Setup` (password `12345678`). **You can print right away
   through this access point** — connect a computer to it and add a
   network printer pointing at `192.168.4.1` (Raw port 9100 or LPR port
   515), no home WiFi required. This also works any time the board can't
   reach your configured network, so it always falls back to a usable
   printer instead of going silent.
4. To also make it reachable on your regular home network, open
   `http://192.168.4.1` while connected to that access point, either scan
   for and pick your network or type its SSID manually, and enter its
   password (or Identity/Username/Password for a WPA2-Enterprise network).
   You can optionally set a portal password on the very same page.
5. Once connected to your home network, open the board's IP address in a
   browser for the live dashboard, or visit
   `http://ESP32-PrintServer.local` if your OS supports mDNS.
6. On your computer, add a new network printer pointing at whichever
   address applies (the board's home-network IP once configured, or
   `192.168.4.1` while it's still just running its own access point) —
   either **Raw/AppSocket on port 9100** or **LPR on port 515** — and
   install the printer's normal driver. Step-by-step instructions for both
   Windows and macOS are shown right on the dashboard, with your printer's
   actual model name and the board's current IP filled in automatically.

## Acknowledgements

This project was built collaboratively with **[Claude](https://claude.com)**
(Anthropic) — from the initial hardware bring-up and USB protocol
debugging, through diagnosing a genuinely nasty upstream Arduino-ESP32
core regression, to the web dashboard, bilingual UI, WPA2-Enterprise
support, and the optional OLED status display. 🤖

## Project participation

The IPP/PWG Raster to PCL 5 implementation, 600 dpi and duplex support, diagnostics, host tests and documentation were developed with **[OpenAI ChatGPT / Codex](https://openai.com/chatgpt/)**. WARMW00D provided ESP32-S3 and HP LaserJet P2015d hardware validation and feedback.

## License

MIT 
