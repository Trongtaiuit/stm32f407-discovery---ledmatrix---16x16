# LẬP TRÌNH LED RGB MA TRẬN 16×16 WS2812B ĐIỀU KHIỂN BẰNG NÚT NHẤN

| | |
|---|---|
| **Đồ án môn** | Vi xử lý – Vi điều khiển |
| **Trường** | Đại học Công nghệ Thông tin – ĐHQG TP.HCM |
| **GVHD** | Trần Ngọc Đức |

**Nhóm thực hiện:**

| Họ tên | MSSV |
|---|---|
| Võ Thái Duy | 23520398 |
| Đỗ Trọng Tài | 23521369 |
| Nguyễn Trường Kiệt | 23520814 |
| Thạch Nguyễn Vũ Duy | 23520387 |

---

## Mục lục

1. [Giới thiệu đề tài](#1-giới-thiệu-đề-tài)
2. [Thành phần phần cứng](#2-thành-phần-phần-cứng)
3. [Cấu hình ngoại vi STM32F407 (STM32CubeMX)](#3-cấu-hình-ngoại-vi-stm32f407-stm32cubemx)
4. [Kiến trúc phần mềm](#4-kiến-trúc-phần-mềm)
5. [Cấu trúc thư mục project](#5-cấu-trúc-thư-mục-project)
6. [Bảng tổng hợp ngắt & DMA](#6-bảng-tổng-hợp-ngắt--dma)
7. [Hạn chế hiện tại & hướng phát triển](#7-hạn-chế-hiện-tại--hướng-phát-triển)

---

## 1. GIỚI THIỆU ĐỀ TÀI

Đề tài thiết kế một bảng đèn LED RGB (NeoPixel WS2812B) kích thước **16×16 (256 LED)**, tạo các hiệu ứng ánh sáng "Light Show" và đồng bộ theo nhạc, sử dụng board **STM32F407-Discovery**.

Hệ thống có 4 nhóm chức năng chính:

1. **Màu đơn sắc** — hiển thị một màu cố định trên toàn bộ ma trận, chuyển đổi qua danh sách màu bằng nút nhấn.
2. **Hiệu ứng cầu vồng (Rainbow)** — nhiều biến thể chuyển động: fade toàn màn, cuộn màu, sóng sin, lan tỏa từ tâm, khối màu di chuyển.
3. **Đồng bộ âm nhạc (Music Visualization)** — đọc tín hiệu từ micro qua ADC, hiển thị hiệu ứng phổ tần giả lập theo biên độ âm thanh.
4. **Điều khiển bằng nút nhấn** — bật/tắt toàn hệ thống và đổi hiệu ứng qua 4 nút nhấn vật lý, có xử lý chống dội (debounce).

**Luồng hoạt động tổng quát:**

```
                    ┌──────────────────────────────────────────┐
 [4 nút nhấn] ────► │            STM32F407 Discovery           │
  (GPIO polling)    │                                          │
                    │  Button driver → biến trạng thái         │ PWM 800kHz + DMA
 [Micro MAX9814] ─► │  main loop → hàm hiệu ứng → LEDData[]    │ ────────────────► [Ma trận 16×16 WS2812B]
  (ADC1 + DMA)      │  WS2812_Send() mã hoá bit → pwmData[]    │      (PA8)
                    └──────────────────────────────────────────┘
```

---

## 2. THÀNH PHẦN PHẦN CỨNG

### 2.1. Danh sách linh kiện

| Thành phần | Mô tả |
|---|---|
| Vi điều khiển | STM32F407-Discovery (ARM Cortex-M4) |
| Dải LED | WS2812B, ma trận 16×16 = 256 LED, giao tiếp 1-Wire (chân DIN), timing chuẩn 800kHz |
| Nguồn LED | Adapter 5V ngoài (xem lưu ý nguồn ở mục 2.3) |
| Micro/Audio | Module MAX9814 (micro + khuếch đại tích hợp, có AGC) — đo biên độ âm thanh |
| Nút nhấn | 1 nút User B1 (xanh dương, có sẵn trên board) + 3 nút nhấn ngoài (module 4 chân) |

### 2.2. Sơ đồ kết nối tín hiệu

| Tín hiệu | Chân STM32 | Ngoại vi | Chức năng |
|---|---|---|---|
| WS2812 DIN | PA8 | TIM1_CH1 | Truyền dữ liệu PWM điều khiển LED |
| MAX9814 OUT | PC1 | ADC1_IN11 | Đọc tín hiệu âm thanh |
| Nút User | PA0 | GPIO Input | Bật/tắt toàn bộ LED |
| Nút 1 | PC6 | GPIO Input (pull-up) | Chuyển màu đơn sắc |
| Nút 2 | PC8 | GPIO Input (pull-up) | Chuyển hiệu ứng cầu vồng |
| Nút 3 | PC9 | GPIO Input (pull-up) | Bật/tắt đồng bộ âm nhạc |

> **Quy ước màu dây trong sơ đồ:** đỏ = nguồn dương (LED + MAX9814); đen/trắng = nguồn âm; tím = GND nút nhấn; xanh lá = tín hiệu PA8→DIN và OUT→PC1; cam/vàng/xanh dương = tín hiệu 3 nút ngoài. STM32 được cấp nguồn riêng qua cáp USB mini-B từ laptop.

### 2.3. Lưu ý về nguồn

- Mỗi LED WS2812B có thể tiêu thụ tới **60mA** khi sáng trắng tối đa → 256 LED tiêu thụ tối đa lý thuyết **~15,4A**. Vì vậy dải LED **bắt buộc dùng nguồn 5V ngoài**, không lấy nguồn từ board Discovery.
- Trong phần mềm, độ sáng được giới hạn ở mức thấp (0–45, xem mục 4.1) nên dòng thực tế nhỏ hơn nhiều so với worst-case.
- GND của nguồn LED, MAX9814 và board STM32 phải **nối chung** để tín hiệu DIN/ADC có mức tham chiếu đúng.

---

## 3. CẤU HÌNH NGOẠI VI STM32F407 (STM32CubeMX)

Dự án được sinh bởi STM32CubeMX (file `LED_WS2812.ioc`) cho chip STM32F407VGTx. Các ngoại vi được cấu hình như sau:

### 3.1. TIM1 — Phát xung PWM cho WS2812

- Kênh **TIM1_CH1 → PA8**.
- Prescaler = 0, Period = **90 − 1** (90 tick/chu kỳ PWM, tương ứng ~800kHz tùy clock hệ thống) → đúng chuẩn timing 1-Wire của WS2812B.
- Mỗi bit dữ liệu được mã hóa bằng **độ rộng xung**: bit `0` ≈ 1/3 chu kỳ (T0H ~0,4µs), bit `1` ≈ 2/3 chu kỳ (T1H ~0,8µs) — đây là cách WS2812B phân biệt bit 0/1 trên cùng một tần số xung.
- Dữ liệu được truyền bằng **DMA** (DMA2_Stream1, kênh 6, chế độ `DMA_NORMAL`) để giải phóng CPU trong lúc gửi dữ liệu LED.
- `HAL_TIM_PWM_PulseFinishedCallback()` được gọi khi DMA truyền xong → tắt DMA/PWM và đặt cờ hoàn thành `dataSentFlag`.

### 3.2. ADC1 — Đọc tín hiệu âm thanh

- Kênh **ADC1_IN11 → PC1**.
- Độ phân giải **12-bit**, chế độ Software Start.
- Dùng **DMA circular** (DMA2_Stream0) để liên tục lấy mẫu mà CPU không cần can thiệp từng lần đọc.

### 3.3. GPIO — Nút nhấn & LED trên board

- **PA0**: Input — nút User (bật/tắt LED).
- **PC6, PC8, PC9**: Input pull-up — 3 nút nhấn ngoài.
- **PD12–PD15 (LD3–LD6)**: 4 LED đơn có sẵn trên board Discovery (output, không liên quan WS2812).

### 3.4. Ngoại vi khác (CubeMX sinh mặc định, không dùng cho đề tài)

- **I2C1** (PB6/PB9), **SPI1** (PA5/6/7), **I2S3/SPI3** — phục vụ codec âm thanh / cảm biến gia tốc tích hợp sẵn trên board Discovery, được CubeMX sinh ra theo cấu hình mặc định của board.

---

## 4. KIẾN TRÚC PHẦN MỀM

Phần mềm chia thành các tầng rõ ràng:

```
main.c (logic điều khiển, vòng lặp chính)
  ├── Button.c/.h ......... driver nút nhấn (debounce, callback)
  ├── Hiệu ứng ............ màu đơn sắc / rainbow / music visualization
  └── Driver WS2812 ....... LEDData[] → mã hoá PWM → TIM1 + DMA → PA8
```

### 4.1. Driver điều khiển WS2812

| Thành phần | Vai trò |
|---|---|
| `LEDData[][]` | Bộ đệm màu — lưu giá trị RGB cho từng LED (256 LED) |
| `pwmData[(24 × MAX_LED) + 50]` | Bộ đệm PWM — mỗi LED cần 24 bit (8 bit × 3 kênh G/R/B); thêm **50 bit mức 0** cuối chuỗi làm tín hiệu reset (latch) để WS2812B nhận diện kết thúc khung |
| `Set_LED()` | Gán màu RGB cho 1 LED cụ thể trong buffer |
| `Set_Brightness()` | Điều chỉnh độ sáng (0–45): chuyển tuyến tính độ sáng → góc, rồi dùng `tan()` biến đổi phi tuyến để tăng độ tương phản ở vùng sáng thấp |
| `WS2812_Send()` | Mã hóa toàn bộ `LEDData` thành chuỗi xung PWM trong `pwmData`, rồi gửi qua TIM1 + DMA đến PA8 |
| `HAL_TIM_PWM_PulseFinishedCallback()` | Callback khi DMA truyền xong → dừng PWM/DMA, đặt `dataSentFlag = 1` |

### 4.2. Hiệu ứng màu đơn sắc

- `Effect_Color_Led(Led, Brightness, R, G, B)`: hàm lõi — gán màu + độ sáng cho toàn bộ 256 LED.
- Mỗi màu cố định là một hàm wrapper mỏng, ví dụ:

  ```c
  uint8_t Effect_RED(int Led, int Brightness) {
      return Effect_Color_Led(Led, Brightness, 255, 0, 0);
  }
  ```

- Enum `Led_Single_Status`: danh sách trạng thái màu (`LED_OFF`, `LED_WHITE`, `LED_RED`, `LED_BLUE`, … `LED_TOMATO`), tự động đánh số từ 0.
- `WS28_Single_Color()`: đọc biến `Led_status` và gọi hàm `Effect_*` tương ứng (ví dụ `Led_status = LED_BLUE` → gọi `Effect_BLUE(256, 10)`).

### 4.3. Hiệu ứng cầu vồng (Rainbow)

#### a) Các hàm hỗ trợ chuyển đổi màu

- `HSVtoRGB(h, s, v, *r, *g, *b)`: chuyển từ không gian màu HSV (Hue 0–360°, Saturation 0–1, Value 0–1) sang RGB 8-bit, dùng công thức chia 6 vùng (sector) theo góc Hue.
- `clamp()`: giới hạn giá trị về [0, 255] và làm tròn số thực → nguyên; dùng khi cộng/trừ gamma hoặc pha trộn màu.
- **Ánh xạ tọa độ (x, y) → chỉ số LED**: xử lý kiểu đi dây "rắn/zig-zag" đặc trưng của ma trận WS2812 — hàng chẵn đi trái→phải, hàng lẻ đi phải→trái.

#### b) Danh sách hiệu ứng

| Hiệu ứng | Hàm | Mô tả |
|---|---|---|
| Fade Rainbow | `Fade_Rainbow()` | Toàn bộ 256 LED đổi cùng 1 màu; hue quay đủ 360°, mỗi bước `FadeStep += 9` (~40 bước/chu kỳ). Trả về `0x01` khi đang chạy, `0x03` khi hết 1 chu kỳ. |
| Rainbow 1 | `RB1()` | Cuộn màu theo vị trí LED, nội suy giữa 3 đoạn: cam→vàng→tím→cam. Biến `RB1Step` dịch pha theo thời gian. |
| Rainbow 2 | `RB2()` | Cuộn màu tuyến tính đỏ→xanh lá→xanh dương→đỏ (mỗi đoạn ~85 mức), dùng `factor1`/`factor2` nội suy; `RB2Step` reset về 0 khi > 255. |
| Wave 1 | `Wave1()` | Sóng sin kết hợp vị trí LED + `Wave1Step`, tạo sóng màu cam→vàng→tím→xanh tím. |
| Wave 2 | `Wave2()` | Tương tự Wave1 nhưng dùng 3 màu cơ bản đỏ→xanh lá→xanh dương, dịch theo `Wave2Step`. |
| Rainbow Center Out | `RB_CenterOut()` | Lan tỏa màu từ tâm ma trận (`centerX`, `centerY`) ra ngoài; hue lệch theo khoảng cách (`local_hue` phụ thuộc `dist`), dùng `HSVtoRGB`. |
| Rainbow Blocks | `RainbowBlocks()` | 1 khối màu (16 LED/block, 16 block trên dải 256 LED) di chuyển lên–xuống; dùng `led_buffer[]`, `Fade_LED_Buffer()` để fade dần và `Apply_LED_Buffer()` để áp màu ra LED thật. |

### 4.4. Quản lý chế độ hiệu ứng

- Enum `WS_EffectMode`: danh sách các chế độ (`WS_EFFECT_NONE`, `WS_EFFECT_FADE`, …, `WS_EFFECT_BLOCK`).
- Biến toàn cục `CurrentEffect`: lưu chế độ hiệu ứng đang chạy.
- `WS28_Run_Effect()`: hàm điều phối, được gọi định kỳ trong vòng lặp `main()`; dựa vào `CurrentEffect` để gọi hàm hiệu ứng tương ứng (`Fade_Rainbow`, `RB1`, `RB2`, `Wave1`, `Wave2`, `RB_CenterOut`, `RainbowBlocks`…).

### 4.5. Xử lý nút nhấn (`Button.c` / `Button.h`)

Thư viện xử lý nút nhấn dùng chung, có chống dội (debounce) và phân biệt **nhấn thả** / **nhấn giữ**.

**Cấu trúc `Button_TypeDef`:**

| Trường | Ý nghĩa |
|---|---|
| `btn_current` | Trạng thái hiện tại của nút |
| `btn_last` | Trạng thái trước đó — dùng phát hiện sườn thay đổi |
| `btn_filter` | Bộ lọc giá trị đọc GPIO để chống dội |
| `is_debouncing` | Cờ báo đang trong giai đoạn chống dội |
| `time_debounce` | Mốc thời gian (ms) bắt đầu chống dội |
| `time_start_press` | Mốc thời gian nút được nhấn xuống |
| `is_press_timeout` | Cờ báo nút đang được giữ |
| `GPIOx`, `GPIO_Pin` | Cổng/chân GPIO gắn với nút |

**Các hàm chính:**

- `button_init(ButtonX, GPIOx, GPIO_Pin)`: gán cổng/chân GPIO cho cấu trúc nút.
- `button_handle(ButtonX)`: đọc GPIO, lọc nhiễu, phát sinh sự kiện:
  - Gọi `btn_pressing_callback()` ngay khi vừa nhấn xuống.
  - Thả ra trong vòng **< 1000ms** → gọi `btn_press_short_callback()` (nhấn ngắn).
  - Luôn gọi `btn_release_callback()` khi thả nút.
  - Giữ nút **≥ 3000ms** → gọi `btn_press_timeout_callback()` (nhấn giữ/timeout).
- 4 callback được khai báo `__weak` để chương trình chính override và xử lý logic riêng.

> ⚠️ **Ghi chú kỹ thuật:** điều kiện xác lập tín hiệu sau debounce trong `button_handle()` hiện là
> `if (ButtonX->is_debouncing && (HAL_GetTick() - ButtonX->time_debounce))`
> — tức chỉ cần trôi qua **≠ 0 ms** là đã coi như debounce xong, chưa so sánh với một ngưỡng cụ thể (thông thường 20–50ms). Xem mục 7 (Hạn chế & hướng phát triển).

### 4.6. Logic điều khiển theo từng nút (trong `main.c`)

**Các biến trạng thái toàn cục:**

| Biến | Ý nghĩa |
|---|---|
| `updateEffect` | Cờ yêu cầu cập nhật hiệu ứng cầu vồng |
| `updateSingleColor` | Cờ yêu cầu cập nhật màu đơn |
| `isAudioEffectOn` | Cờ bật/tắt hiệu ứng đồng bộ âm nhạc |
| `isLedOn` | Trạng thái tổng ON/OFF của toàn bộ LED |
| `previousEffect` | Lưu hiệu ứng cầu vồng trước khi tắt LED |
| `previousColor` | Lưu màu đơn trước khi tắt LED |
| `previousAudioEffect` | Lưu trạng thái âm thanh trước khi tắt LED |

**a) Nút User — PA0 (ON/OFF toàn hệ thống)**

- Nhấn ngắn:
  - LED đang **bật** → lưu trạng thái hiệu ứng/màu/âm thanh hiện tại vào các biến `previous*`, rồi tắt LED và mọi hiệu ứng.
  - LED đang **tắt** → khôi phục trạng thái đã lưu; đặt cờ `updateEffect`/`updateSingleColor` để hiển thị lại đúng trạng thái trước khi tắt.
- Khi LED đang tắt, các nút PC6/PC8/PC9 **bị bỏ qua**, không xử lý.

**b) Nút 1 — PC6 (đổi màu đơn sắc)**

1. Tắt hiệu ứng âm thanh (`isAudioEffectOn = 0`).
2. Tăng `Led_Status` lên 1 mức trong danh sách màu; vượt qua màu cuối (`LED_TOMATO`) → quay vòng về `LED_OFF`.
3. Tắt hiệu ứng động (`CurrentEffect = WS_EFFECT_NONE`).
4. Đặt cờ `updateSingleColor = 1`.

**c) Nút 2 — PC8 (đổi hiệu ứng cầu vồng)**

1. Chuyển sang hiệu ứng kế tiếp trong danh sách `WS_EffectMode`.
2. Đang ở hiệu ứng cuối (`WS_EFFECT_BLOCK`) → quay vòng về hiệu ứng đầu (`WS_EFFECT_FADE`).
3. Đặt cờ `updateEffect = 1`.

**d) Nút 3 — PC9 (bật/tắt đồng bộ âm nhạc)**

- Đang tắt → bật `isAudioEffectOn = 1`, đồng thời tắt hiệu ứng động (`CurrentEffect = WS_EFFECT_NONE`) để chỉ chạy hiệu ứng theo nhạc.
- Đang bật → tắt âm thanh, đặt `updateEffect = 1` để khôi phục hiệu ứng hiển thị thông thường.

**e) Vòng lặp chính `main()`**

1. Gọi `button_init()` cho cả 4 nút; khởi tạo giá trị mặc định cho các biến trạng thái.
2. Trong `while(1)`:
   1. Gọi `button_handle()` cho từng nút → cập nhật trạng thái & kích hoạt callback tương ứng.
   2. Kiểm tra `isLedOn`:
      - **Tắt** → bỏ qua tín hiệu từ 3 nút hiệu ứng (PC6/8/9).
      - **Bật** → nhận lệnh từ PC6/PC8/PC9 để xác định hiệu ứng/màu cần hiển thị, rồi gọi `WS28_Run_Effect()` hoặc `WS28_Single_Color()` để xuất dữ liệu ra LED qua `WS2812_Send()`.

### 4.7. Đồng bộ âm nhạc (Music Visualization)

- **Đường tín hiệu:** Micro MAX9814 → mạch khuếch đại tích hợp trên module → chân ADC (PC1) của STM32.
- `read_audio_amp()`: đọc giá trị ADC (tức thời hoặc trung bình trong một khoảng ngắn) để xác định biên độ âm thanh hiện tại.
- `Effect_PseudoSpectrumSmooth()`: mô phỏng biểu đồ phổ nhạc (spectrum) dạng cột dọc trên ma trận LED:
  - Mỗi cột LED sáng dần lên tương ứng với biên độ âm thanh.
  - Khi âm thanh giảm, cột sáng rớt dần xuống (mô phỏng hiệu ứng VU-meter).
  - Màu sắc mỗi cột thay đổi theo vị trí để tạo cảm giác phổ tần.
  - **Lưu ý:** đây là phổ **giả lập theo biên độ tổng**, không phải phân tích tần số FFT thật.

---

## 5. CẤU TRÚC THƯ MỤC PROJECT (STM32CubeIDE)

```
LED_WS2812/
├── Core/
│   ├── Inc/
│   │   ├── main.h
│   │   ├── adc.h, dma.h, gpio.h, i2c.h, i2s.h, spi.h, tim.h
│   │   ├── stm32f4xx_it.h, stm32f4xx_hal_conf.h
│   │   └── Button.h
│   └── Src/
│       ├── main.c                 # Logic chính: nút nhấn, hiệu ứng, music sync
│       ├── adc.c, dma.c, gpio.c, i2c.c, i2s.c, spi.c, tim.c
│       ├── stm32f4xx_it.c         # ISR: ADC, DMA2_Stream0/1, OTG_FS
│       ├── stm32f4xx_hal_msp.c    # Khởi tạo MSP toàn cục
│       ├── system_stm32f4xx.c
│       ├── syscalls.c, sysmem.c   # Newlib syscall stubs
│       └── Button.c               # Driver xử lý nút nhấn (debounce)
├── Drivers/                       # CMSIS + STM32F4xx HAL (sinh bởi CubeMX)
├── STM32F407VGTX_FLASH.ld         # Linker script (chạy từ Flash)
├── STM32F407VGTX_RAM.ld           # Linker script (chạy từ RAM)
├── startup_stm32f407vgtx.s        # Startup assembly
├── LED_WS2812.ioc                 # File cấu hình CubeMX
└── LED_WS28_Debug.launch          # Cấu hình debug STM32CubeIDE
```

---

## 6. BẢNG TỔNG HỢP NGẮT & DMA

| Ngoại vi | Vai trò | DMA/IRQ liên quan |
|---|---|---|
| TIM1 (CH1, PA8) | Phát PWM điều khiển WS2812 | DMA2_Stream1 (kênh 6) |
| ADC1 (IN11, PC1) | Đọc biên độ âm thanh từ MAX9814 | DMA2_Stream0 (kênh 0), `ADC_IRQn` |
| GPIO PA0/PC6/PC8/PC9 | 4 nút nhấn điều khiển | Đọc polling qua `button_handle()`, **không dùng EXTI** |

Các IRQ Handler định nghĩa trong `stm32f4xx_it.c`:

| Handler | Chuyển tiếp đến | Ghi chú |
|---|---|---|
| `ADC_IRQHandler()` | `HAL_ADC_IRQHandler(&hadc1)` | |
| `DMA2_Stream0_IRQHandler()` | `HAL_DMA_IRQHandler(&hdma_adc1)` | DMA của ADC |
| `DMA2_Stream1_IRQHandler()` | `HAL_DMA_IRQHandler(&hdma_tim1_ch1)` | DMA của PWM LED |
| `OTG_FS_IRQHandler()` | `HAL_HCD_IRQHandler(&hhcd_USB_OTG_FS)` | USB OTG mặc định của board, không dùng cho đề tài |

---

## 7. HẠN CHẾ HIỆN TẠI & HƯỚNG PHÁT TRIỂN

1. **Debounce chưa có ngưỡng thời gian thực sự** — như ghi chú ở mục 4.5, điều kiện hiện tại chỉ cần trôi qua ≠ 0ms là coi như hết dội. Nên so sánh với một ngưỡng cụ thể (20–50ms) để chống dội ổn định hơn.
2. **Phổ nhạc là giả lập theo biên độ** — có thể nâng cấp lên FFT thật (thư viện CMSIS-DSP có sẵn `arm_rfft_fast_f32` trên Cortex-M4 FPU) để hiển thị phổ tần chính xác theo từng dải tần.
3. **Nút nhấn dùng polling** — hoạt động tốt với vòng lặp hiện tại, nhưng nếu sau này có tác vụ dài chiếm CPU thì có thể chuyển sang EXTI + timestamp để không bỏ lỡ sự kiện nhấn.
4. **Giới hạn dòng nguồn** — nếu muốn tăng độ sáng vượt mức 45 hiện tại, cần tính lại ngân sách dòng (worst-case ~15A) và đi dây cấp nguồn nhiều điểm (power injection) cho ma trận.
