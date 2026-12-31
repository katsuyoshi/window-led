# window-led — 窓辺に置く 16x16 LED の季節ディスプレイ

8x8 の WS2812B LED パネル4枚を並べた 16x16 の表示器に、クリスマス・冬・お正月のアニメーションと天気を表示する ESP32-C3 用のプログラムです。窓辺に置いて外から見てもらうことを想定しています。

*A seasonal LED display for ESP32-C3 and four 8x8 WS2812B panels (16x16): Christmas, winter and Japanese New Year animations, Japanese scrolling text, weather with a freezing warning, daytime deep sleep, and a live preview page in the browser.*

## できること

- **日付でテーマを自動で切り替え**

  | 期間 | 表示 |
  |---|---|
  | 11/1 〜 12/25 | クリスマス（ツリー、サンタのそり、ベル、キャンドル、雪だるま、トナカイ、雪の結晶、プレゼント、「クリスマスまで あと○日」） |
  | 12/26 〜 12/30 | 冬（かまくら、雪の夜の村、雪だるま、雪の結晶） |
  | 12/31 | 大みそか（門松、年越しそば、鏡餅。22時からは除夜の鐘） |
  | 12/31 23:59 | カウントダウン（外周の60個のLEDが1秒ずつ減る） |
  | 1/1 0:00 〜 0:03 | 花火と「あけましておめでとう」 |
  | 1/1 〜 1/7 | お正月（初日の出、花火、凧あげ、その年の干支、だるま など） |
  | 1/8 〜 | 冬 |

