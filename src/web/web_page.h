#ifndef WEB_PAGE_H
#define WEB_PAGE_H

// Viewer page for the web preview (served at "/").
// Kept in a .h file on purpose: tools/gen_jp_font.py only scans *.cpp files,
// so the Japanese text here does not get added to the LED font.

static const char WEB_PAGE[] = R"HTML(<!DOCTYPE html>
<html lang="ja">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#0b0d12">
<title>window-led</title>
<style>
  :root {
    --bg: #0b0d12; --panel: #151922; --line: #252b38;
    --text: #e8eaf0; --sub: #9aa3b5; --accent: #ffb347; --warn: #ff5d5d; --ok: #5fd38d;
  }
  * { box-sizing: border-box; }
  body {
    margin: 0; background: var(--bg); color: var(--text);
    font-family: -apple-system, BlinkMacSystemFont, "Hiragino Sans", "Noto Sans JP", sans-serif;
    display: flex; justify-content: center;
  }
  main { width: 100%; max-width: 460px; padding: 16px 16px 32px; }
  header { display: flex; align-items: center; justify-content: space-between; margin-bottom: 12px; }
  h1 { font-size: 17px; margin: 0; font-weight: 600; }
  .chip { font-size: 12px; padding: 3px 10px; border-radius: 99px; background: var(--panel); color: var(--sub); }
  .chip.live { color: var(--ok); }
  .chip.off { color: var(--warn); }
  .board {
    position: relative; width: 100%; aspect-ratio: 1; border-radius: 14px;
    background: #050608; border: 1px solid var(--line); overflow: hidden;
  }
  canvas { width: 100%; height: 100%; display: block; }
  .offline {
    position: absolute; inset: 0; display: none; align-items: center; justify-content: center;
    text-align: center; padding: 24px; background: rgba(5, 6, 8, .82); color: var(--sub); line-height: 1.7;
  }
  .offline b { color: var(--text); display: block; font-size: 16px; margin-bottom: 4px; }
  .scene { margin: 14px 0 2px; font-size: 22px; font-weight: 700; }
  .meta { color: var(--sub); font-size: 13px; }
  .cards { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin: 14px 0; }
  .card { background: var(--panel); border-radius: 12px; padding: 10px 12px; }
  .card .k { font-size: 11px; color: var(--sub); }
  .card .v { font-size: 15px; margin-top: 2px; }
  .freeze1 { color: var(--accent); }
  .freeze2 { color: var(--warn); font-weight: 700; }
  h2 { font-size: 13px; color: var(--sub); font-weight: 600; margin: 18px 0 8px; }
  .modes { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; }
  button {
    font: inherit; font-size: 13px; color: var(--text); background: var(--panel);
    border: 1px solid var(--line); border-radius: 10px; padding: 10px 4px; cursor: pointer;
  }
  button.active { border-color: var(--accent); color: var(--accent); }
  button.normal { grid-column: 1 / -1; }
  .note { font-size: 12px; color: var(--sub); margin-top: 8px; line-height: 1.6; }
  .banner {
    display: none; margin-top: 10px; padding: 8px 12px; border-radius: 10px;
    background: #2a2111; color: var(--accent); font-size: 13px;
  }

  /* Wide screens (PC): LED on the left, information on the right, no scrolling */
  @media (min-width: 820px) and (min-height: 480px) {
    body { height: 100vh; overflow: hidden; align-items: center; }
    main {
      max-width: none; width: auto; height: 100vh; padding: 20px;
      display: grid; gap: 0 28px; align-content: center;
      grid-template-columns: auto 360px;
      grid-template-rows: auto 1fr;
      grid-template-areas: "board header" "board info";
    }
    header { grid-area: header; }
    .board {
      grid-area: board;
      width: min(calc(100vh - 40px), calc(100vw - 428px));
      align-self: center;
    }
    .info { grid-area: info; overflow: auto; }
    .scene { margin-top: 4px; }
  }
