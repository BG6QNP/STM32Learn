# STM32F103C8T6 + MPU6050 + FreeRTOS 3D 陀螺仪

C8T6 读取 MPU6050，经过互补滤波后，用 SSD1306 OLED 显示一个跟随姿态旋转的 3D 陀螺仪：左侧三个嵌套圆环，右侧 Pitch / Roll / Yaw。
固件使用 FreeRTOS 10.3.1，三个任务分别负责传感器、显示和 LED；只使用 ST-Link，不需要 USB 转串口。

## 接线

### OLED（I2C2）

| OLED | C8T6 小板 |
| ---- | --------- |
| VCC  | 3.3V      |
| GND  | GND       |
| SCL  | **PB10**  |
| SDA  | **PB11**  |

### MPU6050（推荐 I2C1）

| MPU6050 | C8T6 小板 |
| ------- | --------- |
| VCC     | 3.3V      |
| GND     | GND       |
| SCL     | **PB6**（I2C1_SCL） |
| SDA     | **PB7**（I2C1_SDA） |
| AD0     | GND（地址 0x68） |
| INT     | 可选，接 PB12 |
| XDA/XCL | 不接 |

也兼容 MPU6050 与 OLED 共用 I2C2：SCL 接 PB10，SDA 接 PB11。
程序会先尝试 I2C1，再尝试 I2C2。

### ST-Link

| ST-Link | C8T6 小板 |
| ------- | --------- |
| 3.3V    | 3.3V      |
| SWDIO   | SWDIO（DIO）|
| SWCLK   | SWCLK（CLK）|
| GND     | GND       |

> 不要接 5V；BOOT0 / BOOT1 保持 0。
> 没有洞洞板时直接用母对母杜邦线；3.3V/GND 尽量使用不同排针，不要把两根线硬塞进同一个孔。

## 滤波算法

`src/attitude_filter.c` 使用互补滤波：

- 陀螺仪积分提供快速动态响应；
- 加速度计计算的 Pitch/Roll 做慢速修正；
- 默认系数 `ATTITUDE_ALPHA = 0.98`；
- Yaw 只由陀螺仪 Z 轴积分得到，没有磁力计，因此是**相对航向**，会缓慢漂移。

传感器任务每 10 ms 采样一次；整屏刷新期间 I2C 会阻塞约 25 ms，所以实际滤波更新率约 30–60 Hz。3D 陀螺仪刷新约 30 FPS，已经接近 400 kHz I2C 整屏刷新的实用上限。

## FreeRTOS 任务

| 任务 | 优先级 | 栈（words） | 周期 | 职责 |
|---|---:|---:|---:|---|
| `SensorTask` | 3 | 192 | 10 ms | 读取 MPU6050、互补滤波、发布最新姿态 |
| `DisplayTask` | 2 | 192 | 33 ms | 读取最新姿态、刷新 3D 陀螺仪 |
| `LedTask` | 1 | 96 | 500 ms | PC13 心跳 |
| Idle | 0 | 96 | — | FreeRTOS 空闲任务 |

- 队列长度 1，传感器任务用 `xQueueOverwrite()` 发布最新值；
- 显示任务用 `xQueuePeek()` 读取，不阻塞、不丢最新帧；
- 使用 `vTaskDelayUntil()` 保证周期不漂移；
- FreeRTOS tick 和 HAL tick 共用 SysTick，`src/systick.S` 同时调用 `HAL_IncTick()` 和 `App_RtosTick()`。

FreeRTOS 配置位于 `include/FreeRTOSConfig.h`：

- 动态分配 + `heap_4`，FreeRTOS 堆 5 KB；
- `configTICK_RATE_HZ = 1000`；
- 不使用软件定时器、事件组、流缓冲、互斥锁，减少 Flash/RAM；
- 开启栈溢出检查和 malloc 失败钩子。

本地 FreeRTOS 源码只保留 `tasks.c`、`list.c`、`queue.c`、Cortex-M3 端口和 `heap_4.c`，没有引入多余模块。

## 屏幕内容

```text
   ╭──────╮      PITCH
  / ╭──╮  \     +12.3
 │  │● │   │    ROLL
  \ ╰──╯  /     -4.5
   ╰──────╯      YAW
                 045
```

- 左侧：三个不同半径、互相垂直的圆环组成 3D 陀螺仪；
- 圆环跟随 Pitch / Roll / Yaw 旋转；
- 强透视：靠近观察者的圆环会被放大；
- 可见线段：实线；背面线段：点线；
- 正面节点：加粗小方块；
- 中心：带高光的球体，夹在前后两层圆环之间；
- 右侧：滤波后的 Pitch、Roll、相对 Yaw。

> 当前角度约定：X 轴向前、Y 轴向右、Z 轴向上。更换安装方向时，需要调整 `MPU6050_CalcAngles()` 和滤波轴映射。

