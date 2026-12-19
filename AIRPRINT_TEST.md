# AirPrint test / Проверка AirPrint (experimental)

ESP32-S3 1.3.0 is a **test branch**. No Apple certification, no iPhone or CP2025 hardware testing yet. Existing Android PWG, RAW and LPR remain available. No BLE.

1. Compile sketch with all accompanying headers and the same Arduino core and libraries as 1.2.3. Open ESP32 web portal -> AirPrint / IPP settings (`/airprint`). For CP2025 select HP CP2025 RGB explicitly if Auto does not identify it. Set Duplex Off unless your printer actually supports automatic duplex.
2. Windows: install Python 3, open PowerShell in repository root.
3. Query (does not print): `python tools/airprint_smoke.py 192.168.4.1` (replace IP). Expect image/urf, SRGB24 and color-supported true.
4. Monochrome page: `python tools/airprint_smoke.py 192.168.4.1 --print`
5. Color page: `python tools/airprint_smoke.py 192.168.4.1 --print --color`
6. Repeat with `--dpi 600 --chunked`. Save serial logs (115200), including IPP and AirPrint messages.
7. Optional Bonjour test: `python -m pip install zeroconf`, then `python tools/airprint_smoke.py --discover`. Device and PC must share LAN, no AP client isolation or multicast filtering.

The script sends actual URF, not a Windows printer driver job. It validates protocol and physical output but not Apple's iOS UI. A4 portrait, W8/SRGB24, 300/600dpi, one copy, one job, uniform RGB or mono per document. No native PDF/JPEG, no gzip; IPP advertises compression none. RGB uses PCL 5 color direct-by-pixel with PackBits. CP2025 support must be verified physically; no guarantee it accepts this PCL color mode. If needed, use PostScript in a subsequent revision. Existing mono PCL uses blank-row skipping. Color rows are emitted in full to avoid black padding. Color and duplex are independently selectable. USB completion does not confirm physical paper delivery.
