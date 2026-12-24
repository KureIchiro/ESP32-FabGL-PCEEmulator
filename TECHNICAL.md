# PC Engine Emulator for ESP32: technical notes

- **Picture**: the palette holds raw VGA pixels. The lines are drawn on the other CPU core (the one that runs `loop()`, together with the sound) into a buffer in internal RAM a band (up to 24 lines) at a time, and each finished band is copied at once into FabGL's VGA line buffers (320×240, double-scanned to 640×480 at 59.94 Hz). The emulation goes on while a band is drawn; a write to VRAM waits until the band that is being drawn is finished. Screens narrower than 320 dots are centred; wider ones show the middle 320 dots. When a frame starts late, its drawing is skipped (never two frames in a row). If the VGA scan overtakes the drawing, that one refresh shows a seam with the previous frame partway down the screen.
- **CPU**: the HuC6280 runs from IRAM with the program counter kept as a memory pointer; loops that only wait (for the vertical blank, for example) are fast-forwarded with the same result.
- **Colours**: the VGA output of the TTGO VGA32 has 2 bits per colour (64 colours); the PC Engine's 3 bits per colour are reduced to the top 2.
- **Sound**: the PSG (6 wave channels, noise on channels 5–6, DDA) is generated at 16384 Hz on the other CPU core. The emulation only queues the register writes with their time, so DDA (PCM) samples play at the time they were written. The PSG LFO is not emulated (as in pce-go).
- **Memory**: CPU RAM, VRAM, the memory maps and the band buffer are in the ESP32's internal RAM; the ROM is in PSRAM.
- **Controller**: the Serial1 adapter sends one byte at a time (0 = pressed; bits 0–3 = up/down/left/right, bits 4–6 = buttons 1–3, bit 7 = button 4; the other machines use bit 7 to tell player 1 from player 2). Player 2 is read in the same format from Serial2 (RX = GPIO34, `JOY2_RX`; -1 = pin not used; GPIO34 has no internal pull-up; the ports that are read are chosen with the boot menu item Joystick, NVS key `pad` shared with the Mega Drive: bit 0 = 1P, bit 1 = 2P, default 1P, and a port not in use reads as released) and is pad 2 of the multitap, which pce-go always emulates.
- **Saves**: states in `/PCE/SAVE/<ROM name>_<slot>.sta`; the sound restarts from the next note after a load. Button layout: `/PCE/PAD.CFG`.

---

# PC エンジン エミュレータ for ESP32: 技術的な説明

- **画面**: 色の表を VGA の画素の値にしておき、ラインをもう一方の CPU コア(`loop()` のコア。音と同じ)で帯(最大 24 ライン)ごとに内部 RAM のバッファへ描き、描き終えた帯をすぐ FabGL の VGA の行バッファへ写します(320×240 を縦横 2 倍にして 640×480・59.94Hz で出す)。描いているあいだもエミュレーションは先へ進みます。VRAM への書き込みは、描いている途中の帯が終わるのを待ってから行います。幅が 320 ドットより狭い画面は真ん中に置き、広い画面は真ん中の 320 ドットを出します。予定より遅れて始まったフレームは描画を間引きます(2 フレーム続けては飛ばしません)。描画が VGA の走査に追い越されると、そのリフレッシュだけ画面の途中に前のフレームとの継ぎ目が出ます。
- **CPU**: HuC6280 はプログラムカウンタをメモリのポインタで持ち、IRAM で実行します。垂直帰線などを待つだけのループは、結果が変わらない範囲で早送りします。
- **色**: TTGO VGA32 の VGA は 1 色 2 ビット(64 色)なので、PC エンジンの 1 色 3 ビットの上の 2 ビットを使います。
- **音**: PSG(波形メモリの 6 チャンネル、5・6 チャンネルのノイズ、DDA)を、もう一方の CPU コアで 16384Hz で作ります。エミュレーション側はレジスタの書き込みを時刻付きで積むだけなので、DDA(PCM)も書いた時刻どおりに鳴ります。PSG の LFO は扱いません(pce-go と同じ)。
- **メモリ**: CPU の RAM・VRAM・メモリの割り当ての表と描画の帯のバッファは ESP32 の内部 RAM、ROM は PSRAM です。
- **コントローラ**: Serial1 のアダプタからは 1 バイトずつ届きます(0 = 押下。bit0〜3 = 上下左右、bit4〜6 = ボタン 1〜3、bit7 = ボタン 4。ほかの機種は bit7 で 1P と 2P を分けています)。2P は同じ形を Serial2(RX = GPIO34、`JOY2_RX`。-1 = ピンを使わない。GPIO34 には内部のプルアップがありません。読むポートは起動メニューの Joystick で選びます。NVS のキー `pad` でメガドライブ版と共通、bit0 = 1P、bit1 = 2P、既定 1P。使わないポートは「押していない」になります)で受け、マルチタップ(pce-go が常に扱う)の 2 番目のパッドにします。
- **セーブ**: ステートは `/PCE/SAVE/<ROM の名前>_<スロット>.sta`。読み込んだあとの音は次の音から鳴ります。ボタンの配置は `/PCE/PAD.CFG`。
