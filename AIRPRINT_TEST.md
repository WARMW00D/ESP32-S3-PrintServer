# AirPrint — test / Проверка с ПК

No BLE. No native PDF interpreter in ESP32. Apple iOS/macOS compatibility is not certified or tested yet. S3 1.3.0 was verified by WARMW00D on a physical USB HP Color LaserJet CP2025: Bonjour discovery, monochrome and RGB URF at 600 dpi, fixed HTTP length and chunked transfer. Later C6 builds were tested on the physical CP2025: color URF, adaptive PCL mode 3, quiet USB status, fast bus 2 and Windows Microsoft IPP Class Driver with PWG Raster. Exact released sources are host-tested; target rebuild and Apple clients remain unverified.

Open the dashboard → AirPrint / IPP settings (`/airprint`). For CP2025 choose HP CP2025 RGB if auto does not recognize it. Select Duplex Off unless hardware actually supports automatic duplex.

Windows PowerShell, from the sketch folder; replace IP with actual device IP:

```powershell
python tools/airprint_smoke.py 192.168.246.37
python tools/airprint_smoke.py 192.168.246.37 --print --dpi 600
python tools/airprint_smoke.py 192.168.246.37 --print --color --dpi 600 --chunked
python -m pip install zeroconf
python tools/airprint_smoke.py --discover
```

Actual multipage PDF (rendered ON THE PC into URF; A4 portrait fit inside 6.35 mm printable margins; no firmware PDF parser):

```powershell
python -m pip install pymupdf
python tools/airprint_pdf.py 192.168.246.37 "D:\Documents\test.pdf" --color --dpi 300
python tools/airprint_pdf.py 192.168.246.37 "D:\Documents\test.pdf" --color --dpi 600
```

Omit --color for mono. Defaults to chunked HTTP; add --content-length for fixed length. Offline conversion without printing: `python tools/airprint_pdf.py - document.pdf --color --output test.urf`. URF is generated in a temporary file before submitting, one rendered PDF page at a time; current firmware body limit is 128 MiB compressed. USB completion does not confirm physical paper delivery.

C6: Arduino ESP32 core 3.3.10/3.3.12 as applicable, ESP32C6 Dev Module, 4 MB flash, No OTA (2 MB APP). Check build size and free heap on dashboard, test RAW/LPR, Android PWG, mono/color URF at 300 and 600 dpi. S3: previous board options and USB host compatible Arduino core. No verified firmware binary for either new version.

Scope: A4 portrait, 300/600 dpi, W8/SRGB24, one copy, one job, supported printer duplex only. Gzip and PDF/JPEG direct input not implemented; no Apple certification. Use trusted LAN.

## Quiet USB status / Тихая проверка состояния

Default polling is now the USB Printer Class EP0 `GET_PORT_STATUS` request every 5 s, not PJL bulk data. A normal ready reply is `0x18` (selected + no error); `0x38` indicates paper empty. A missing reply means status unknown, but an attached printer can still accept data; no automatic PJL fallback, including model query. This standard reports only coarse status, not true physical printing/toner. Devices may return a benign status even when they cannot detect these bits. From AirPrint/IPP settings, the button **PJL status / Опросить PJL** sends a one-time bulk request, which may wake the printer. For unknown models use the manual CP2025 RGB profile. Test by leaving the device idle and observing the printer LED/display, then remove paper and check the dashboard (some printers do not report paper empty until a job). Try one URF job again. Quiet USB status was confirmed by WARMW00D on S3 and C6 test builds.

## Adaptive color raster compression (experimental)

Color rows use PCL 5 Mode 2 (PackBits) or Mode 3 (delta from preceding row), choosing the smaller transfer and accounting for mode switching. The first row of each page is Mode 2. Mono rendering is unchanged. Set `MOBILE_PRINT_COLOR_DELTA=0` in build flags (or change its default in PwgRaster.h) to restore Mode 2-only color. Mode 3 adds about 15 KiB of static row storage. Validate color fidelity, multipage jobs, and available heap on the target.
 
Host test on a one-page color flower PDF (A4, 600 dpi, URF 3,403,874 bytes): old PCL 23,753,799 bytes; adaptive PCL 3,225,736 bytes. Independent PCL decoding matched all 6,716 cropped RGB rows byte-for-byte. C6 physical Mode 3 color output was confirmed equal to the old test page. Serial prints raster input/output sizes and row counts at completion. C6 production defaults to CH375_FAST_BUS=2; interim profiles require PRINTSERVER_DEBUG=1.

## 0.2.3 / 1.3.4 Windows discovery and streaming (experimental)

USB IEEE 1284 identity is cached once on attachment; check Serial and AirPrint settings for the exact ID. SNMP v1/v2c public read-only GET/GETNEXT on the station LAN port 161 implements a PPM/Printer MIB subset, no SET or live printer queries. Try detecting a Standard TCP/IP printer (RAW 9100, SNMP public), then verify the driver Windows selects. Does not install a driver package, guarantee Windows Update availability, or implement WSD. IPP device-id advertises only the raster command set. For independent validation:
`snmpget -v1 -c public ESP_IP 1.3.6.1.4.1.2699.1.2.1.2.1.1.3.1`
 
IPP reads an accepted document into a 4096-byte shared buffer and logs actual socket-read count/time and raster drain time (includes USB). Identical color rows skip PackBits; existing Mode 3 unchanged. C6 `CH375_FAST_BUS=2` is the tested default; use 1 or 0 for compatibility if errors occur. Validate USB detection, RAW, color and monochrome IPP, and status before testing mode 2. Windows driver selection and target builds/hardware of this version are not yet verified.

## Dynamic printer name and extended RAW discovery

The IPP DNS-SD instance uses the actual IEEE1284 MDL/MODEL field, with USB product and hostname as fallbacks. The hostname and web portal remain unchanged. The IPP printer-make-and-model attribute continues to use the actual USB printer. Existing Windows queues may retain their cached name; rediscover to check.

SNMP now also supports v2c GETBULK, system identity/uptime and RAW channel identity. The real printer IEEE1284 ID is returned via PPM. The generic agent does not claim an HP JetDirect sysObjectID. Serial logs SNMP listener status; enable PRINTSERVER_DEBUG=1 for query OIDs, matches/misses and reply length. This is diagnostic work toward native driver auto-selection, not a guarantee of matching Windows drivers.

For testing choose Add printer by TCP/IP address → TCP/IP Device, query printer automatically, with no IPP queue changes. Capture SNMP exchanges if it still selects Generic Network Card. IPP and RAW protocols are unchanged.

## Production log and Windows

Both repositories include the same [English color test PDF](test.pdf) (Vultilion, CC BY 2.0, cropped; source and license in README). Automatic installation of Microsoft IPP Class Driver is verified on C6. If RAW detects Generic Network Card, manually select the HP CP202X PS driver for RAW 9100; automatic OEM selection remains unconfirmed. Enable PRINTSERVER_DEBUG=1 for detailed protocol troubleshooting.

## Windows PPM discovery retest

In the captured TCP/IP installation, Windows queried ppmPrinterNumberOfPorts and stopped before the IEEE1284 ID. Its ASN.1 type is now Gauge32 (0x42) as specified by PWG 5107.1. The S3 1.3.6 follow-up capture confirmed that Windows received all 36 SNMP responses, including the port count, RAW 9100, real IEEE1284 ID, and ready status; automatic OEM selection still did not occur. A future reference capture of a real network printer can clarify how Windows selects its driver. Do not replace the driver of the working IPP queue with HP CP202X PS. Android printing works via default service and HP plugin; the HP plugin information view needs a separate capture.
