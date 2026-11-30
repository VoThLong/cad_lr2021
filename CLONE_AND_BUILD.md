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

Sau khi `west update` xong, cài thêm Python deps của Zephyr:

```bash
pip install -r zephyr/scripts/requirements.txt
```

## 2. Đưa repo lên remote (làm 1 lần, phía người tạo fork)

Hiện `origin` trỏ về Semtech (không có quyền push). Fork repo trên GitHub/GitLab rồi:

```bash
cd application

# thêm remote của bạn (ví dụ GitHub)
git remote add mine git@github.com:<ban>/usp_zephyr.git

# đẩy nhánh chứa sample + manifest tối giản
git push mine feature/cad-tx
```

> Nếu muốn người khác không phải nhớ `--mr`, hãy merge `feature/cad-tx` vào `main` rồi push `main`.

## 3. Người khác clone & build

```bash
# 1) tạo workspace từ manifest repo
west init -m https://github.com/<ban>/usp_zephyr.git --mr feature/cad-tx lora_ws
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
```

Flash:

```bash
west flash --runner pyocd
```

## 4. Cách khác: đã có workspace sẵn

Nếu đã clone repo về thư mục `application/` rồi:

```bash
git clone https://github.com/<ban>/usp_zephyr.git application
west init -l application     # tạo workspace dùng manifest local
west update
```

## 5. Ghi chú quan trọng

- `west.yml` ghim `zephyr v4.4.0` và `usp v1.2.1` → build lặp lại được.
- `import: name-allowlist` chỉ kéo 4 module cần thiết
  (`cmsis`, `cmsis_6`, `hal_nordic`, `lora-basics-modem`) thay vì ~70 module.
- Board `xiao_nrf54l15` nằm trong **zephyr upstream** (v4.4.0) → không cần copy.
- Shield `semtech_wio_lr2021` nằm trong `application/boards/shields/semtech_wio_lr20xx/`.
- **Không cần fork `usp`**: module `usp` v1.2.1 lấy nguyên từ upstream, không sửa gì.
- `west init -m` sẽ clone kèm **toàn bộ history** của zephyr (vài GB). Muốn nhẹ thì
  `git clone --depth 1 --branch v4.4.0` thủ công, nhưng phải đúng tag.

## 6. Troubleshooting

| Lỗi | Cách xử lý |
|---|---|
| `manifest-rev` không tồn tại | Đừng copy tay `zephyr/` thiếu `.git`; chạy lại `west update` trên cây có `.git` đầy đủ |
| `dtc not found` | `sudo apt install device-tree-compiler` |
| pyocd không thấy board | `pip install pyocd`, thêm udev rules trong `zephyr/boards/seeed/xiao_nrf54l15/support/` |
| `west: command not found` | `pip install west` (hoặc `pipx install west`) |
