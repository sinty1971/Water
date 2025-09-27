# 水の自動計量 (Water Auto-Measure)

- 目的: A&D HV-60KC + HVW-03C をシリアルで読取り、3〜20L水量をリアルタイム制御。SSRでAC100Vポンプ(約300W)をON/OFF。
- MCU: Arduino MKR WiFi 1010 (SAMD21, 3.3V)
- 電源: MPM-05-5(5V), HLK-5M03(3.3V)
- 通信: RS-232C→MAX3232→Serial1(2400 bps, 7E2)

## ディレクトリ
- firmware/mkrwifi1010: Arduinoコード
- hardware: 回路図/配線図/BOM/ガーバー
- docs: 手順や設計メモ
- scripts: PC/ログ/ユーティリティ

## ビルド方法（概要）
- Arduino IDE または PlatformIO を推奨。
