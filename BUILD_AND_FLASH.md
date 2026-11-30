# Build & Flash Guide (3 sample)

File này được đẩy kèm repo nên `west init` sẽ kéo về cùng `application/`.
Để dựng workspace từ đầu, xem [`CLONE_AND_BUILD.md`](CLONE_AND_BUILD.md).

Bản fork này chứa **3 sample**, build bằng lệnh `west` trực tiếp (không dùng script):
2 sample **raw-LoRa P2P** + 1 sample **LoRaWAN uplink**.

| Sample | Chức năng | Đường dẫn (từ gốc workspace) |
|---|---|---|
| **CAD** | Phát hiện hoạt động kênh (Channel Activity Detection) | `application/samples/usp/rac/cad` |
| **TX (button)** | Ấn nút → phát 1 gói LoRa | `application/samples/usp/rac/tx_button` |
| **UPLINK** | LoRaWAN join + gửi uplink định kỳ (60 s) | `application/samples/usp/lbm/periodical_uplink` |

## 1. Môi trường

```bash
export ZEPHYR_TOOLCHAIN_VARIANT=zephyr
export ZEPHYR_SDK_INSTALL_DIR=/duong/dan/zephyr-sdk-1.0.1
```

(Đã là workspace thì `cd` vào gốc workspace trước khi build.)

> **Bắt buộc 1 lần:** cài Python deps của Zephyr vào **đúng venv mà `west build`
> dùng**, nếu không sẽ lỗi `Missing jsonschema dependency`:
>
> ```bash
> pip install -r zephyr/scripts/requirements-base.txt
> ```

## 2. Build

### 2.1. TX (button) — phát gói LoRa

```bash
west build --pristine \
  --board xiao_nrf54l15/nrf54l15/cpuapp \
  --shield semtech_wio_lr2021 \
  application/samples/usp/rac/tx_button
```

### 2.2. CAD — phát hiện kênh

```bash
west build --pristine \
  --board xiao_nrf54l15/nrf54l15/cpuapp \
  --shield semtech_wio_lr2021 \
  application/samples/usp/rac/cad
```

### 2.3. UPLINK — LoRaWAN (join + gửi định kỳ)

```bash
west build -d build_uplink --pristine \
  --board xiao_nrf54l15/nrf54l15/cpuapp \
  --shield semtech_wio_lr2021 \
  application/samples/usp/lbm/periodical_uplink
```

> `-d build_uplink` để không đè lên `build/` của CAD/TX. Flash cũng phải truyền `-d build_uplink`.

## 3. Flash

```bash
west flash --runner pyocd                  # CAD / TX
west flash -d build_uplink --runner pyocd  # UPLINK
```

Hoặc nạp thủ công:

```bash
build/zephyr/zephyr.hex          # CAD / TX  (Intel HEX)
build/zephyr/zephyr.bin          # CAD / TX  (binary)
build_uplink/zephyr/zephyr.hex   # UPLINK
build_uplink/zephyr/zephyr.bin   # UPLINK
```

Mở console UART `115200 8N1` để xem log.

## 4. Tùy chọn

```bash
# Board khác: nrf54l15dk, nrf52840dk, nucleo_l476rg, nucleo_u575zi_q
--board nrf54l15dk/nrf54l15/cpuapp

# Shield khác trong họ LR20xx: semtech_wio_lr2012 / semtech_wio_lr2022
--shield semtech_wio_lr2012

# Chế độ CAD (chỉ sample cad):
#   RAL_LORA_CAD_ONLY | RAL_LORA_CAD_RX | RAL_LORA_CAD_LBT
-- -DEXTRA_CFLAGS="-DTYPE_OF_CAD=RAL_LORA_CAD_LBT"

# UPLINK: đổi chu kỳ gửi (giây, mặc định 60)
-- -DEXTRA_CFLAGS="-DPERIODICAL_UPLINK_DELAY_S=30"
```

## 5. Kết quả build mẫu (đã kiểm chứng)

| Sample | FLASH | RAM |
|---|---|---|
| CAD | 7.41% | 12.10% |
| TX (button) | 7.35% | 12.00% |
| UPLINK (LoRaWAN) | 14.86% | 14.77% |

Cả 3 sample build offline trong fork, không trỏ ra ngoài workspace. Cả 3 chỉ dùng
đúng 5 module con: `cmsis`, `cmsis_6`, `hal_nordic`, `lora-basics-modem`, `usp` —
tất cả đều có trong `west.yml` tối giản nên clone mới bằng `west update` cũng build được.

## 6. UPLINK: credentials (bắt buộc để join thật)

Build được **không** có nghĩa là join được. Sửa
[`samples/usp/lbm/periodical_uplink/boards/user_keys.overlay`](samples/usp/lbm/periodical_uplink/boards/user_keys.overlay)
— hiện **toàn `0x00`**:

```dts
user-lorawan-device-eui = <0x...>;
user-lorawan-join-eui   = <0x...>;
user-lorawan-app-key    = <0x...>;   // 16 byte
user-lorawan-region     = "EU_868";
```

File này được `#include` tự động từ overlay board `xiao_nrf54l15_nrf54l15_cpuapp.overlay`.
Cần thêm **gateway LoRaWAN** phủ sóng + **network server** (TTN/ChirpStack) đã đăng ký device.
