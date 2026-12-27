# Báo Cáo Bài Tập Lớn Hệ Thống Nhúng: Game Pong 2 Người / Đấu Máy trên STM32F429I-DISC1

## 1. Thành viên

| STT | Họ và tên | MSSV |
| :---: | :--- | :---: |
| 1 | **Đào Huy Hoàng** | `202400045` |
| 2 | **Nguyễn Ngọc Trung** | `20230074` |
| 3 | **Tạ Đình Tâm** | `202400071` |
| 4 | **Nguyễn Danh Thái** | `202400072` |

---

## 2. Chi tiết

### 2.1. Kiến trúc hệ thống, Build & Tích hợp
- Thiết kế kiến trúc firmware phân lớp dựa trên **STM32CubeF4 HAL + BSP** (không phụ thuộc TouchGFX/FreeRTOS).
- Cấu hình xung nhịp hệ thống **180 MHz** (HSE 8 MHz + PLL + PWR Over-Drive, Flash 5 Wait States, APB1 = 45 MHz, APB2 = 90 MHz) và module HAL trong `Core/Inc/stm32f4xx_hal_conf.h`, `Core/Src/main.c`.
- Xây dựng hệ thống biên dịch chéo bằng **CMake + Ninja + `arm-none-eabi-gcc`** (`CMakeLists.txt`, `CMakePresets.json`, `cmake/arm-none-eabi-gcc.cmake`, `linker/stm32f429zitx.ld`) tự động sinh mã nhị phân `.bin` và nạp qua **`st-flash`**.
- Thiết lập vòng lặp chính chu kỳ 20 ms (50 FPS), tích hợp toàn bộ module và kiểm thử tổng thể trên kit thật.

### 2.2. Đồ họa LCD & Chống nháy Double-Buffering
- Tích hợp và cấu hình màn hình TFT **ILI9341 (240×320)** thông qua BSP (`LTDC`, `DMA2D`, `SPI5`, `SDRAM`).
- Thiết kế cơ chế **Double-Buffering** sử dụng 2 vùng nhớ framebuffer trên SDRAM (`0xD0000000` và `0xD0050000`), vẽ vào layer ẩn rồi chuyển đổi đồng bộ theo **Vertical Blanking** (`LCD_RELOAD_VERTICAL_BLANKING`) nhằm loại bỏ hoàn toàn hiện tượng nhấp nháy và xé hình.
- Thiết kế toàn bộ giao diện hiển thị trong `Core/Src/pong.c` (`draw_menu`, `draw_arena`, `draw_game_over`): màn hình chọn chế độ (`"2 NGUOI"`, `"DAU MAY"`), sân đấu với vạch giữa, tỷ số hai bên, thông báo ghi điểm và màn hình kết thúc.

### 2.3. Biến trở (`ADC1` + `DMA2`) & Cảm ứng (`STMPE811`)
- Thiết kế và đấu nối phần cứng 2 biến trở xoay vào chân `PC3` (`ADC1_IN13`) và `PA5` (`ADC1_IN5`) sử dụng nguồn **3V** an toàn cho chân ADC.
- Cấu hình `ADC1` (12-bit, Scan Mode, Continuous, Sampling Time 144 cycles) kết hợp `DMA2 Stream 0 Channel 0` (Circular, Half-word, Continuous Requests) trong `Core/Src/stm32f4xx_hal_msp.c`, `Core/Src/stm32f4xx_it.c` và `Core/Src/main.c`.
- Xây dựng module `Core/Inc/input.h`, `Core/Src/input.c`: bộ lọc thông thấp bậc 1 (`alpha = 0.25`) giúp vợt di chuyển mượt không giật; đọc cảm ứng `STMPE811` qua `I2C3` kèm thuật toán bắt cạnh lên và chống dội 150 ms.

### 2.4. Logic Game Pong, AI & Motor rung
- Đấu nối phần cứng 2 module motor rung vào `PE2` và `PE3`.
- Xây dựng module `Core/Inc/motor.h`, `Core/Src/motor.c`: khởi tạo kéo `PE2`, `PE3` xuống mức `0` ngay khi khởi động để tránh rung ngoài ý muốn; điều khiển rung **không chặn (non-blocking)** bằng `HAL_GetTick()` (80 ms khi bóng chạm vợt tương ứng, 300 ms cho motor bên đối thủ khi ghi điểm).
- Xây dựng máy trạng thái game (`STATE_MENU`, `STATE_PLAYING`, `STATE_SCORED`, `STATE_GAME_OVER`), vật lý di chuyển bóng, tính góc phản xạ theo vị trí chạm vợt, tăng tốc bóng mỗi lượt đánh (+5%, tối đa 6 px/tick), luật thắng 5 điểm và thuật toán vợt máy (`AI_MAX_SPEED = 2.2 px/tick`) trong `Core/Inc/pong.h`, `Core/Src/pong.c`.

