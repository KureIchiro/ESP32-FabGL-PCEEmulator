# NEC PC Engine / TurboGrafx-16 Emulator for ESP32 (TTGO VGA32)

A PC Engine (HuCARD) emulator for the LILYGO TTGO VGA32 (ESP32 + FabGL), built on the pce-go core (the PC Engine core of retro-go).
Technical notes (how it runs) are in `TECHNICAL.md`.

> ⚠️ **Notice Regarding Development & Licenses**
>
> Most of the main source code is built and modified based on AI-generated code. Therefore, the developer does not completely grasp all internal logic and cannot answer detailed questions regarding source code specifications. Thank you for your understanding.
> Please refer to the header comments at the beginning of the source code for license details and agree to them before use.

## Credits & License

- **Emulation core**: pce-go, the PC Engine core of retro-go by ducalex (retro-go is GPLv2, https://github.com/ducalex/retro-go; pce-go is a fork of HuExpress, which is based on Hu-Go!, GPLv2), as included in Retro-Gamer (GPLv3). Modified as listed in the header of `PCEngine.ino` (changes dated 2026-11-12, 2026-11-13, 2026-11-16, 2026-11-18 and 2026-11-19).
- **Graphics/audio engine**: FabGL by Fabrizio Di Vittorio (GPLv3).

Like the other emulators in this collection, this sketch as a whole is distributed under the GPLv3 (`LICENSE`), with its full source.

## Build

- **Board Manager**: ESP32 by Espressif Systems (**v2.0.5 Recommended**). **Library**: FabGL v1.0.9. **Board**: `ESP32 Dev Module` (TTGO VGA32). **Partition Scheme**: the default is fine.
- **PSRAM** (ON = `"Enabled"`, OFF = `"Disabled"`): With PSRAM ON, a software workaround for the chip errata is built in, and the speed drops by about 20%. With PSRAM OFF, the sketch enables PSRAM by itself without the workaround; this needs an ESP32 of chip revision 3 or later, so on other revisions a PSRAM OFF build does not start.
- **SD card pins**: choose MISO / MOSI with the boot menu item `SD` (MISO 2 / MOSI 12 = TTGO VGA32 and similar boards, MISO 35 / MOSI 12 = ORANGE ESPer and similar, MISO 35 / MOSI 2 = Switch Science FabGL board and similar; SCLK 14 and CS 13 on all). The choice is kept in the ESP32 (NVS, shared by all machines) and used from the next reset. If the SD card cannot be read, a pin selection screen appears (keyboard: Left/Right, Enter = save and restart). Until pins are chosen, the pins near the top of the `.ino` are used (TTGO VGA32). On the FabGL board, add jumpers 16 → 35 and 17 → 2.
- **EmuLauncher** (optional): a ready-built EmuLauncher and the `.BIN` files of all machines are provided as assets on the [Releases](https://github.com/KureIchiro/ESP32-FabGL-EmuLauncher/releases) page, so it can be flashed without building (see the EmuLauncher README). To build it yourself, copy `emu_switch.h` and `partitions.csv` from the `EmuLauncher` folder into this sketch folder (see `EmuLauncher/README.md`).

## SD Card

```text
/PCE/ROM/   .pce  (sub-folders are fine; up to 4 MB)
/PCE/SAVE/  states (made automatically)
```

## Controls

| | Keyboard | Controller (Serial1) |
|---|---|---|
| D-pad | Arrow keys | D-pad |
| I / II | Z / X | Button 1 / 2 |
| SELECT | Space | Button 3 |
| RUN | Enter | Button 4 |

- The controller adapter must be in its 1-controller 4-button mode. Player 2: connect a second adapter (also in 4-button mode) to GPIO34; it works in games that support the multitap. Choose the adapters in use with the boot menu item `Joystick` (NONE / 1P / 2P / 1P+2P, default 1P; kept in the ESP32 and used at once). Set it to 1P+2P to use player 2. A port that is not in use is not read, so an unconnected (floating) pin cannot press buttons. From the next start, the controller that operates the boot menu and the ROM list follows this setting too (NONE = keyboard only).
- Controllers connected to a PC (USB / Bluetooth) also work: use PadToSerial, the PC app of this collection, in its 1-player 4-button mode, and connect the TX of a 3.3 V USB-serial adapter to GPIO39 (player 2: the TX of a second adapter to GPIO34).
- Bluetooth controllers also work without a PC: write PadToSerialESP32, also part of this collection, to a separate ESP32 board, use its 1-player 4-button mode, and connect its GPIO25 to GPIO39 (player 2: GPIO26 to GPIO34) and GND to GND.
- **F12**: pause / resume. **Shift + F12**: reset (back to the boot menu).
- **F9 / F10 / F11**: load state slot 2 / 1 / 0. **Shift + F9 / F10 / F11**: save.
- **Boot menu**: ROM (opens the ROM list), Buttons (I II / II I), Joystick (controllers in use), SD (SD card pins), Next (machine to start next, EmuLauncher only: Left/Right = choose, Enter = decide), Run. Up/Down = select, Enter = change / run (controller: up/down, left/right, button 1 or 4 = Enter).
- **ROM list**: Up/Down, PageUp/PageDown, Enter = choose / open folder, BackSpace = folder up, ESC = folder up (in the top folder: back to the menu) (controller: left/right = page, button 1 or 4 = Enter, button 2 = ESC).

## Limitations

- HuCARD only (no CD-ROM², no SuperGrafx, no Arcade Card); 2-button pad, players 1 and 2. No backup RAM.

---

# NEC PC エンジン / TurboGrafx-16 エミュレータ for ESP32(TTGO VGA32)

LILYGO TTGO VGA32(ESP32 + FabGL)用の PC エンジン(HuCARD)のエミュレータです。retro-go の PC エンジンのコア pce-go を元にしています。
技術的な説明(動き方)は `TECHNICAL.md` にあります。

> ⚠️ **開発・ライセンスに関するご注意**
>
> メインソースコードの大部分は AI 生成コードをベースに構築・改変しているため、開発者もすべてのロジックを完全に把握しているわけではありません。そのため、ソースコードの詳細な仕様や内部ロジックに関する質問にはお答えできかねます。あらかじめご了承ください。
> ライセンスの詳細な条件はソースコード冒頭のヘッダコメントを参照し、同意の上でご利用ください。

## クレジットとライセンス

- **エミュレーションのコア**: pce-go。ducalex さんの retro-go の PC エンジンのコアです(retro-go は GPLv2、https://github.com/ducalex/retro-go。pce-go は Hu-Go! を元にした HuExpress から分かれたもの。GPLv2)。Retro-Gamer(GPLv3)に入っていたものを使い、`PCEngine.ino` の先頭に書いたとおりに変えています(2026-11-12・2026-11-13・2026-11-16・2026-11-18・2026-11-19 の変更)。
- **グラフィック/オーディオエンジン**: Fabrizio Di Vittorio さんの FabGL(GPLv3)。

このシリーズのほかのエミュレータと同じく、このスケッチ全体を GPLv3 で、ソースごと配ります(`LICENSE`)。

## ビルド

- **ボードマネージャ**: ESP32 by Espressif Systems(**v2.0.5 推奨**)。**ライブラリ**: FabGL v1.0.9。**ボード**: `ESP32 Dev Module`(TTGO VGA32)。**Partition Scheme**: 既定のままでかまいません。
- **PSRAM**（ON = `"Enabled"`、OFF = `"Disabled"`）: PSRAMをONにするとソフトでのエラッタ対策が入り、20%程度速度が低下します。PSRAMをOFFにするとソフトでPSRAMを有効にし、エラッタ対策は入りません。但し、ESP32のリビジョンが3以降でないと不具合が発生するため、それ以外のリビジョンでは起動しなくしてあります。
- **SD カードのピン**: 起動メニューの「SD」で MISO / MOSI のピン番号を選びます（MISO 2・MOSI 12 = TTGO VGA32 など、MISO 35・MOSI 12 = ORANGE ESPer など、MISO 35・MOSI 2 = スイッチサイエンスの FabGL 開発ボードなど。SCLK 14・CS 13 は共通）。ESP32 の中（NVS。全機種共通）に保存し、次のリセットから使います。SD カードが読めないときはピンを選ぶ画面が出ます（キーボードの ←→、Enter = 保存して再起動）。選ぶまでは `.ino` の先頭近くのピン（TTGO VGA32）を使います。FabGL 開発ボードでは 16 → 35、17 → 2 にジャンパしてください。
- **EmuLauncher**（使うときだけ）: EmuLauncher は[リリース](https://github.com/KureIchiro/ESP32-FabGL-EmuLauncher/releases)にビルド済みのものと全機種分の `.BIN`（アセット）を用意しているので、ビルドしなくても書き込めます（手順は EmuLauncher の README）。自分でビルドするときは、`EmuLauncher` のフォルダの `emu_switch.h` と `partitions.csv` を、このスケッチのフォルダにコピーします(`EmuLauncher/README.md`)。

## SD カード

```text
/PCE/ROM/   .pce(フォルダに分けてもよい。4MB まで)
/PCE/SAVE/  ステート(自動で作ります)
```

## 操作

| | キーボード | コントローラ(Serial1) |
|---|---|---|
| 方向 | 矢印キー | 方向 |
| I / II | Z / X | ボタン 1 / 2 |
| SELECT | Space | ボタン 3 |
| RUN | Enter | ボタン 4 |

- コントローラのアダプタは 1 コン 4 ボタンのモードにしてください。2P は、2 台目のアダプタ(これも 4 ボタンのモード)を GPIO34 につなぎます(マルチタップに対応したゲームで使えます)。使うアダプタは起動メニューの「Joystick」で選びます(NONE / 1P / 2P / 1P+2P。既定は 1P。ESP32 に保存し、すぐ効きます)。2P を使うときは 1P+2P にしてください。使わないポートは読まないので、つないでいないピンが浮いてボタンが勝手に押されることはありません。起動メニューと ROM の一覧を操作するコントローラも、次の起動からこの設定に従います(NONE ならキーボードだけ)。
- PC につないだコントローラ(USB・Bluetooth)も使えます。このシリーズの PC 用アプリ PadToSerial を「1 人・4 ボタン」で使い、3.3V の USB シリアル変換の TX を GPIO39 に、2P は 2 つ目の USB シリアル変換の TX を GPIO34 につなぎます。
- PC がなくても、Bluetooth のコントローラを使えます。このシリーズの PadToSerialESP32 を別の ESP32 ボードに書き込んで「1人4ボタン」で使い、その GPIO25 を GPIO39 に(2P は GPIO26 を GPIO34 に)、GND を GND につなぎます。
- **F12**: 一時停止 / 再開。**Shift + F12**: リセット(起動メニューに戻る)。
- **F9 / F10 / F11**: ステートのスロット 2 / 1 / 0 を読み込む。**Shift + F9 / F10 / F11**: 保存。
- **起動メニュー**: ROM（ROM の一覧を開く）、Buttons（ボタンの配置 I II / II I）、Joystick（使うコントローラ）、SD（SD カードのピン）、Next（次に起動する機種。EmuLauncher を使うときだけ。←→ で選び Enter で決める）、Run。↑↓ = 選択、Enter = 変更 / 実行(コントローラは上下・左右、ボタン 1 か 4 = Enter)。
- **ROM の一覧**: ↑↓、PageUp / PageDown、Enter = 選ぶ / フォルダに入る、BackSpace = 上のフォルダ、ESC = 上のフォルダ(いちばん上のフォルダではメニューに戻る)(コントローラは左右 = ページ、ボタン 1 か 4 = Enter、ボタン 2 = ESC)。

## できないこと

- HuCARD だけです(CD-ROM²・スーパーグラフィックス・アーケードカードには対応していません)。2 ボタンのパッド、1P と 2P です。バックアップ RAM には対応していません。
