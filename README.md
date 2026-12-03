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
- **SD card pins** (near the top of the `.ino`): enable the block for your board (TTGO VGA32 = default, ORANGE ESPer, Switch Science FabGL board). On the FabGL board, add jumpers 16 → 35 and 17 → 2.
- **EmuLauncher** (optional): copy `emu_switch.h` and `partitions.csv` from the `EmuLauncher` folder into this sketch folder (see `EmuLauncher/README.md`).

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

- The controller adapter must be in its 1-controller 4-button mode (player 1 only).
- **F12**: pause / resume. **Shift + F12**: reset (back to the ROM list).
- **F9 / F10 / F11**: load state slot 2 / 1 / 0. **Shift + F9 / F10 / F11**: save.
- **ROM list**: Up/Down, PageUp/PageDown, Enter = start / open folder, BackSpace or ESC = folder up (controller: up/down, left/right = page, button 1 or 4 = Enter, button 2 = folder up). The top row swaps buttons I and II. TAB (button 3) = machine to start next (EmuLauncher only).

## Limitations

- HuCARD only (no CD-ROM², no SuperGrafx, no Arcade Card); 2-button pad, player 1 only. No backup RAM.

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
- **SD カードのピン**（`.ino` の先頭近く）: 使うボード(TTGO VGA32 = 既定、ORANGE ESPer、スイッチサイエンスの FabGL 開発ボード)のブロックを有効にしてください。FabGL 開発ボードでは 16 → 35、17 → 2 にジャンパしてください。
- **EmuLauncher**（使うときだけ）: `EmuLauncher` のフォルダの `emu_switch.h` と `partitions.csv` を、このスケッチのフォルダにコピーします(`EmuLauncher/README.md`)。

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

- コントローラのアダプタは 1 コン 4 ボタンのモードにしてください(1P だけ)。
- **F12**: 一時停止 / 再開。**Shift + F12**: リセット(ROM の一覧に戻る)。
- **F9 / F10 / F11**: ステートのスロット 2 / 1 / 0 を読み込む。**Shift + F9 / F10 / F11**: 保存。
- **ROM の一覧**: ↑↓、PageUp / PageDown、Enter = 起動 / フォルダに入る、BackSpace か ESC = 上のフォルダ(コントローラは上下、左右 = ページ、ボタン 1 か 4 = Enter、ボタン 2 = 上のフォルダ)。いちばん上の行でボタン I・II を入れ替えます。TAB(ボタン 3)= 次に起動する機種(EmuLauncher を使うときだけ)。

## できないこと

- HuCARD だけです(CD-ROM²・スーパーグラフィックス・アーケードカードには対応していません)。2 ボタンのパッド、1P だけです。バックアップ RAM には対応していません。