---

## 3. Giới thiệu đề tài & Yêu cầu hệ thống

Đề tài xây dựng trò chơi **Pong** chạy độc lập trên kit **STM32F429I-DISC1** đáp ứng các yêu cầu:

| Hạng mục | Giải pháp triển khai |
| :--- | :--- |
| Điều khiển vợt | 2 biến trở xoay đọc liên tục bằng `ADC1` + `DMA2` (0–4095) |
| Hiển thị đồ họa | Màn hình TFT cảm ứng 240×320 (`ILI9341`) tích hợp sẵn trên board, chạy qua `LTDC` + `DMA2D` + `SDRAM` |
| Phản hồi khi chạm bóng / ghi điểm | 2 module motor rung (`PE2`, `PE3`) thay còi, điều khiển không chặn |
| Chọn chế độ chơi | Giao diện cảm ứng (`STMPE811` qua `I2C3`) với 2 nút **`2 NGUOI`** và **`DAU MAY`** |

---

## 4. Thiết kế phần cứng & Sơ đồ kết nối

- **Kit phát triển**: `STM32F429I-DISC1` (mã mạch `MB1075E`), vi điều khiển `STM32F429ZIT6` (ARM Cortex-M4F, 2 MB Flash, 192 KB SRAM + 64 KB CCMRAM, 180 MHz).
- **Nạp firmware**: Cổng mini-USB **ST-LINK** trên board.

### Sơ đồ chân (Pinout)

| Linh kiện | Chân MCU | Cấu hình phần mềm | Ghi chú |
| :--- | :---: | :--- | :--- |
| Biến trở 1 (Người 1 — vợt dưới) | `PC3` | `ADC1_IN13` (Rank 1, 144 cycles) | Cấp **3V** (tuyệt đối không cấp 5V) |
| Biến trở 2 (Người 2 — vợt trên) | `PA5` | `ADC1_IN5` (Rank 2, 144 cycles) | Cấp **3V** (tuyệt đối không cấp 5V) |
| Motor rung 1 (Người 1) | `PE2` | GPIO Output Push-Pull | Mức `0` ngay khi boot, mức `1` = rung (module cấp 5V) |
| Motor rung 2 (Người 2 / Máy) | `PE3` | GPIO Output Push-Pull | Mức `0` ngay khi boot, mức `1` = rung (module cấp 5V) |
| LED trạng thái | `PG13` / `PG14` | BSP `LED3` (Xanh) / `LED4` (Đỏ) | Xanh sáng = khởi tạo OK; Đỏ sáng = lỗi khởi tạo |
| Màn hình & SDRAM | `LTDC` / `SPI5` / `FMC` | Khởi tạo tự động qua BSP | Không dùng lại các chân bị LCD/SDRAM chiếm |
| Cảm ứng `STMPE811` | `I2C3` | Khởi tạo tự động qua BSP | Đọc tọa độ chạm `(X, Y)` |

---

## 5. Kiến trúc phần mềm & Thiết kế chi tiết

### 5.1. Cấu trúc thư mục mã nguồn

```text
Embedded_System_Assignment/
├── CMakeLists.txt               # Cấu hình build HAL+BSP+App -> .elf, .bin, .hex + target st-flash
├── CMakePresets.json            # Preset build Debug & Release (Ninja)
├── cmake/
│   └── arm-none-eabi-gcc.cmake  # Toolchain biên dịch chéo ARM Cortex-M4F
├── linker/
│   └── stm32f429zitx.ld         # Linker script STM32F429ZIT6 (2 MB Flash, 192 KB SRAM)
├── Core/
│   ├── Inc/
│   │   ├── main.h               # Định nghĩa chân phần cứng & handle ngoại vi
│   │   ├── stm32f4xx_hal_conf.h # Bật các module HAL cần thiết (LTDC, DMA2D, SDRAM, ADC, DMA...)
│   │   ├── stm32f4xx_it.h       # Khai báo các trình phục vụ ngắt
│   │   ├── motor.h              # Giao diện điều khiển motor rung
│   │   ├── input.h              # Giao diện đọc biến trở & cảm ứng
│   │   └── pong.h               # Giao diện máy trạng thái & thông số game Pong
│   └── Src/
│       ├── main.c               # Clock 180 MHz, khởi tạo BSP/DMA/ADC, vòng lặp 20 ms
│       ├── stm32f4xx_hal_msp.c  # Cấu hình chân analog PC3/PA5 và DMA2 Stream 0
│       ├── stm32f4xx_it.c       # SysTick_Handler, DMA2_Stream0_IRQHandler, Fault handlers
│       ├── syscalls.c           # Stub hệ thống cho newlib-nano
│       ├── motor.c              # Motor_Init, Motor_Buzz, Motor_Update (non-blocking)
│       ├── input.c              # Lọc nhiễu biến trở & bắt cạnh lên cảm ứng
│       └── pong.c               # Logic Pong, AI & đồ họa double-buffer SDRAM
├── Drivers/                     # STM32CubeF4 CMSIS, HAL, BSP (STM32F429I-Discovery, ili9341, stmpe811)
└── Utilities/Fonts/             # Bộ font ASCII (Font8 .. Font24)
```