## 编译与下载

```bash
pio run
pio run -t upload
```

下载成功后：

- 3D 陀螺仪约 30 FPS 更新；
- PC13 每 500 ms 翻转一次（1 Hz 心跳）；
- OLED 地址自动探测 `0x3C` / `0x3D`；
- MPU6050 地址自动探测 `0x68` / `0x69`。

## 代码结构

```text
src/main.c                 # 硬件初始化、创建任务、启动调度器
src/app_tasks.c            # FreeRTOS 任务、队列、钩子
src/board.c                # 板级：时钟、GPIO、I2C1/I2C2、OLED
src/mpu6050.c              # MPU6050 驱动：初始化、读取、角度计算
src/attitude_filter.c      # 互补滤波：Pitch/Roll/Yaw
src/attitude_view.c        # 3D 陀螺仪绘制、屏幕布局
src/text_format.c          # 轻量定点数字格式化（不依赖 printf）
src/systick.S              # SysTick：HAL tick + RTOS tick
include/app_tasks.h        # 任务接口和姿态消息结构
include/FreeRTOSConfig.h   # FreeRTOS 配置
include/board.h            # 板级接口和 I2C 句柄
include/mpu6050.h          # 传感器数据结构和接口
include/attitude_filter.h  # 姿态状态和滤波接口
include/attitude_view.h    # 姿态视图接口
include/text_format.h      # 数字格式化接口

lib/FreeRTOS/              # 本地 FreeRTOS 10.3.1（仅 Cortex-M3 所需文件）
lib/ssd1306/               # SSD1306 OLED 驱动（MIT）
include/ssd1306_conf.h     # OLED 尺寸、I2C 句柄、字体配置
ldscripts/STM32F103C8TX_FLASH.ld  # 自定义链接脚本（FreeRTOS 堆内部分配，主栈 1 KB）
tools/attach-stlink.sh     # WSL2 挂载 ST-Link
```

## 资源占用

| 项目 | 大小 |
|---|---:|
| Flash（实际烧录） | 约 25.6 KB（39.1%） |
| 静态 RAM | 约 6.76 KB（33.0%） |
| RAM 总预留（含主栈） | 约 7.8 KB（38.0%） |

- 静态 RAM 中包含 5 KB FreeRTOS 堆；
- 任务栈从 FreeRTOS 堆中动态分配；
- PlatformIO 显示 Flash 约 24.7 KiB（25328 B），因为它没有统计 268 B 中断向量表；实际 `firmware.bin` 为 25608 B。

## 调参

- 滤波系数：`src/attitude_filter.c` 的 `ATTITUDE_ALPHA`
  - 越接近 1，越相信陀螺仪，动态更平滑但加速度修正更慢；
  - 越接近 0，越相信加速度计，静态更稳但运动时容易受振动影响。
- 三个圆环半径：`src/attitude_view.c` 中 `draw_gyroscope()` 里的 `19.0f / 15.5f / 12.0f`
- 透视强度：`src/attitude_view.c` 中的 `PERSPECTIVE_STRENGTH`（默认 `0.22f`）
- 正面节点加粗阈值：`draw_ring()` 中的 `depth > 0.45f`
- 采样频率：`src/app_tasks.c` 中的 `SENSOR_PERIOD_MS`
- 显示频率：`src/app_tasks.c` 中的 `DISPLAY_PERIOD_MS`
- 任务栈和优先级：`src/app_tasks.c` 顶部的宏
- FreeRTOS 堆大小和 tick：`include/FreeRTOSConfig.h`

## 常见问题

- **OLED 不亮，LED 100 ms 快闪**：OLED 没找到，检查 PB10/PB11、3.3V、GND。
- **显示 `MPU6050 NOT FOUND`**：检查 MPU6050 的 SCL/SDA、AD0 是否接 GND、是否接 3.3V。
- **陀螺仪姿态和实际方向不一致**：当前按 X 前、Y 右、Z 上计算；安装方向不同需要调整 `attitude_view.c` 的旋转顺序或符号。
- **Yaw 慢慢变化**：没有磁力计，Yaw 是陀螺仪积分，零偏会造成漂移，属于正常现象。
- **WSL 下载 `Error: open failed`**：执行 `./tools/attach-stlink.sh` 后重新上传。

## WSL2 / PIO Home

WSL 不会自动看到 Windows 的 USB 设备。每次重启 WSL 或拔插 ST-Link 后执行：

```bash
./tools/attach-stlink.sh
```

PIO Home 必须在 **WSL: Ubuntu** 窗口中使用；如果 Projects 列表为空，点 **Reload Home** 或执行 `Developer: Reload Window`。
工程目录要选择直接包含 `platformio.ini` 的：

```text
/home/bg6qnp/PlatformIO/Projects/STM32test
```