</style>
</head>
<body>
<main>
  <header>
    <h1>LED プレビュー</h1>
    <span id="chip" class="chip">接続中…</span>
  </header>

  <div class="board">
    <canvas id="led"></canvas>
    <div id="offline" class="offline">
      <div><b>表示器に接続できません</b><span id="offlineMsg">昼間はスリープしています。</span></div>
    </div>
  </div>

  <section class="info">
  <div id="scene" class="scene">-</div>
  <div id="meta" class="meta">-</div>
  <div id="banner" class="banner"></div>

  <div class="cards">
    <div class="card"><div class="k">いまの天気</div><div id="weather" class="v">-</div></div>
    <div class="card"><div class="k">朝までの最低気温</div><div id="minTemp" class="v">-</div></div>
    <div class="card"><div class="k">表示する時間</div><div id="hours" class="v">-</div></div>
    <div class="card"><div class="k">テーマ</div><div id="theme" class="v">-</div></div>
  </div>

  <h2>プレビュー（窓側の表示も切り替わります）</h2>
  <div class="modes" id="modes">
    <button data-mode="1">冬</button>
    <button data-mode="2">大みそか</button>
    <button data-mode="3">カウントダウン</button>
    <button data-mode="4">新年の花火</button>
    <button data-mode="5">正月</button>
    <button data-mode="6">年越しを通しで</button>
    <button data-mode="7">クリスマス</button>
    <button data-mode="8">天気</button>
    <button data-mode="0" class="normal">通常の表示に戻す</button>
  </div>
  <p class="note" id="wifi"></p>
  <p class="note">プレビューは10分たつと自動で通常の表示に戻ります。「年越しを通しで」は 12/31 23:58:50 から、カウントダウン → 0時の花火 → 初日の出 の順に流れます。</p>
  </section>
</main>

<script>
const SCENES = {
  tree: "クリスマスツリー", message: "メッセージ", bells: "ジングルベル", sleigh: "サンタのそり",
  candles: "キャンドル", snowman: "雪だるま", reindeer: "トナカイ", crystal: "雪の結晶",
  present: "プレゼント", kamakura: "かまくら", village: "雪の夜の村", kadomatsu: "門松",
  soba: "年越しそば", kagami: "鏡餅", bell: "除夜の鐘", sunrise: "初日の出", fireworks: "花火",
  kite: "凧あげ", eto: "干支", daruma: "だるま", countdown: "カウントダウン",
  celebration: "新年の花火", weather: "天気",
};
const PERIODS = { winter: "冬", eve: "大みそか", joya: "大みそか（除夜の鐘）", newyear: "正月" };
const PREVIEWS = ["", "冬", "大みそか", "カウントダウン", "新年の花火", "正月", "年越しを通しで", "クリスマス", "天気"];

function weatherName(c) {
  if (c === 0) return "快晴";
  if (c <= 2) return "晴れ";
  if (c === 3) return "くもり";
  if (c === 45 || c === 48) return "霧";
  if (c >= 51 && c <= 57) return "霧雨";
  if ((c >= 61 && c <= 67) || (c >= 80 && c <= 82)) return "雨";
  if ((c >= 71 && c <= 77) || c === 85 || c === 86) return "雪";
  if (c >= 95) return "雷雨";
  return "-";
}

// ---- LED board ----
const cv = document.getElementById("led");
const ctx = cv.getContext("2d");
let frame = new Uint8Array(768);

function resize() {
  const s = cv.clientWidth * (window.devicePixelRatio || 1);
  cv.width = cv.height = Math.round(s);
  draw();
}
// LEDs look brighter than the raw values on a screen: lift the darker levels
const lift = v => Math.round(255 * Math.pow(v / 255, 0.55));

function draw() {
  const n = 16, cell = cv.width / n, r = cell * 0.38;
  ctx.globalCompositeOperation = "source-over";
  ctx.fillStyle = "#050608";
  ctx.fillRect(0, 0, cv.width, cv.height);
  for (let i = 0; i < 256; i++) {
    const x = (i % n + 0.5) * cell, y = (Math.floor(i / n) + 0.5) * cell;
    ctx.fillStyle = "#14161c";
    ctx.beginPath(); ctx.arc(x, y, r, 0, Math.PI * 2); ctx.fill();
  }
  ctx.globalCompositeOperation = "lighter";
  for (let i = 0; i < 256; i++) {
    const R = frame[i * 3], G = frame[i * 3 + 1], B = frame[i * 3 + 2];
    if (R + G + B < 6) continue;
    const x = (i % n + 0.5) * cell, y = (Math.floor(i / n) + 0.5) * cell;
    const c = `${lift(R)},${lift(G)},${lift(B)}`;
    const g = ctx.createRadialGradient(x, y, 0, x, y, cell * 0.95);
    g.addColorStop(0, `rgba(${c},0.35)`);
    g.addColorStop(1, `rgba(${c},0)`);
    ctx.fillStyle = g;
    ctx.fillRect(x - cell, y - cell, cell * 2, cell * 2);
    ctx.fillStyle = `rgb(${c})`;
    ctx.beginPath(); ctx.arc(x, y, r, 0, Math.PI * 2); ctx.fill();
  }
}

