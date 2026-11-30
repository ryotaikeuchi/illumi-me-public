# セットアップとデプロイ

## 必要な環境

- PlatformIO CLI (`pio`)（推奨）
  - PlatformIO 使用時は `M5StickCPlus`, `M5Atom`, `FastLED`, `PubSubClient`, `ArduinoJson` 等の依存ライブラリが自動取得される
- Node.js (v22推奨)
- Firebase CLI
- LINE Developers アカウント
- Beebotte アカウント

## 環境変数

プロジェクトのルートで、以下の環境変数ファイルを作成または設定してください。

### LIFFアプリ用 (`liff/liff-app/.env`)

`liff/liff-app/.env.example` をコピーして `.env` を作成する。Viteの仕様に従い、`VITE_`プレフィックスを付ける必要がある。

```dotenv
VITE_LIFF_ID="YOUR_LIFF_ID"
VITE_CREATE_TOKEN_URL="https://us-central1-your-project-id.cloudfunctions.net/createFirebaseToken"
VITE_FIREBASE_API_KEY="YOUR_FIREBASE_API_KEY"
VITE_FIREBASE_AUTH_DOMAIN="your-project-id.firebaseapp.com"
VITE_FIREBASE_PROJECT_ID="your-project-id"
VITE_FIREBASE_STORAGE_BUCKET="your-project-id.firebasestorage.app"
VITE_FIREBASE_MESSAGING_SENDER_ID="YOUR_MESSAGING_SENDER_ID"
VITE_FIREBASE_APP_ID="YOUR_FIREBASE_APP_ID"
```

### Cloud Functions用 (`cloud/functions/.env`)

Cloud Functions v2では、`.env`ファイルを使用して環境変数を管理する。`cloud/functions/.env.example` をコピーして `cloud/functions/.env` を作成し、以下のように変数を設定すること。

**注意:** `.env`ファイルは`.gitignore`に含まれており、バージョン管理の対象外である。

```
LIFF_CHANNEL_ID="YOUR_LIFF_CHANNEL_ID"
LINE_CHANNEL_ACCESS_TOKEN="YOUR_LINE_CHANNEL_ACCESS_TOKEN"
LINE_CHANNEL_SECRET="YOUR_LINE_CHANNEL_SECRET" # Cloud FunctionsでLINE IDトークンを検証するために使用
BEEBOTTE_TOKEN="YOUR_BEEBOTTE_API_TOKEN"
BEEBOTTE_CHANNEL="YOUR_BEEBOTTE_CHANNEL"
BEEBOTTE_RESOURCE="YOUR_BEEBOTTE_RESOURCE"
```

### M5StickC Plus用 (`hardware/stickc-plus/src/credentials.h`)

`hardware/stickc-plus/src/credentials.h.example` をコピーして `credentials.h` を作成し、設定すること（旧M5Stack Core2用の `hardware/core2/src/credentials.h` と同一フォーマット）。

```cpp
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#define BEEBOTTE_MQTT_BROKER "mqtt.beebotte.com"
#define BEEBOTTE_MQTT_PORT 1883
#define BEEBOTTE_MQTT_TOKEN "YOUR_BEEBOTTE_MQTT_TOKEN" // BeebotteのToken
#define BEEBOTTE_CHANNEL "YOUR_BEEBOTTE_CHANNEL"
#define BEEBOTTE_RESOURCE "YOUR_BEEBOTTE_RESOURCE"
```

> [!NOTE]
> **M5Atom Liteについて**
> Atom LiteはLINE Beaconの信号を発信するのみであるため、WiFi設定やクラウド連携の環境変数は不要である。`hardware/atom-lite/src/credentials.h.example` をコピーして `credentials.h` を作成し、LINE Official Account Manager で発行した `BEACON_HWID`（10文字のHEX）を設定する。

## デプロイ手順

1. **Firebaseプロジェクトの設定**
   初回のみ、またはプロジェクト設定を変更した場合に実行する。

   ```bash
   firebase init
   ```

2. **Cloud Functionsのデプロイ**

   ```bash
   cd cloud/functions
   npm install
   firebase deploy --only functions
   ```

3. **LIFFアプリのデプロイ**

   ```bash
   cd liff/liff-app
   npm install
   npm run build
   firebase deploy --only hosting
   ```

4. **Firestoreセキュリティルールのデプロイ**

   ```bash
   firebase deploy --only firestore:rules
   ```

5. **M5デバイスの設定（PlatformIO / Makefile）**

- ルートディレクトリの `Makefile` または PlatformIO CLI (`pio`) を使用してビルド・書き込みが可能。

  ```bash
  # シリアルポート確認
  make ports

  # M5Atom Lite (LINE Beacon) のビルド・書き込み・シリアルモニタ
  make build-atom
  make upload-atom
  make monitor-atom

  # M5StickC Plus (LED Controller) のビルド・書き込み・シリアルモニタ
  make build-stickc
  make upload-stickc
  make monitor-stickc
  ```

- M5Atom Lite は `hardware/atom-lite/src/GreenBeacon.h` / `GreenBeacon.cpp` に `green-beacon-esp32` が組み込み済みであり、`hardware/atom-lite/src/credentials.h` に `BEACON_HWID` を設定して書き込む。
- M5StickC Plus は `hardware/stickc-plus/src/credentials.h` に正しい認証情報（Wi-Fi / Beebotte）を設定して書き込む。