- **日本語のスクロール文字**：12ドットの日本語フォント（PixelMplus）を使っています。
- **天気**：[Open-Meteo](https://open-meteo.com/) から天気と気温を取得し、アニメのアイコンで表示します。朝までの最低気温が低いときは「凍結注意」「凍結警戒」を出します。
- **昼間は消灯**：日の出から日の入りまではディープスリープして、電気を節約します。日の出・日の入りの時刻は緯度経度から計算します。
- **ブラウザでプレビュー**：同じ WiFi の中なら、スマホや PC で `http://window-led.local/` を開くと、表示中の画面をそのまま見られます。ほかのシーン（カウントダウンなど）を試しに表示することもできます。
- **複数の WiFi**：登録したネットワークのうち、電波の一番強いものにつながります。

## 必要なもの

- Seeed Studio XIAO ESP32C3
- WS2812B 8x8 LED マトリックス × 4
- 5V 電源（LED 256個ぶん。明るさは `BRIGHTNESS 80` に抑えています）
- [PlatformIO](https://platformio.org/)（VS Code の拡張機能）

## 配線

- LED のデータ線は **GPIO2**（XIAO ESP32C3 の D0）につなぎます。
- 4枚のパネルは 2x2 に並べ、1本の線でつなぎます（前のパネルの OUT → 次のパネルの IN）。

パネルの順番や向きは `src/main.cpp` の設定で合わせます。

```cpp
#define PANEL_ROTATE_180 1                                // パネルが逆さまに付いている
const int PANEL_CHAIN_ORDER[NUM_PANELS] = {3, 2, 1, 0};  // 右下 → 左下 → 右上 → 左上
```

位置の番号は、左上 0、右上 1、左下 2、右下 3 です。合っているか分からないときは `#define PANEL_TEST 1` にして書き込んでください。各パネルに 1〜4 の数字が出るので、左上から順に正しい向きで並ぶように設定を直します。

## 使い方

1. `src/config.h.sample` をコピーして `src/config.h` を作り、WiFi、タイムゾーン、緯度経度を書き込みます。`config.h` は `.gitignore` に入っているので、コミットされません。

   ```cpp
   // 複数の WiFi（電波の強いものに接続）。1つだけなら WIFI_SSID / WIFI_PASSWORD を使います
   #define WIFI_NETWORKS { \
     {"your_wifi_ssid",   "your_wifi_password"}, \
     {"second_wifi_ssid", "second_wifi_password"}, \
   }
   const float LATITUDE  = 39.7186;
   const float LONGITUDE = 140.1024;
   ```

2. PlatformIO でビルドして書き込みます（ステータスバーの → ボタン、または `pio run -t upload`）。

3. 起動すると WiFi と NTP で時刻を合わせ、天気を取得して表示を始めます。昼間に電源を入れたときは、確認できるように5分たってからスリープします。

## プレビューページ

同じ WiFi につながった端末で **http://window-led.local/** を開きます。開けないときは、シリアルモニタに出る IP アドレスで開いてください。

- 表示中の 16x16 の画面、シーン名、時刻、天気、表示する時間帯が出ます。PC では横並び、スマホでは縦並びになります。
- プレビューボタンで、冬・大みそか・カウントダウン・新年の花火・正月・年越しの通し・クリスマス・天気を表示できます。窓側の表示も切り替わり、10分たつと自動で通常の表示に戻ります。
- 昼間はスリープしているので接続できません。

> パスワードはかけていません。家庭内の WiFi で使うことを前提にしています。

## 設定（`src/main.cpp` の先頭）

| 設定 | 内容 |
|---|---|
| `ALWAYS_ON` | 1 にすると昼間もスリープしない |
| `PANEL_TEST` | パネルの並びを確認する数字表示 |
| `WEATHER_ENABLED` / `WEATHER_EVERY_N_SCENES` | 天気を出すかどうか / 何シーンごとに出すか |
| `WEATHER_TEST` | 天気の全パターンを見本のデータで確認する |
| `FORCE_THEME` | -1 で日付から自動、0 でクリスマス固定、1 で冬・お正月固定 |
| `NEWYEAR_TEST` | お正月テーマの確認モード（6 は 12/31 23:58:50 からの通し） |
| `PREVIEW_MINUTES` | プレビューページから切り替えたときに通常の表示へ戻るまでの分数 |

除夜の鐘が始まる時刻（`JOYA_START_HOUR`）や松の内の最終日（`MATSUNOUCHI_LAST_DAY`）は `src/themes/newyear/newyear_theme.cpp` で変えられます。

## 日本語の文字を変えるとき

LED に出す日本語は、使う文字だけをフォントから取り出して `src/jp_font.h` に入れています。`.cpp` の中のメッセージを変えたら、次のコマンドで作り直してください（Pillow が必要です）。

```sh
python3 tools/gen_jp_font.py
```

## ファイル構成

```
src/
  main.cpp              設定、パネルの並び、スリープ、シーンの切り替え
  display.*             16x16 の描画（点、スプライト、英数字と日本語の文字）
  effects.*             雪、パーティクル、線
  themes/christmas/     クリスマスのシーン
  themes/newyear/       冬・大みそか・お正月のシーン
  weather/              天気の取得と表示
  web/                  プレビューページ
  sunrise_sunset.h      日の出・日の入りの計算
tools/
  gen_jp_font.py        日本語フォントデータの生成
  fonts/                PixelMplus12 とライセンス
```

## メモ

- 天気の取得（HTTPS）は、サーバー証明書を確認せずに接続しています（`setInsecure`）。取得しているのは公開されている天気データだけです。
- ESP32-C3 の GPIO2 はディープスリープ中に状態が保たれないため、スリープの前にすべての LED を消してからデータ線を LOW に固定しています。

## クレジット

- 天気データ: [Open-Meteo.com](https://open-meteo.com/)（[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)）
- 日本語フォント: [PixelMplus](https://github.com/itouhiro/PixelMplus) (C) M+ FONTS PROJECT — M+ FONT LICENSE（`tools/fonts/` を参照）
- ライブラリ: [FastLED](https://github.com/FastLED/FastLED)、[ArduinoJson](https://arduinojson.org/)

## ライセンス

[MIT License](LICENSE)。ただし、フォント（`tools/fonts/` と、そこから作った `src/jp_font.h`）は M+ FONT LICENSE に従います。
