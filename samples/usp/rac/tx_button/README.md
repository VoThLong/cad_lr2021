# LoRa TX (button triggered)

Ứng dụng đơn giản: **ấn nút user → phát 1 gói LoRa** (raw LoRa P2P, không LoRaWAN, không CAD, không nhận).

Mỗi lần bấm nút, thiết bị phát gói có payload `'T' 'X' <counter> <pattern>` (8 byte mặc định),
counter tự tăng sau mỗi lần phát. LED TX bật trong lúc phát.

## Key Features

- **TX-only**: chỉ phát gói LoRa, không cần nhận/kích thích gì thêm.
- **Button-controlled**: mỗi lần bấm nút phát đúng 1 gói (có debounce 500 ms).
- **Counter payload**: dễ nhận biết gói nào là gói nào ở phía thu.
- **LED feedback**: LED TX sáng trong quá trình phát.

## Cấu hình (trong `src/app_tx.h`)

| Tham số | Mặc định | Ý nghĩa |
|---|---|---|
| `RF_FREQ_IN_HZ` | `868100000` | Tần số phát (868.1 MHz) |
| `LORA_SYNCWORD` | `0x34` | Sync word: 0x34 = public, 0x12 = private P2P |
| `LORA_SPREADING_FACTOR` | `RAL_LORA_SF7` | Spreading factor |
| `LORA_BANDWIDTH` | `RAL_LORA_BW_125_KHZ` | Băng thông |
| `LORA_CODING_RATE` | `RAL_LORA_CR_4_5` | Coding rate |
| `LORA_IQ` | `true` | Đảo IQ |
| `LORA_CRC` | `false` | Bật/tắt CRC |
| `LORA_PREAMBLE_LENGTH` | `255` | Độ dài preamble |
| `TX_OUTPUT_POWER_DBM` | `14` | Công suất phát |
| `PAYLOAD_SIZE` | `8` | Kích thước payload |

> ⚠️ Các tham số này **phải khớp với bên thu**. Mặc định được đặt giống sample CAD
> (`application/samples/usp/rac/cad`) để một thiết bị chạy CAD (chế độ `CAD_RX`) có thể bắt gói này.

## Build

```bash
cd /home/dashtrad/Documents/lora_cad_fork

west build --pristine \
  --board xiao_nrf54l15/nrf54l15/cpuapp \
  --shield semtech_wio_lr2021 \
  application/samples/usp/rac/tx_button
```

## Nạp & chạy

```bash
west flash --runner pyocd
```

Mở console (115200 8N1) rồi bấm nút user:

```
[00:00:01.000,000] <inf> tx_button: ===== LoRa TX (button) example =====
[00:00:01.100,000] <inf> tx_button: TX initialized - press button to send a packet
[00:00:05.200,000] <inf> tx_button: Button pushed
[00:00:05.300,000] <inf> tx_button: Button launched TX
[00:00:05.300,000] <inf> tx_button: TX scheduled (counter=0, 8 bytes)
[00:00:05.400,000] <inf> tx_button: TX done #0 (payload: 54 58 00 ...)
```

- `54 58 00` = `'T' 'X' <counter=0>`.
- Mỗi lần bấm tiếp, counter tăng dần (00, 01, 02, …).
