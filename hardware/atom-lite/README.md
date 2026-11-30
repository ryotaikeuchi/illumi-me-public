# M5Atom Lite (LINE Beacon)

このディレクトリには M5Atom Lite 用の LINE Beacon ファームウェアが配置されています。
`green-beacon-esp32`（MIT ライセンス）の `GreenBeacon` 実装を取り込み、`src/GreenBeacon.h` / `src/GreenBeacon.cpp` を配置しています。

## 使い方（概要）

1. `src/credentials.h.example` をコピーして `src/credentials.h` を作成し、`BEACON_HWID`（10 文字の HEX、例: `0011223344`）を設定します。
2. ルートディレクトリで `make upload-atom`（または `cd hardware/atom-lite && pio run -e m5stack-atom --target upload`）を実行して書き込みます。
3. 起動中は本体 LED が黄色に点灯し、LINE Beacon アドバタイズ開始後に緑色に点灯します（送信出力: `-9dBm`）。

## 注意・ライセンス

- `GreenBeacon` の元実装は <https://github.com/ukkz/green-beacon-esp32> にあり、MIT ライセンスのもとで配布されています。
- 取り込んだファイルは `src/GreenBeacon.h` と `src/GreenBeacon.cpp` です。オリジナルの著作権表示とライセンスは [ukkz/green-beacon-esp32 の LICENSE](https://github.com/ukkz/green-beacon-esp32/blob/master/LICENSE) を参照してください。

## 依存

- Arduino core for ESP32
- BLE (ライブラリは Arduino core に含まれる `BLEDevice` を使用)

## テスト

- シリアルモニタ（`make monitor-atom`）で起動メッセージを確認
- スマートフォンの BLE スキャンアプリ（nRF Connect 等）でアドバタイズパケットを確認

## ビルド・書き込み・シリアルモニタ

リポジトリのルートディレクトリから `make` コマンド、または VSCode PlatformIO Extension / `pio` CLI を使用します。

### ルートディレクトリから（推奨）

```bash
# ビルド
make build-atom

# 実機への書き込み
make upload-atom

# シリアルモニタ表示
make monitor-atom
```

### PlatformIO CLI を直接使う場合

```bash
cd hardware/atom-lite
pio run -e m5stack-atom
pio run -e m5stack-atom --target upload
pio device monitor -e m5stack-atom
```

### VSCode UI を使う場合

1. VSCode の左サイドバーから PlatformIO アイコンをクリック
2. ツリーで `m5stack-atom` 環境を選択し、「Build」「Upload」「Monitor」を実行

### トラブルシューティング

- **ボード認識エラー**: `make ports`（または `pio device list`）でデバイスが表示されるか確認
- **ビルドエラー**: `src/GreenBeacon.h` と `src/GreenBeacon.cpp` が配置済みか確認