### 5.2. Máy trạng thái trò chơi (FSM)

```mermaid
stateDiagram-v2
    [*] --> STATE_MENU
    STATE_MENU --> STATE_PLAYING : Cham nut "2 NGUOI" hoac "DAU MAY"
    STATE_PLAYING --> STATE_SCORED : Bong lot canh tren / duoi (+1 diem, rung motor ben doi thu 300 ms)
    STATE_SCORED --> STATE_PLAYING : Sau 1 giay (chua du 5 diem)
    STATE_SCORED --> STATE_GAME_OVER : Sau 1 giay (co ben du 5 diem)
    STATE_GAME_OVER --> STATE_MENU : Cham man hinh
```

### 5.3. Thông số kỹ thuật game
- **Kích thước hiển thị**: Dọc `240 × 320 px` (gốc tọa độ góc trên bên trái).
- **Vợt**: `50 × 6 px`; vợt trên (`P2` / `MAY`) tại `Y = 10`, vợt dưới (`P1`) tại `Y = 304`.
- **Bóng**: `8 × 8 px`; tốc độ ban đầu `vy = ±3.0 px/tick`, tăng `+5%` mỗi lần chạm vợt (tối đa `6.0 px/tick`), vận tốc ngang `vx = hit × 3.0` phụ thuộc vị trí chạm trên mặt vợt.
- **Vợt máy (AI)**: Bám theo tâm bóng với vận tốc giới hạn `2.2 px/tick` giúp người chơi có thể đánh bại bằng các cú đánh góc xiên.
- **Chu kỳ cập nhật**: `20 ms` (`50 Hz`), kết hợp `Motor_Update()` chạy liên tục để đảm bảo thời gian rung chính xác `80 ms` (chạm vợt) và `300 ms` (ghi điểm) không gây khựng khung hình.

---

## 6. Hướng dẫn biên dịch (Build) và Nạp firmware (`st-flash`)

### 6.1. Công cụ yêu cầu
- `arm-none-eabi-gcc` (kèm `arm-none-eabi-newlib`)
- `cmake` (>= 3.22) và `ninja`
- `st-flash` (gói `stlink` / `stlink-tools`)

### 6.2. Biên dịch tạo file `.bin`

```bash
# Cấu hình và build bản Release (-O2, khuyên dùng khi chạy trên mạch thật)
cmake --preset release
cmake --build --preset release

# Hoặc build bản Debug (-Og -g3, dùng khi debug bằng GDB/OpenOCD)
cmake --preset debug
cmake --build --preset debug
```

File nhị phân đầu ra:
- `build/release/stm32f429i_pong.bin`
- `build/debug/stm32f429i_pong.bin`

### 6.3. Nạp firmware vào mạch bằng `st-flash`

Cắm cáp mini-USB vào cổng **ST-LINK** trên kit STM32F429I-DISC1, sau đó chạy:

```bash
# Cách 1: Nạp qua CMake target (tự động build lại nếu có thay đổi rồi gọi st-flash)
cmake --build build/release --target flash

# Cách 2: Gọi trực tiếp st-flash
st-flash --reset write build/release/stm32f429i_pong.bin 0x08000000
```

### 6.4. Kết quả biên dịch & Tài nguyên sử dụng
Kết quả build thực tế bản **Release** (`arm-none-eabi-gcc 16.2.0`, `-O2`):
- **FLASH**: `41,692 B` / `2 MB` (**1.99%**)
- **RAM**: `7,728 B` / `192 KB` (**3.93%**, đã bao gồm 2 KB heap + 4 KB stack)
- **Cảnh báo biên dịch**: `0` lỗi, `0` cảnh báo.

### 6.5. Hiệu chỉnh nhanh khi lắp mạch thực tế
- Nếu vặn biến trở nhưng vợt di chuyển ngược chiều: đổi `POT1_INVERT` hoặc `POT2_INVERT` từ `0` sang `1` trong `Core/Inc/input.h`.
- Nếu trục `Y` của cảm ứng bị ngược: đổi `TS_INVERT_Y` từ `0` sang `1` trong `Core/Inc/input.h` (hoặc điều chỉnh macro `USE_STM32F429I_DISCOVERY_REVD` trong `CMakeLists.txt`).

---
