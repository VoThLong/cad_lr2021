# Clone & Build từ đầu (máy khác)

Tài liệu này dành cho **người khác clone repo này về** và build lại từ con số 0.

## 0. Vì sao chỉ cần clone 1 repo?

Fork này là một **west workspace**. Repo này (`application`, fork của
[`Lora-net/usp_zephyr`](https://github.com/Lora-net/usp_zephyr)) đóng vai trò **manifest repo**:
nó chứa file `west.yml` + 2 sample. Mọi thứ còn lại (`zephyr`, `usp`, `cmsis`, ...)
được `west update` kéo về theo đúng revision đã ghim trong `west.yml`.

```
application/west.yml
├── zephyr  v4.4.0        (từ github.com/zephyrproject-rtos/zephyr)
│   └── import name-allowlist: cmsis, cmsis_6, hal_nordic, lora-basics-modem
├── usp     v1.2.1        (từ github.com/Lora-net/usp)
└── self: path: application
```

→ Người khác **chỉ cần clone repo `application`** rồi chạy `west update`.

## 1. Chuẩn bị trên máy mới

| Thành phần | Ghi chú |
|---|---|
| Python ≥ 3.10 | |
| `west` | `pip install west` |
| Zephyr SDK 0.17.0 (hoặc 1.0.1) | tải ở https://github.com/zephyrproject-rtos/sdk-ng/releases, giải nén |
| `cmake`, `ninja`, `dtc` | `dtc` = `device-tree-compiler` |
| `pyocd` | để flash board XIAO (`pip install pyocd`) |

### 1.1. Cài Python + west trước (bắt buộc!)

Không có `west` thì **không chạy được `west init`/`west update`/`west build`**.
Nên thứ tự bắt buộc là: **cài Python → cài west → SDK → rồi mới `west init`**.
Nên dùng venv để không bẩn Python hệ thống:

```bash
python3 -m venv ~/zephyr-venv
source ~/zephyr-venv/bin/activate     # mỗi terminal mới
pip install west
west --version                        # kiểm tra
```

> Trên máy hiện tại, `west` đã có sẵn ở `~/.local/bin/west` (chạy bằng
> system Python), nên không cần venv.

Sau khi `west update` xong, **bắt buộc** cài Python deps của Zephyr — thiếu sẽ báo
`Missing jsonschema dependency` khi build:

```bash
# đủ để build (nhẹ, khuyến nghị)
pip install -r zephyr/scripts/requirements-base.txt

# hoặc bản đầy đủ (nặng: kéo thêm spsdk, plotly, Pillow, PyGithub...)
# pip install -r zephyr/scripts/requirements.txt
```

> Phải cài vào **đúng venv mà `west build` dùng** (`-DWEST_PYTHON=...`), không phải
> system Python.

## 2. Remote (đã thiết lập sẵn)

Repo đã được đẩy lên GitHub tại **https://github.com/VoThLong/cad_lr2021**:

```
origin    git@github.com:VoThLong/cad_lr2021.git          ← fork của bạn
upstream  https://github.com/Lora-net/usp_zephyr.git      ← repo gốc Semtech
```

Nhánh `main` đã chứa manifest tối giản + 2 sample, nên người khác **không cần** `--mr`.

## 3. Người khác clone & build

> **`west init -m <url>` chính là `git clone`** — nó clone manifest repo về
> (`application/`) rồi tạo workspace `.west/`. Đây **không phải** lệnh thay thế
> clone, mà là clone + khởi tạo workspace trong 1 bước. Bản thân `west` phải
> được cài trước (mục 1.1).
>
> `git clone` một mình **không đủ**: nó chỉ cho repo `application` (~8 MB),
> chưa có `zephyr`, `usp`, `modules/`. `west update` mới kéo các repo đó.

```bash
# 1) tạo workspace từ manifest repo (west tự git clone)
west init -m https://github.com/VoThLong/cad_lr2021.git lora_ws
cd lora_ws

# 2) kéo zephyr + usp + các module được allowlist
west update
```

Sau `west update`, cây thư mục sẽ là:

```
lora_ws/
├── application/                        ← manifest repo (chứa sample + west.yml)
├── zephyr/                             ← v4.4.0
├── modules/
│   ├── lib/usp/                        ← v1.2.1
│   ├── lib/lora-basics-modem/
│   └── hal/{cmsis, cmsis_6, nordic}
└── .west/
```

Cấu hình môi trường rồi build:

```bash
export ZEPHYR_TOOLCHAIN_VARIANT=zephyr
export ZEPHYR_SDK_INSTALL_DIR=/duong/dan/zephyr-sdk-1.0.1

# CAD
west build --pristine \
  --board xiao_nrf54l15/nrf54l15/cpuapp \
  --shield semtech_wio_lr2021 \
  application/samples/usp/rac/cad

# TX (nút nhấn → phát)
west build --pristine \
  --board xiao_nrf54l15/nrf54l15/cpuapp \
  --shield semtech_wio_lr2021 \
  application/samples/usp/rac/tx_button

# UPLINK (LoRaWAN join + gửi định kỳ) — dùng -d để không đè build/
west build -d build_uplink --pristine \
  --board xiao_nrf54l15/nrf54l15/cpuapp \
  --shield semtech_wio_lr2021 \
  application/samples/usp/lbm/periodical_uplink
```

Flash:

```bash
west flash --runner pyocd                  # CAD / TX
west flash -d build_uplink --runner pyocd  # UPLINK
```

### 3.1. LoRaWAN uplink: cần credentials thật

`periodical_uplink` build được **ngay** với manifest tối giản (đã kiểm chứng:
278/278 target, FLASH 14.86%, RAM 14.77%), nhưng để **join + gửi uplink thật**
phải sửa [`samples/usp/lbm/periodical_uplink/boards/user_keys.overlay`](samples/usp/lbm/periodical_uplink/boards/user_keys.overlay)
— hiện **toàn `0x00`**:

```dts
user-lorawan-device-eui = <0x...>;
user-lorawan-join-eui   = <0x...>;
user-lorawan-app-key    = <0x...>;   // 16 byte
user-lorawan-region     = "EU_868";
```

File này được `#include` tự động từ overlay board, nên sửa xong build lại là ăn.
Ngoài ra cần **gateway LoRaWAN** phủ sóng + **network server** (TTN/ChirpStack)
đã đăng ký device với DevEUI/AppKey tương ứng.

Đổi chu kỳ gửi (mặc định 60 s):

```bash
-- -DEXTRA_CFLAGS="-DPERIODICAL_UPLINK_DELAY_S=30"
```

## 4. Cách khác: `git clone` tay rồi mới init

Nếu bạn muốn tự `git clone` (thay vì để `west init -m` clone hộ):

```bash
git clone https://github.com/VoThLong/cad_lr2021.git application
west init -l application     # tạo workspace dùng manifest local (vẫn cần west)
west update                  # kéo zephyr + usp + modules
```

→ Vẫn phải có `west` (mục 1.1). `west init -l` chỉ khác ở chỗ **dùng repo
local** thay vì clone từ URL.

## 5. Ghi chú quan trọng

- `west.yml` ghim `zephyr v4.4.0` và `usp v1.2.1` → build lặp lại được.
- `import: name-allowlist` chỉ kéo 4 module cần thiết
  (`cmsis`, `cmsis_6`, `hal_nordic`, `lora-basics-modem`) thay vì ~70 module.
  Riêng `lora-basics-modem` cũng là stack LoRaWAN, nên **uplink sample build được luôn**.
- Cả 3 sample (CAD, TX, UPLINK) chỉ dùng đúng 5 module con:
  `cmsis`, `cmsis_6`, `hal_nordic`, `lora-basics-modem`, `usp` — đều có trong manifest.
- Board `xiao_nrf54l15` nằm trong **zephyr upstream** (v4.4.0) → không cần copy.
- Shield `semtech_wio_lr2021` nằm trong `application/boards/shields/semtech_wio_lr20xx/`.
- **Không cần fork `usp`**: module `usp` v1.2.1 lấy nguyên từ upstream, không sửa gì.
- `west init -m` sẽ clone kèm **toàn bộ history** của zephyr (vài GB). Muốn nhẹ thì
  `git clone --depth 1 --branch v4.4.0` thủ công, nhưng phải đúng tag.

## 6. Troubleshooting

| Lỗi | Cách xử lý |
|---|---|
| `manifest-rev` không tồn tại | Đừng copy tay `zephyr/` thiếu `.git`; chạy lại `west update` trên cây có `.git` đầy đủ |
| `Missing jsonschema dependency` | venv thiếu deps: `pip install -r zephyr/scripts/requirements-base.txt` (hoặc `pip install jsonschema`), nhớ activate đúng venv |
| `dtc not found` | `sudo apt install device-tree-compiler` |
| pyocd không thấy board | `pip install pyocd`, thêm udev rules trong `zephyr/boards/seeed/xiao_nrf54l15/support/` |
| `west: command not found` | `pip install west` (hoặc `pipx install west`) |