// ---- Connection state ----
let fails = 0, lastStatus = null;
function setOnline(on) {
  const chip = document.getElementById("chip");
  chip.textContent = on ? "表示中" : "接続できません";
  chip.className = "chip " + (on ? "live" : "off");
  document.getElementById("offline").style.display = on ? "none" : "flex";
  if (!on && lastStatus && lastStatus.sunset) {
    document.getElementById("offlineMsg").textContent =
      `昼間はスリープしています。${lastStatus.sunset} ごろ（日の入り）に表示を始めます。`;
  }
}

async function pollFrame() {
  try {
    const res = await fetch("/frame", { cache: "no-store" });
    const buf = new Uint8Array(await res.arrayBuffer());
    if (buf.length === 768) { frame = buf; draw(); }
    fails = 0; setOnline(true);
  } catch (e) {
    if (++fails >= 3) setOnline(false);
  }
  setTimeout(pollFrame, fails ? 2000 : 80);
}

function showStatus(s) {
  lastStatus = s;
  document.getElementById("scene").textContent = SCENES[s.scene] || s.scene || "-";
  let meta = s.time || "";
  if (s.theme === "newyear" && PERIODS[s.period]) meta += "　" + PERIODS[s.period];
  document.getElementById("meta").textContent = meta;
  document.getElementById("theme").textContent = s.theme === "christmas" ? "クリスマス" : "冬・お正月";
  document.getElementById("hours").textContent = s.sunset ? `${s.sunset} 〜 ${s.sunrise}` : "-";

  const w = s.weather;
  if (w) {
    document.getElementById("weather").textContent = `${weatherName(w.code)}　${w.temp.toFixed(1)}℃`;
    const m = document.getElementById("minTemp");
    m.textContent = `${w.min.toFixed(1)}℃` + (w.freeze === 2 ? "　凍結警戒" : w.freeze === 1 ? "　凍結注意" : "");
    m.className = "v" + (w.freeze ? " freeze" + w.freeze : "");
  }

  document.getElementById("wifi").textContent =
    s.wifi ? `WiFi：${s.wifi}（電波 ${s.rssi} dBm${s.rssi >= -60 ? "・強い" : s.rssi >= -75 ? "・ふつう" : "・弱い"}）` : "";

  const banner = document.getElementById("banner");
  if (s.preview > 0) {
    const min = Math.ceil(s.previewLeft / 60);
    banner.textContent = `プレビュー中：${PREVIEWS[s.preview]}（あと約${min}分で通常の表示に戻ります）`;
    banner.style.display = "block";
  } else {
    banner.style.display = "none";
  }
  document.querySelectorAll("#modes button").forEach(b => {
    b.classList.toggle("active", Number(b.dataset.mode) === s.preview && s.preview > 0);
  });
}

async function pollStatus() {
  try {
    const res = await fetch("/status", { cache: "no-store" });
    showStatus(await res.json());
  } catch (e) {}
  setTimeout(pollStatus, 1000);
}

document.querySelectorAll("#modes button").forEach(b => {
  b.addEventListener("click", async () => {
    try {
      const res = await fetch("/preview", {
        method: "POST",
        headers: { "Content-Type": "application/x-www-form-urlencoded" },
        body: "mode=" + b.dataset.mode,
      });
      if (res.ok) showStatus(await res.json());
    } catch (e) {}
  });
});

window.addEventListener("resize", resize);
resize();
pollFrame();
pollStatus();
</script>
</body>
</html>
)HTML";

#endif
