PIO := $(shell if command -v pio >/dev/null 2>&1; then command -v pio; elif [ -x "$$HOME/.platformio/penv/bin/pio" ]; then echo "$$HOME/.platformio/penv/bin/pio"; else echo "pio"; fi)

.PHONY: help ports build build-atom build-stickc upload-atom upload-stickc monitor-atom monitor-stickc

help:
	@echo "=== illumi-me M5Stack ビルド & 書き込みツール ==="
	@echo "  make ports          - 接続されているシリアルポート一覧を表示"
	@echo "  make build          - Atom Lite と StickC Plus の両方をビルド"
	@echo "  make build-atom     - M5Atom Lite (LINE Beacon) をビルド"
	@echo "  make upload-atom    - M5Atom Lite にファームウェアを書き込み"
	@echo "  make monitor-atom   - M5Atom Lite のシリアルモニタを起動"
	@echo "  make build-stickc   - M5StickC Plus (LED Controller) をビルド"
	@echo "  make upload-stickc  - M5StickC Plus にファームウェアを書き込み"
	@echo "  make monitor-stickc - M5StickC Plus のシリアルモニタを起動"

ports:
	$(PIO) device list

build: build-atom build-stickc

build-atom:
	$(PIO) run -d hardware/atom-lite

upload-atom:
	$(PIO) run -d hardware/atom-lite --target upload

monitor-atom:
	$(PIO) device monitor -d hardware/atom-lite

build-stickc:
	$(PIO) run -d hardware/stickc-plus

upload-stickc:
	$(PIO) run -d hardware/stickc-plus --target upload

monitor-stickc:
	$(PIO) device monitor -d hardware/stickc-plus
