# LIFF アプリケーション

実際の LIFF アプリケーション（React + Vite）は [`liff-app/`](./liff-app/) ディレクトリに実装されています。

## 開発・ビルド手順

```bash
cd liff/liff-app
npm install

# ローカル開発サーバー起動
npm run dev

# 本番ビルド（dist/ に出力）
npm run build
```

環境変数（`liff/liff-app/.env`）の設定や Firebase Hosting へのデプロイ手順については、[`docs/setup.md`](../docs/setup.md) を参照してください。
