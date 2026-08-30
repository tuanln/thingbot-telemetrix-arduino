# thingbot-telemetrix-arduino

> ### ⚠️ Đây là fork tham chiếu, không phải bản chạy
>
> Bản firmware chính của hệ NEO là **[`MEO-3/thingbot-telemetrix-arduino`](https://github.com/MEO-3/thingbot-telemetrix-arduino)** —
> đó là bản khớp mã lệnh với thư viện Python `thingbot-telemetrix` (`DC_WRITE=101`…`104`), cũng là
> thư viện mà [`ThingEdu/neo-code`](https://github.com/ThingEdu/neo-code) ghim (`TELEMETRIX_VERSION=2.2`).
>
> Fork này dùng mã lệnh **7/8/9/10** nên **không nói chuyện được** với thư viện đó. Giá trị của nó
> là bản vá byte speed có dấu + bộ host-test cho phần toán chiều quay — nên port sang MEO-3, vì
> bản MEO-3 vẫn mang đúng lỗi `byte speed` + `if (speed >= 0)` tính đến 12/08/2026.
>
> Một khác biệt nữa đáng biết: MEO-3 tra lệnh bằng `lookup_command` quét bảng id→hàm và trả
> `nullptr` nếu lệnh lạ; fork này index thẳng `command_table[command]` trên bảng 11 phần tử **không
> kiểm biên** (`src/main.cpp:137`) — gửi lệnh 101 vào đây là nhảy vào con trỏ hàm rác.

Firmware Telemetrix cho mạch **ThingBot** (ESP32-C3 + PCA9685) — lớp I/O của hệ NEO.
Máy tính (NEO One / PC) giữ toàn bộ phần "trí tuệ"; mạch này chỉ nhận lệnh qua USB Serial
rồi xuất PWM ra động cơ, servo, còi, đèn.

```
NEO One (Python)  ──USB Serial 115200, giao thức Telemetrix──▶  ThingBot (ESP32-C3)
                                                                     │ I2C
                                                                     ▼
                                                      PCA9685 (PWM 16 kênh, 12-bit)
                                                      4 động cơ DC · 5 servo · còi · 2 đèn
```

Dùng bởi [NeoClaw](https://github.com/tuanln/NeoClaw) (robot ClawBot),
[NeoRace](https://github.com/tuanln/NeoRace), NEO Arcade và các app NEO khác qua thư viện
Python `thingbot-telemetrix`.

## Nạp firmware

```bash
pio run                  # build
pio run --target upload  # nạp qua USB-C
pio device monitor       # 115200 baud
```

Board: `esp32-c3-devkitm-1`. Lệnh mở rộng của ThingBot bật bằng `#define THINGBOT_EXTENDED 1`
trong `src/main.cpp` (mặc định bật).

## Giao thức

Telemetrix gốc: mỗi gói là `[độ_dài, mã_lệnh, tham_số...]`. Bốn lệnh mở rộng của ThingBot:

| Mã | Lệnh | Payload | Ghi chú |
|---:|---|---|---|
| 7 | `DC_WRITE` | `[motor 1-4, speed_byte]` | `speed_byte` **có dấu** — xem bên dưới |
| 8 | `SERVO_WRITE` | `[servo 1-5, angle 0-180]` | map sang xung PCA9685 150..600 |
| 9 | `BUZZER_WRITE` | `[freq]` | 0 = tắt; thang duty 0..100 |
| 10 | `LED_WRITE` | `[led 1-2, state]` | khác 0 = sáng 100% |

Mã 0–6 là lệnh Telemetrix chuẩn (loopback, set pin mode, digital/analog read-write,
are-you-there).

### Byte speed có dấu

`speed_byte` là **mã hoá bù hai** của số có dấu −100..100: âm là lùi, 0 là dừng.
Giá trị 0..100 mã hoá ra chính nó, nên chiều tiến giống hệt giao thức cũ.

| Phía | Hàm |
|---|---|
| Python | `neoclaw.hardware.telemetrix_backend.encode_speed_byte` |
| Firmware | `tbmath::decodeSpeedByte` (`lib/ThingBotTelemetrixArduino/ThingBotMotorMath.h`) |

> **Mạch nạp firmware trước 30/08/2026 phải nạp lại.** Bản cũ đọc byte này là `uint8_t` rồi kiểm
> tra `if (speed >= 0)` — luôn đúng với kiểu không dấu, nên nhánh đảo chiều là mã chết: firmware tự
> nó không bao giờ lùi được, bất kể client gửi gì. Triệu chứng dễ bỏ sót: thử `forward()` thì vẫn
> bình thường.
>
> Client nào tự mask số âm thành byte 0..255 còn gặp lỗi thứ hai: `map()` của Arduino không kẹp
> dải nên 196 → 8026, vượt thanh ghi 12-bit của PCA9685 → bánh chạy tới với duty không xác định.
> Nay đã kẹp trong `speedToDuty`.

## Sơ đồ kênh PCA9685 (ThingBot v1)

| Nhóm | Kênh |
|---|---|
| M1 | 2 / 3 (A/B) |
| M2 | 4 / 5 |
| M3 | 7 / 8 |
| M4 | 1 / 0 |
| S1…S5 | 12, 11, 10, 9, 8 |
| Còi | 14 |
| Đèn 1 / Đèn 2 | 15 / 13 |
| Công tắc SW3 | GPIO 3 của ESP32-C3 (INPUT_PULLUP) |

⚠️ S5 (kênh 8) **trùng kênh với M3_B**. Board v1 vốn vậy — không dùng đồng thời cần gạt S5 và
chiều lùi của M3. Sửa map trong `ThingBotTelemetrixArduino.h` nếu board của bạn khác.

## Kiểm thử

Phần toán chiều quay tách khỏi Arduino nên chạy test được ngay trên máy, không cần mạch:

```bash
make -C host-tests     # 7 test, < 1 giây, chỉ cần trình biên dịch C++
```

`lib/ThingBotTelemetrixArduino/ThingBotMotorMath.h` là phần thuần logic (giải mã byte, chọn kênh
A/B, kẹp duty trong dải 12-bit); `ThingBotTelemetrixArduino.cpp` chỉ còn phần đẩy PWM.

Nghiệm thu trên mạch thật nằm ở phía NeoClaw:

```bash
export THINGBOT_PORT=/dev/cu.usbmodem1101   # macOS; /dev/ttyUSB0 trên Linux
pytest -m hardware                          # trong repo NeoClaw
python examples/verify_reverse.py           # 10 vòng tiến/lùi từng bánh
```

## Cấu trúc

```
src/main.cpp                                  # vòng lặp Telemetrix + bảng lệnh
lib/ThingBotTelemetrixArduino/
├── ThingBotTelemetrixArduino.h/.cpp          # lớp bọc PCA9685 (DC, servo, còi, đèn)
└── ThingBotMotorMath.h                       # toán thuần, host-testable
host-tests/                                   # test trên máy: make -C host-tests
```

## Giấy phép

MIT.
