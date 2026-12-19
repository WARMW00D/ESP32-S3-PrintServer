#pragma once
// Keep HTML/JavaScript outside the Arduino sketch preprocessor.
static const char DASHBOARD_HTML[] = R"HTML(
<!DOCTYPE html>
<html lang="__HTMLLANG__">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1.0">
<title>ESP32 Print Server</title>
<style>
*{margin:0;padding:0;box-sizing:border-box}
body{font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;
     background:#0f172a;color:#e2e8f0;min-height:100vh}
.wrap{max-width:900px;margin:0 auto;padding:20px}
.topbar{display:flex;justify-content:space-between;align-items:flex-start;gap:10px}
h1{font-size:1.35rem;font-weight:600;margin-bottom:4px}
.sub{color:#64748b;font-size:.82rem;margin-bottom:18px}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(280px,1fr));gap:14px}
.card{background:#1e293b;border:1px solid #334155;border-radius:12px;padding:16px 18px}
.card h2{font-size:.78rem;text-transform:uppercase;letter-spacing:.06em;color:#94a3b8;margin-bottom:12px}
.row{display:flex;justify-content:space-between;align-items:center;gap:10px;padding:7px 0;border-bottom:1px solid #293548}
.row:last-child{border-bottom:none}
.k{color:#94a3b8;font-size:.85rem;white-space:nowrap}
.v{font-weight:500;font-size:.85rem;text-align:right;word-break:break-all}
.badge{display:inline-block;padding:2px 10px;border-radius:999px;font-size:.75rem;font-weight:600}
.b-green{background:#064e3b;color:#6ee7b7}
.b-red{background:#7f1d1d;color:#fca5a5}
.b-yellow{background:#713f12;color:#fde68a}
.b-gray{background:#334155;color:#cbd5e1}
.btn{padding:10px 16px;border:none;border-radius:8px;font-size:.9rem;font-weight:600;cursor:pointer;width:100%;margin-top:12px}
.btn-danger{background:#991b1b;color:#fca5a5}.btn-danger:hover{background:#7f1d1d}
.btn-primary{background:#3b82f6;color:#fff}.btn-primary:hover{background:#2563eb}
.btn-lang{background:#991b1b;color:#fff;padding:8px 16px;border:none;border-radius:8px;
          font-size:.85rem;font-weight:600;cursor:pointer;white-space:nowrap}
.btn-lang:hover{background:#7f1d1d}
.raw{margin-top:8px;color:#64748b;font-size:.78rem;line-height:1.5;word-break:break-all;white-space:pre-wrap}
.two{display:grid;grid-template-columns:1fr 1fr;gap:16px}
@media(max-width:620px){.two{grid-template-columns:1fr}.topbar{flex-direction:column}}
ol{margin:0;padding-left:18px;color:#94a3b8;font-size:.82rem;line-height:1.75}
ol b{color:#e2e8f0}
.foot{text-align:center;color:#475569;font-size:.76rem;margin:22px 0 8px}
</style>
</head>
<body>
<div class="wrap">
  <div class="topbar">
    <div>
      <h1>&#x1F5A8; ESP32 Print Server</h1>
      <div class="sub"><span data-i18n="subtitle">-</span> &middot; <span id="ipaddr">-</span></div>
    </div>
    <form method="POST" action="/set-lang">
      <input type="hidden" name="lang" value="__NEXTLANG__">
      <button type="submit" class="btn-lang">__NEXTLANGLABEL__</button>
    </form>
  </div>

  <div class="grid">
    <div class="card">
      <h2 data-i18n="printer">-</h2>
      <div class="row"><span class="k" data-i18n="state">-</span><span id="p-state" class="badge b-gray">—</span></div>
      <div class="row"><span class="k" data-i18n="manufacturer">-</span><span class="v" id="p-mfg">—</span></div>
      <div class="row"><span class="k" data-i18n="model">-</span><span class="v" id="p-mdl">—</span></div>
      <div class="row"><span class="k" data-i18n="serial">-</span><span class="v" id="p-sn">—</span></div>
      <div class="raw" id="p-raw"></div>
    </div>

    <div class="card">
      <h2 data-i18n="usbConn">-</h2>
      <div class="row"><span class="k" data-i18n="state">-</span><span id="u-conn" class="badge b-gray">—</span></div>
      <div class="row"><span class="k" data-i18n="devAddr">-</span><span class="v" id="u-addr">—</span></div>
      <div class="row"><span class="k">Bulk OUT</span><span class="v" id="u-epout">—</span></div>
      <div class="row"><span class="k">Bulk IN</span><span class="v" id="u-epin">—</span></div>
      <div class="row"><span class="k" data-i18n="pktSize">-</span><span class="v" id="u-mps">—</span></div>
    </div>

    <div class="card">
      <h2>WI-FI</h2>
      <div class="row"><span class="k" data-i18n="network">-</span><span class="v" id="w-ssid">—</span></div>
      <div class="row"><span class="k" data-i18n="ipAddr">-</span><span class="v" id="w-ip">—</span></div>
      <div class="row"><span class="k">MAC</span><span class="v" id="w-mac">—</span></div>
      <div class="row"><span class="k" data-i18n="signal">-</span><span class="v" id="w-rssi">—</span></div>
      <form action="/reset-wifi" method="POST" onsubmit="return confirm(T[LANG].confirmReset);">
        <button class="btn btn-danger" type="submit" data-i18n="resetWifi">-</button>
      </form>
    </div>

    <div class="card">
      <h2 data-i18n="system">-</h2>
      <div class="row"><span class="k" data-i18n="uptime">-</span><span class="v" id="s-up">—</span></div>
      <div class="row"><span class="k" data-i18n="freeMem">-</span><span class="v" id="s-heap">—</span></div>
      <form action="/set-portal-pass" method="POST" style="margin-top:14px;padding-top:14px;border-top:1px solid #293548">
        <span class="k" data-i18n="portalPass" style="display:block;margin-bottom:6px">-</span>
        <input type="password" name="portalpass" placeholder="••••••••"
               style="width:100%;padding:9px 11px;background:#0f172a;border:1px solid #475569;
                      border-radius:8px;color:#e2e8f0;font-size:.9rem;box-sizing:border-box">
        <div class="raw" style="margin-top:6px" data-i18n="portalPassHint">-</div>
        <button class="btn btn-primary" type="submit" data-i18n="portalPassBtn">-</button>
      </form>
    </div>
  </div>

  <div class="card" style="margin-top:14px">
    <h2 data-i18n="setupTitle">-</h2>
    <div class="two">
      <div>
        <p class="k" style="margin-bottom:6px">Windows 10 / 11</p>
        <ol data-i18n-html="setupWin"></ol>
      </div>
      <div>
        <p class="k" style="margin-bottom:6px">macOS</p>
        <ol data-i18n-html="setupMac"></ol>
      </div>
    </div>
    <div class="raw" style="margin-top:12px" data-i18n="setupNote">-</div>
  </div>

  <div class="card" style="margin-top:14px">
    <h2>Android / iOS · IPP / AirPrint</h2>
    <p><a href="/airprint">AirPrint / IPP · Settings / Настройки</a></p>
    <ol data-i18n-html="setupAndroid"></ol>
  </div>
  <div class="card" style="margin-top:14px">
    <h2>OLED · SSD1306</h2>
    <div class="row"><span class="k" data-i18n="state">-</span><span class="v" id="o-state">—</span></div>
    <div class="row"><span class="k">I²C</span><span class="v" id="o-addr">—</span></div>
    <button class="btn btn-primary" id="o-test" onclick="testOled()" data-i18n="oledTest">-</button>
    <div class="raw" id="o-result" role="status"></div>
  </div>
  <div class="foot">ESP32 Print Server · 1.3.0</div>
</div>

<script>
var LANG = "__LANG__";
var T = {
  ru: {
    oledTest: 'Тест OLED / включить экран',
    oledStates: {on:'Включён',sleep:'Погашен (защита)',testing:'Тест',not_found:'Нет ответа I²C',init_error:'Ошибка инициализации',disabled:'Отключён в прошивке'},
    oledOk: 'Проверьте вспышку всех пикселей. Затем вернётся IP.',
    oledFail: 'Тест недоступен: ',
    subtitle: 'WiFi \u2192 USB \u043c\u043e\u0441\u0442',
    printer: '\u041f\u0420\u0418\u041d\u0422\u0415\u0420',
    usbConn: '\u041f\u041e\u0414\u041a\u041b\u042e\u0427\u0415\u041d\u0418\u0415 \u041f\u041e USB',
    state: '\u0421\u043e\u0441\u0442\u043e\u044f\u043d\u0438\u0435',
    manufacturer: '\u041f\u0440\u043e\u0438\u0437\u0432\u043e\u0434\u0438\u0442\u0435\u043b\u044c',
    model: '\u041c\u043e\u0434\u0435\u043b\u044c',
    serial: '\u0421\u0435\u0440\u0438\u0439\u043d\u044b\u0439 \u043d\u043e\u043c\u0435\u0440',
    devAddr: '\u0410\u0434\u0440\u0435\u0441 \u0443\u0441\u0442\u0440\u043e\u0439\u0441\u0442\u0432\u0430',
    pktSize: '\u0420\u0430\u0437\u043c\u0435\u0440 \u043f\u0430\u043a\u0435\u0442\u0430',
    network: '\u0421\u0435\u0442\u044c',
    ipAddr: 'IP-\u0430\u0434\u0440\u0435\u0441',
    signal: '\u0421\u0438\u0433\u043d\u0430\u043b',
    system: '\u0421\u0438\u0441\u0442\u0435\u043c\u0430',
    uptime: '\u0412\u0440\u0435\u043c\u044f \u0440\u0430\u0431\u043e\u0442\u044b',
    freeMem: '\u0414\u043e\u0441\u0442\u0443\u043f\u043d\u0430\u044f \u043f\u0430\u043c\u044f\u0442\u044c',
    resetWifi: '\u0421\u0431\u0440\u043e\u0441\u0438\u0442\u044c WiFi-\u043d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438',
    confirmReset: '\u0421\u0431\u0440\u043e\u0441\u0438\u0442\u044c \u0441\u043e\u0445\u0440\u0430\u043d\u0451\u043d\u043d\u044b\u0435 WiFi-\u043d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438 \u0438 \u043f\u0435\u0440\u0435\u0437\u0430\u0433\u0440\u0443\u0437\u0438\u0442\u044c \u043f\u043b\u0430\u0442\u0443?',
    portalPass: '\u041f\u0430\u0440\u043e\u043b\u044c \u043f\u043e\u0440\u0442\u0430\u043b\u0430',
    portalPassHint: '\u041e\u0441\u0442\u0430\u0432\u044c\u0442\u0435 \u043f\u0443\u0441\u0442\u044b\u043c \u0438 \u0441\u043e\u0445\u0440\u0430\u043d\u0438\u0442\u0435, \u0447\u0442\u043e\u0431\u044b \u0441\u043d\u044f\u0442\u044c \u0437\u0430\u0449\u0438\u0442\u0443. \u041f\u043e\u0441\u043b\u0435 \u0443\u0441\u0442\u0430\u043d\u043e\u0432\u043a\u0438 \u0431\u0440\u0430\u0443\u0437\u0435\u0440 \u0441\u043f\u0440\u043e\u0441\u0438\u0442 \u043b\u043e\u0433\u0438\u043d/\u043f\u0430\u0440\u043e\u043b\u044c \u043f\u0440\u0438 \u0441\u043b\u0435\u0434\u0443\u044e\u0449\u0435\u043c \u0437\u0430\u0445\u043e\u0434\u0435 \u043d\u0430 \u043f\u043e\u0440\u0442\u0430\u043b (\u043b\u043e\u0433\u0438\u043d: admin).',
    portalPassBtn: '\u0421\u043e\u0445\u0440\u0430\u043d\u0438\u0442\u044c \u043f\u0430\u0440\u043e\u043b\u044c',
    setupTitle: '\u0414\u043e\u0431\u0430\u0432\u043b\u0435\u043d\u0438\u0435 \u043f\u0440\u0438\u043d\u0442\u0435\u0440\u0430 \u043d\u0430 \u043a\u043e\u043c\u043f\u044c\u044e\u0442\u0435\u0440\u0435',
    setupAndroid: "<li>\u041f\u043e\u0434\u043a\u043b\u044e\u0447\u0438\u0442\u0435 \u0442\u0435\u043b\u0435\u0444\u043e\u043d \u043a \u0442\u043e\u0439 \u0436\u0435 Wi-Fi \u0441\u0435\u0442\u0438 \u0438\u043b\u0438 \u0442\u043e\u0447\u043a\u0435 \u0434\u043e\u0441\u0442\u0443\u043f\u0430 ESP32.</li><li>\u0412 \u043d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0430\u0445 Android \u043d\u0430\u0439\u0434\u0438\u0442\u0435 \u00ab\u041f\u0435\u0447\u0430\u0442\u044c\u00bb \u0438 \u0432\u043a\u043b\u044e\u0447\u0438\u0442\u0435 \u0441\u0442\u0430\u043d\u0434\u0430\u0440\u0442\u043d\u0443\u044e \u0441\u043b\u0443\u0436\u0431\u0443 \u043f\u0435\u0447\u0430\u0442\u0438 \u0438\u043b\u0438 Mopria Print Service.</li><li>\u041e\u0442\u043a\u0440\u043e\u0439\u0442\u0435 \u0434\u043e\u043a\u0443\u043c\u0435\u043d\u0442 \u2192 \u041f\u0435\u0447\u0430\u0442\u044c \u2192 HP LaserJet ESP32 / CP2025 ESP32. \u0415\u0441\u043b\u0438 \u043f\u0440\u0438\u043d\u0442\u0435\u0440 \u043d\u0435 \u043d\u0430\u0439\u0434\u0435\u043d, \u0434\u043e\u0431\u0430\u0432\u044c\u0442\u0435 \u0435\u0433\u043e \u043f\u043e IP: <b><span class=\"ipv\">\u2014</span></b>.</li><li>\u0412\u044b\u0431\u0435\u0440\u0438\u0442\u0435 A4, \u0447\u0451\u0440\u043d\u043e-\u0431\u0435\u043b\u0443\u044e \u043f\u0435\u0447\u0430\u0442\u044c, \u043e\u0434\u0438\u043d \u044d\u043a\u0437\u0435\u043c\u043f\u043b\u044f\u0440 \u0438 \u043e\u0434\u043d\u043e\u0441\u0442\u043e\u0440\u043e\u043d\u043d\u044e\u044e \u043f\u0435\u0447\u0430\u0442\u044c. \u0420\u0430\u0437\u0440\u0435\u0448\u0435\u043d\u0438\u0435 \u0441\u0435\u0440\u0432\u0435\u0440\u0430 \u2014 600 dpi (300 dpi also supported).</li><li>\u042d\u043a\u0441\u043f\u0435\u0440\u0438\u043c\u0435\u043d\u0442\u0430\u043b\u044c\u043d\u0430\u044f \u043f\u043e\u0434\u0434\u0435\u0440\u0436\u043a\u0430 Android: \u0442\u0440\u0435\u0431\u0443\u0435\u0442\u0441\u044f \u043f\u0440\u043e\u0432\u0435\u0440\u043a\u0430 \u043d\u0430 \u0442\u0435\u043b\u0435\u0444\u043e\u043d\u0435. AirPrint: экспериментально, выберите принтер в меню Печать iOS. Bluetooth не поддерживается.</li>",
    setupWin: '<li>\u0421\u043d\u0430\u0447\u0430\u043b\u0430 \u0443\u0441\u0442\u0430\u043d\u043e\u0432\u0438\u0442\u0435 \u043e\u0444\u0438\u0446\u0438\u0430\u043b\u044c\u043d\u044b\u0439 \u0434\u0440\u0430\u0439\u0432\u0435\u0440 <b><span class="pmdl">\u044d\u0442\u043e\u0433\u043e \u043f\u0440\u0438\u043d\u0442\u0435\u0440\u0430</span></b></li><li>\u041f\u0430\u0440\u0430\u043c\u0435\u0442\u0440\u044b \u2192 Bluetooth \u0438 \u0434\u0440\u0443\u0433\u0438\u0435 \u0443\u0441\u0442\u0440\u043e\u0439\u0441\u0442\u0432\u0430 \u2192 \u041f\u0440\u0438\u043d\u0442\u0435\u0440\u044b \u0438 \u0441\u043a\u0430\u043d\u0435\u0440\u044b \u2192 <b>\u0414\u043e\u0431\u0430\u0432\u0438\u0442\u044c \u0443\u0441\u0442\u0440\u043e\u0439\u0441\u0442\u0432\u043e</b></li><li>\u041d\u0430\u0436\u043c\u0438\u0442\u0435 \u00ab<b>\u0414\u043e\u0431\u0430\u0432\u0438\u0442\u044c \u0432\u0440\u0443\u0447\u043d\u0443\u044e</b>\u00bb \u2192 \u00ab<b>\u0414\u043e\u0431\u0430\u0432\u0438\u0442\u044c \u043f\u0440\u0438\u043d\u0442\u0435\u0440 \u043f\u043e TCP/IP-\u0430\u0434\u0440\u0435\u0441\u0443 \u0438\u043b\u0438 \u0438\u043c\u0435\u043d\u0438 \u0443\u0437\u043b\u0430</b>\u00bb</li><li>\u0422\u0438\u043f \u0443\u0441\u0442\u0440\u043e\u0439\u0441\u0442\u0432\u0430 \u2014 <b>TCP/IP-\u0443\u0441\u0442\u0440\u043e\u0439\u0441\u0442\u0432\u043e</b>, \u0438\u043c\u044f \u0443\u0437\u043b\u0430/IP-\u0430\u0434\u0440\u0435\u0441 \u2014 <b><span class="ipv">\u2014</span></b></li><li>\u041f\u0440\u043e\u0442\u043e\u043a\u043e\u043b \u2014 \u043b\u0438\u0431\u043e <b>Raw</b> (\u043d\u043e\u043c\u0435\u0440 \u043f\u043e\u0440\u0442\u0430 <b>9100</b>), \u043b\u0438\u0431\u043e <b>LPR</b> (\u0438\u043c\u044f \u043e\u0447\u0435\u0440\u0435\u0434\u0438 \u2014 \u043b\u044e\u0431\u043e\u0435, \u043f\u043e\u0440\u0442 515)</li><li>\u0415\u0441\u043b\u0438 Windows \u043d\u0435 \u0434\u0430\u0451\u0442 \u0432\u044b\u0431\u0440\u0430\u0442\u044c LPR \u043d\u0430\u043f\u0440\u044f\u043c\u0443\u044e \u2014 \u0434\u043e\u0431\u0430\u0432\u044c\u0442\u0435 \u0447\u0435\u0440\u0435\u0437 \u00ab\u041e\u0441\u043e\u0431\u044b\u0439\u00bb, \u043f\u0440\u043e\u0442\u043e\u043a\u043e\u043b <b>LPR</b></li><li><b>\u0421\u043d\u0438\u043c\u0438\u0442\u0435 \u0433\u0430\u043b\u043e\u0447\u043a\u0443 \u00abSNMP\u00bb</b> \u2014 \u043f\u0440\u0438\u043d\u0442\u0435\u0440 \u0435\u0451 \u043d\u0435 \u043f\u043e\u0434\u0434\u0435\u0440\u0436\u0438\u0432\u0430\u0435\u0442</li><li>\u0412 \u043a\u0430\u0447\u0435\u0441\u0442\u0432\u0435 \u0434\u0440\u0430\u0439\u0432\u0435\u0440\u0430 \u0432\u044b\u0431\u0435\u0440\u0438\u0442\u0435 <b><span class="pmdl">\u044d\u0442\u043e\u0442 \u043f\u0440\u0438\u043d\u0442\u0435\u0440</span></b></li>',
    setupMac: '<li>\u0421\u043d\u0430\u0447\u0430\u043b\u0430 \u0443\u0441\u0442\u0430\u043d\u043e\u0432\u0438\u0442\u0435 \u043e\u0444\u0438\u0446\u0438\u0430\u043b\u044c\u043d\u044b\u0439 \u0434\u0440\u0430\u0439\u0432\u0435\u0440 <span class="pmdl">\u044d\u0442\u043e\u0433\u043e \u043f\u0440\u0438\u043d\u0442\u0435\u0440\u0430</span></li><li>\u0421\u0438\u0441\u0442\u0435\u043c\u043d\u044b\u0435 \u043d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438 \u2192 \u041f\u0440\u0438\u043d\u0442\u0435\u0440\u044b \u0438 \u0441\u043a\u0430\u043d\u0435\u0440\u044b \u2192 <b>\u0414\u043e\u0431\u0430\u0432\u0438\u0442\u044c \u043f\u0440\u0438\u043d\u0442\u0435\u0440</b></li><li>\u0412\u043a\u043b\u0430\u0434\u043a\u0430 <b>IP</b></li><li>\u041f\u0440\u043e\u0442\u043e\u043a\u043e\u043b \u2014 <b>HP Jetdirect - Socket</b> (Raw, 9100) \u043b\u0438\u0431\u043e <b>LPD</b> (LPR, 515)</li><li>\u0410\u0434\u0440\u0435\u0441 \u2014 <b><span class="ipv">\u2014</span></b>; \u0434\u043b\u044f LPD \u0432 \u043f\u043e\u043b\u0435 \u00ab\u041e\u0447\u0435\u0440\u0435\u0434\u044c\u00bb \u0432\u043f\u0438\u0448\u0438\u0442\u0435 \u043b\u044e\u0431\u043e\u0435 \u0438\u043c\u044f</li><li>\u0412\u044b\u0431\u0435\u0440\u0438\u0442\u0435 \u041f\u041e \u2192 \u043d\u0430\u0439\u0434\u0438\u0442\u0435 \u043c\u043e\u0434\u0435\u043b\u044c <span class="pmdl">\u044d\u0442\u043e\u0433\u043e \u043f\u0440\u0438\u043d\u0442\u0435\u0440\u0430</span></li>',
    setupNote: '\u041e\u0431\u0430 \u043f\u0440\u043e\u0442\u043e\u043a\u043e\u043b\u0430 (Raw \u0438 LPR) \u0440\u0430\u0431\u043e\u0442\u0430\u044e\u0442 \u043e\u0434\u043d\u043e\u0432\u0440\u0435\u043c\u0435\u043d\u043d\u043e \u2014 \u0440\u0430\u0437\u043d\u0438\u0446\u044b \u0432 \u043a\u0430\u0447\u0435\u0441\u0442\u0432\u0435 \u043d\u0435\u0442.',
    stReady: '\u0413\u043e\u0442\u043e\u0432', stPrinting: '\u0418\u0434\u0451\u0442 \u043f\u0435\u0447\u0430\u0442\u044c',
    stIssue: '\u0415\u0441\u0442\u044c \u043f\u0440\u043e\u0431\u043b\u0435\u043c\u0430', stDisc: '\u041d\u0435 \u043f\u043e\u0434\u043a\u043b\u044e\u0447\u0451\u043d',
    conn: '\u041f\u043e\u0434\u043a\u043b\u044e\u0447\u0435\u043d\u043e', notConn: '\u041d\u0435 \u043f\u043e\u0434\u043a\u043b\u044e\u0447\u0435\u043d\u043e',
    bytes: '\u0431\u0430\u0439\u0442', dbm: '\u0434\u0411\u043c', kb: '\u041a\u0411',
    h: '\u0447 ', m: '\u043c ', s: '\u0441', defPrinter: '\u044d\u0442\u043e\u0433\u043e \u043f\u0440\u0438\u043d\u0442\u0435\u0440\u0430'
  },
  en: {
    oledTest: 'Test OLED / wake display',
    oledStates: {on:'On',sleep:'Sleeping (protection)',testing:'Testing',not_found:'No I²C response',init_error:'Initialization error',disabled:'Disabled in firmware'},
    oledOk: 'Check the all-pixel flash. The IP will return.',
    oledFail: 'Test unavailable: ',
    subtitle: 'WiFi \u2192 USB bridge',
    printer: 'PRINTER', usbConn: 'USB CONNECTION', state: 'Status',
    manufacturer: 'Manufacturer', model: 'Model', serial: 'Serial number',
    devAddr: 'Device address', pktSize: 'Packet size', network: 'Network',
    ipAddr: 'IP address', signal: 'Signal', system: 'System',
    uptime: 'Uptime', freeMem: 'Free memory', resetWifi: 'Reset WiFi settings',
    confirmReset: 'Reset saved WiFi settings and reboot the board?',
    portalPass: 'Portal password',
    portalPassHint: 'Leave blank and save to remove protection. After setting it, the browser will '
                    + 'ask for a login/password the next time you open the portal (login: admin).',
    portalPassBtn: 'Save password',
    setupTitle: 'Adding the printer on a computer',
    setupAndroid: "<li>Connect the phone to the same Wi-Fi network or the ESP32 access point.</li><li>Search Android settings for Printing and enable the Default Print Service or Mopria Print Service.</li><li>Open a document \u2192 Print \u2192 HP LaserJet ESP32 / CP2025 ESP32. If discovery fails, add the printer by IP: <b><span class=\"ipv\">\u2014</span></b>.</li><li>Choose A4, monochrome, one copy and one-sided printing. Server resolution is 600 dpi (300 dpi also supported).</li><li>Experimental Android support: phone testing required. AirPrint is experimental; connect to the same Wi-Fi and choose the printer in iOS Print. Bluetooth is not supported.</li>",
    setupWin: '<li>First install the official driver for <b><span class="pmdl">this printer</span></b></li><li>Settings &rarr; Bluetooth &amp; devices &rarr; Printers &amp; scanners &rarr; <b>Add device</b></li><li>Click \u201c<b>Add manually</b>\u201d &rarr; \u201c<b>Add a printer using a TCP/IP address or hostname</b>\u201d</li><li>Device type \u2014 <b>TCP/IP Device</b>, hostname/IP \u2014 <b><span class="ipv">\u2014</span></b></li><li>Protocol \u2014 either <b>Raw</b> (port <b>9100</b>) or <b>LPR</b> (any queue name, port 515)</li><li>If Windows won\u2019t let you pick LPR directly \u2014 add it via \u201cSpecial\u201d, protocol <b>LPR</b></li><li><b>Make sure \u201cSNMP Status Enabled\u201d is unchecked</b> \u2014 the printer doesn\u2019t support it</li><li>For the driver, pick the already-installed <b><span class="pmdl">this printer</span></b></li>',
    setupMac: '<li>First install the official driver for <span class="pmdl">this printer</span></li><li>System Settings &rarr; Printers &amp; Scanners &rarr; <b>Add Printer</b></li><li>Switch to the <b>IP</b> tab</li><li>Protocol \u2014 <b>HP Jetdirect - Socket</b> (Raw, 9100) or <b>LPD</b> (LPR, 515)</li><li>Address \u2014 <b><span class="ipv">\u2014</span></b>; for LPD, type any name into the \u201cQueue\u201d field</li><li>Under Use, pick <b>Select Software</b> &rarr; find <span class="pmdl">this printer</span></li>',
    setupNote: 'Both protocols (Raw and LPR) work at the same time on this board \u2014 there is no difference in print quality.',
    stReady: 'Ready', stPrinting: 'Printing', stIssue: 'Issue', stDisc: 'Disconnected',
    conn: 'Connected', notConn: 'Not connected',
    bytes: 'bytes', dbm: 'dBm', kb: 'KB',
    h: 'h ', m: 'm ', s: 's', defPrinter: 'this printer'
  }
};

function $(id){return document.getElementById(id)}
function ups(sec){var h=Math.floor(sec/3600),m=Math.floor((sec%3600)/60),x=sec%60;
  return h+T[LANG].h+m+T[LANG].m+x+T[LANG].s}
function setB(id,cls,txt){var e=$(id);e.className='badge '+cls;e.textContent=txt}

function applyI18n(){
  document.querySelectorAll('[data-i18n]').forEach(function(el){
    var k = el.getAttribute('data-i18n');
    if (T[LANG][k]) el.textContent = T[LANG][k];
  });
  document.querySelectorAll('[data-i18n-html]').forEach(function(el){
    var k = el.getAttribute('data-i18n-html');
    if (T[LANG][k]) el.innerHTML = T[LANG][k];
  });
}

function testOled(){
  $('o-test').disabled=true;
  fetch('/api/oled-test',{method:'POST'}).then(function(r){return r.json()}).then(function(d){
    $('o-result').textContent=d.ok?T[LANG].oledOk:T[LANG].oledFail+(T[LANG].oledStates[d.reason]||d.reason);
  }).catch(function(){ $('o-result').textContent=T[LANG].oledFail+'HTTP'; }).finally(function(){ $('o-test').disabled=false; update(); });
}
function update(){
  fetch('/api/status').then(function(r){return r.json()}).then(function(d){
    $('ipaddr').textContent = d.wifi.ip;
    $('o-state').textContent = T[LANG].oledStates[d.oled.state] || d.oled.state;
    $('o-addr').textContent = d.oled.address || '—';

    var st=d.printer.state;
    if(st==='ready') setB('p-state','b-green',T[LANG].stReady);
    else if(st==='printing') setB('p-state','b-green',T[LANG].stPrinting);
    else if(st==='issue') setB('p-state','b-yellow',T[LANG].stIssue);
    else setB('p-state','b-red',T[LANG].stDisc);

    $('p-mfg').textContent = d.printer.manufacturer || '\u2014';
    $('p-mdl').textContent = d.printer.product || '\u2014';
    $('p-sn').textContent  = d.printer.serial || '\u2014';
    $('p-raw').textContent = d.printer.pjlRaw || '';

    setB('u-conn', d.usb.attached?'b-green':'b-red', d.usb.attached?T[LANG].conn:T[LANG].notConn);
    $('u-addr').textContent = d.usb.attached ? d.usb.address : '\u2014';
    $('u-epout').textContent = d.usb.attached ? d.usb.epOut : '\u2014';
    $('u-epin').textContent  = d.usb.attached ? d.usb.epIn  : '\u2014';
    $('u-mps').textContent   = d.usb.attached ? (d.usb.mps+' '+T[LANG].bytes) : '\u2014';

    $('w-ssid').textContent = d.wifi.ssid || '\u2014';
    $('w-ip').textContent = d.wifi.ip;
    $('w-mac').textContent = d.wifi.mac;
    $('w-rssi').textContent = d.wifi.rssi + ' ' + T[LANG].dbm;

    $('s-up').textContent = ups(d.system.uptime);
    $('s-heap').textContent = (d.system.freeHeap/1024).toFixed(0)+' '+T[LANG].kb;

    var mdlName = d.printer.product || T[LANG].defPrinter;
    var pm = document.querySelectorAll('.pmdl');
    for (var i = 0; i < pm.length; i++) pm[i].textContent = mdlName;
    var ipv = document.querySelectorAll('.ipv');
    for (var i2 = 0; i2 < ipv.length; i2++) ipv[i2].textContent = d.wifi.ip;
  }).catch(function(e){ console.error(e) });
}
applyI18n();
update();
setInterval(update, 2000);
</script>
</body>
</html>
)HTML";
