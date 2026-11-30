# M5StickC Plus (LED Controller)

このディレクトリには M5StickC Plus 用の LED テープ制御ファームウェアが配置されています。
Beebotte の MQTT ブローカーからメッセージを受信し、Grove ポート（GPIO 32）に接続された SK6812 LED テープ（30 LED）を制御します。

## ハードウェア接続

- **デバイス**: M5StickC Plus
- **LED テープ**: SK6812（30 LED）
- **信号線 (DATA_PIN)**: Grove ポート `GPIO 32`
- **画面表示**: 横向き（`240x135`, `M5.Lcd.setRotation(3)`）

## 認証情報の設定

`src/credentials.h.example` をコピーして `src/credentials.h` を作成し、Wi-Fi および Beebotte の認証情報を設定してください（`credentials.h` は `.gitignore` により Git 管理対象外です）。

```cpp
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#define BEEBOTTE_MQTT_BROKER "mqtt.beebotte.com"
#define BEEBOTTE_MQTT_PORT 1883
#define BEEBOTTE_MQTT_TOKEN "YOUR_BEEBOTTE_TOKEN"
#define BEEBOTTE_CHANNEL "your_channel"
#define BEEBOTTE_RESOURCE "led_control"
```

## ビルド・書き込み・シリアルモニタ

リポジトリのルートディレクトリから `make` コマンド、またはこのディレクトリ内で `pio` コマンドを実行します。

### ルートディレクトリから（推奨）
```bash
# ビルド
make build-stickc

# 実機への書き込み
make upload-stickc

# シリアルモニタ表示
make monitor-stickc
```

### PlatformIO CLI を直接使う場合
```bash
cd hardware/stickc-plus
pio run -e m5stick-c
pio run -e m5stick-c --target upload
pio device monitor -e m5stick-c
```
