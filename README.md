<<<<<<< HEAD
# CAN_ISOTP · ECUB

`ecu-b-rx` 是 B 节点的固件。B 通过 FIFO1 接收 A、C 发给本机的标准帧和功能寻址扩展帧。两路长报文分别重组，收齐后交给 UDS 并更新 OLED。B 同时运行发送链路，循环向 A、C 发送测试报文。
=======
# CAN_ISOTP · ECUA

`ecu-a-tx` 是 A 节点的固件。A 循环向 C、B 发送物理寻址长报文，再向 B、C 发送功能寻址单帧，同时接收并重组另外两个节点的报文。可用这个分支检查一条应用报文如何从 `UDS_TX_Task` 排队、分段，最终逐帧发到 CAN 总线。
>>>>>>> ecu-a-tx

硬件为 STM32F103C8T6。三块板通过各自的 CAN 收发器接入同一条经典 CAN 总线。PA12 为 CAN_TX，PA11 为 CAN_RX。CAN 工作在正常模式，36 MHz 外设时钟经 10 分频，每位 6 个时间份，总线位率为 **600 kbit/s**。OLED 使用软件 I²C，PB8 为 SCL，PB9 为 SDA。

## 本机发送什么，接收什么

<<<<<<< HEAD
以下是 `UDS_TX_Task` 中三个样例的实际发送顺序。每向应用发送队列成功投递一条，任务延时约 3 秒，然后投递下一条。总线上的发送时间还取决于 ISO-TP 分段和队列积压。

| 方向 | 寻址 / 帧格式 | CAN ID | 应用载荷与分段 |
| --- | --- | --- | --- |
| B → A | 物理 / 标准 | `0x23A` | 20 字节，FF + 2 个 CF，末帧装满 7 字节 |
| B → C | 物理 / 标准 | `0x249` | 18 字节，FF + 2 个 CF，末帧装 5 字节 |
| B → A、C | 功能 / 扩展 | `0x02E5A4D0` | 7 字节，SF 数据域为 `07 C0 11 12 13 14 15 16`，DLC 为 8 |

| 本机接收过滤器 | 帧格式 | 接收的 CAN ID | 硬件 FIFO |
| --- | --- | --- | --- |
| Bank 2 | 标准 11 位 | `0x3EF`（A → B）、`0x103`（C → B） | FIFO1 |
| Bank 3 | 扩展 29 位 | `0x032546BC`（A → B、C）、`0x0135ACD1`（C → A、B） | FIFO1 |
=======
以下是 `UDS_TX_Task` 中三个样例的实际发送顺序。每向应用发送队列成功投递一条，任务延时约 5 秒，然后投递下一条。总线上的发送时间还取决于 ISO-TP 分段和队列积压。

| 方向 | 寻址 / 帧格式 | CAN ID | 应用载荷与分段 |
| --- | --- | --- | --- |
| A → C | 物理 / 标准 | `0x3A0` | 20 字节，FF + 2 个 CF，末帧装满 7 字节 |
| A → B | 物理 / 标准 | `0x3EF` | 30 字节，FF + 4 个 CF，末帧装 3 字节 |
| A → B、C | 功能 / 扩展 | `0x032546BC` | 3 字节，SF 数据域为 `03 3E F1 90`，DLC 为 4 |

| 本机接收过滤器 | 帧格式 | 接收的 CAN ID | 硬件 FIFO |
| --- | --- | --- | --- |
| Bank 0 | 标准 11 位 | `0x23A`（B → A）、`0x12B`（C → A） | FIFO0 |
| Bank 1 | 扩展 29 位 | `0x02E5A4D0`（B → A、C）、`0x0135ACD1`（C → A、B） | FIFO0 |
>>>>>>> ecu-a-tx

发送时，`FindTxRoute(SA, TA, Type)` 按源地址、目标地址和寻址类型查出 CAN ID 与帧格式。接收时，`FindRxRoute(IDE, CAN_ID)` 反查地址。这里采用常规寻址，CAN 数据域从 ISO-TP 的 PCI 字节开始。同一条长报文的 FF 与后续 CF 使用同一 CAN ID。

## 七个任务与六个队列

```mermaid
flowchart LR
    UTX[UDS_TX_Task] -->|完整应用报文| ITX[ISO_TP_TX_Task]
    ITX -->|一帧发送请求| CTX[CAN_P_TX_Task]
    CTX -->|提交邮箱| CAN[bxCAN]
    CAN -->|发送完成中断| CTX
<<<<<<< HEAD
    CAN -->|FIFO1 待处理中断| CRX[CAN_P_RX_Task]
=======
    CAN -->|FIFO0 待处理中断| CRX[CAN_P_RX_Task]
>>>>>>> ecu-a-tx
    CRX -->|单个 CAN 帧| IRX[ISO_TP_RX_Task]
    IRX -->|完整应用报文| URX[UDS_RX_Task]
    CTX -->|已发帧| OLED[OLED_Shows_Task]
    URX -->|已收报文| OLED
```

| 队列句柄 | 写入任务 → 读取任务 | 元素类型与用途 |
| --- | --- | --- |
| `QueueUDStoISOHandle` | `UDS_TX_Task` → `ISO_TP_TX_Task` | `uds_payload`，等待编码的完整应用报文 |
| `Queue_CanISOtoTxHandle` | `ISO_TP_TX_Task` → `CAN_P_TX_Task` | `TxDatas`，一帧 CAN 发送头和数据 |
| `Queue_TxDatasHandle` | `CAN_P_TX_Task` → `OLED_Shows_Task` | `TxDatas`，已完成发送的帧，用于显示 |
| `Queue_CanRxToIsoTpHandle` | `CAN_P_RX_Task` → `ISO_TP_RX_Task` | `RxDatas`，从硬件 FIFO 读出的一帧 |
| `QueueISOtoUDSHandle` | `ISO_TP_RX_Task` → `UDS_RX_Task` | `uds_payload`，已解包或重组完成的应用报文 |
| `Queue_RxDatasHandle` | `UDS_RX_Task` → `OLED_Shows_Task` | `uds_payload`，用于显示接收来源、目标和总长度 |

每个队列深度为 8，入队时复制整个结构体。`uds_payload` 包含 `SA`、`TA`、`Type`、`uds_data` 和 `uds_len`。`DLC` 计量单个 CAN 帧数据域的字节数，包含 PCI。`uds_len` 计量整条应用报文的有效字节数。

**发送中断。** `CAN_P_TX_Task` 从队列取出一帧，通过 `HAL_CAN_Transmit()` 提交到发送邮箱，随后等待 `TX_FlagHandle`。邮箱发送完成回调释放信号量，任务再把该帧投递给 OLED 显示队列。

<<<<<<< HEAD
**接收中断。** FIFO1 待处理回调暂停该 FIFO 的通知并释放 `RX_FlagHandle`。被唤醒的 `CAN_P_RX_Task` 读取 CAN 帧并送入 `Queue_CanRxToIsoTpHandle`，下一轮重新开启通知。
=======
**接收中断。** FIFO0 待处理回调暂停该 FIFO 的通知并释放 `RX_FlagHandle`。被唤醒的 `CAN_P_RX_Task` 读取 CAN 帧并送入 `Queue_CanRxToIsoTpHandle`，下一轮重新开启通知。
>>>>>>> ecu-a-tx

## ISO-TP 分段与重组

- **SF** 携带 1～7 字节应用数据。接收端从 PCI 的低 4 位读取有效长度，复制到独立的 `sf_payload`，随后直接交给 UDS。
- **FF** 使用 2 字节 PCI 表示帧类型和 12 位总长度，接着传前 6 字节应用数据。接收端记录地址、总长度、已收长度 6，并将 `expected_sn` 设为 1。
<<<<<<< HEAD
- **CF** 使用 1 字节 PCI，低 4 位是序号。ECUB 用 `from_a` 和 `from_c` 为两个发送方分别保存会话。每收到一帧，核对该路序号并追加至多 7 字节。序号不符时终止该路会话，累计长度达到 FF 声明的总长时才将报文入队。
=======
- **CF** 使用 1 字节 PCI，低 4 位是序号。ECUA 用 `from_b` 和 `from_c` 为两个发送方分别保存会话。每收到一帧，核对该路序号并追加至多 7 字节。序号不符时终止该路会话，累计长度达到 FF 声明的总长时才将报文入队。
>>>>>>> ecu-a-tx
- **FC** 当前分支已能识别帧类型，`HAL_IsoTp_EncodeFC()` 的函数体仍为空。发送任务在每个 CF 入队后延时约 1 秒，接收方尚未通过 CTS、BS 或 STmin 控制发送节奏。

**当前长度边界。** `uds_data` 的容量为 128 字节，但现有发送端直接以 `i + 1` 传入 CF 序号，编码器只接受 0～15。载荷超过 111 字节就需要第 16 个 CF，发送路径还缺少把序号从 15 回卷到 0 的处理。扩大测试范围时，还需补齐接收端对 FF 总长度、缓冲区容量和实际 DLC 的检查。UDS 层当前用于产生和消费测试报文，诊断服务另行实现。

<<<<<<< HEAD
## 联调样例 · 在 B 跟踪 30 字节重组

从 A 的 `ecu-a-tx` 固件发送第二条测试报文时，B 的 FIFO1 应依次读到下列五帧，全部使用标准 ID `0x3EF`。可以在 `ISO_TP_RX_Task` 成功出队后观察 `RxtoISOTP_Data`，同时查看 `from_a.message.uds_len`。
=======
## 联调样例 · 在 A 跟踪 30 字节发送

A 的第二条测试报文发给 B。可以在 `CAN_P_TX_Task` 成功出队后观察 `TxRequest_Data`。按测试数组推导，标准 ID `0x3EF` 应依次对应下列五帧。
>>>>>>> ecu-a-tx

| 帧 | DLC | CAN 数据域（十六进制） | B 累计收到的应用字节 |
| --- | ---: | --- | ---: |
| FF | 8 | `10 1E 40 E1 30 5B 5A 4B` | 6 |
| CF1 | 8 | `21 3A 59 13 29 5B 12 43` | 13 |
| CF2 | 8 | `22 54 51 3F 1F 85 65 21` | 20 |
| CF3 | 8 | `23 A1 A2 A3 A4 A5 A6 A7` | 27 |
| CF4 | 4 | `24 A8 A9 AA` | 30 |

<<<<<<< HEAD
B 收到 CF4 后，`QueueISOtoUDSHandle` 应出现一条 `SA = ECUA`、`TA = ECUB`、`uds_len = 30` 的报文。若 FIFO1 已读到 `0x3EF` 而下半屏尚未显示 30，沿 `from_a`、`QueueISOtoUDSHandle`、`Queue_RxDatasHandle` 依次观察，可定位数据停在哪一步。A 的功能寻址 SF 走独立缓冲区，C 的长报文走 `from_c`。
=======
`10 1E` 声明总长 30，末帧 `24 A8 A9 AA` 的序号为 4，只携带 3 字节应用数据。A 的 OLED 上半屏按帧显示 ID、类型、SN 和本帧有效数据长度。B 收齐后，下半屏应显示源 ECUA、目标 ECUB、长度 30。
>>>>>>> ecu-a-tx

OLED 每约 500 ms 轮询一次。上半屏按已发 CAN 帧更新，下半屏按完整接收报文更新。发送显示队列已满时会跳过该条显示记录。需要逐帧比对时可观察队列出队点，或使用 600 kbit/s 的 CAN 分析仪。

## 构建与烧录

<<<<<<< HEAD
在本分支工作目录中，用含 CMake 3.22 或以上版本、Ninja 和 `arm-none-eabi-gcc` 的终端执行以下命令。第一条应输出 `ecu-b-rx`。
=======
在本分支工作目录中，用含 CMake 3.22 或以上版本、Ninja 和 `arm-none-eabi-gcc` 的终端执行以下命令。第一条应输出 `ecu-a-tx`。
>>>>>>> ecu-a-tx

```sh
git branch --show-current
cmake --preset Debug
cmake --build --preset Debug
```

<<<<<<< HEAD
通过 ST-LINK 的 SWD 接口，将本工作目录生成的 `build/Debug/CAN_ISOTP.elf` 下载到 ECUB。两块板的 ELF 文件同名，联调时按工作目录区分固件，按探针区分目标板。
=======
通过 ST-LINK 的 SWD 接口，将本工作目录生成的 `build/Debug/CAN_ISOTP.elf` 下载到 ECUA。两块板的 ELF 文件同名，联调时按工作目录区分固件，按探针区分目标板。
>>>>>>> ecu-a-tx

## 源码入口

- [FreeRTOS 任务与队列](Core/Src/freertos.c) 包含测试数组、分段重组和 OLED 显示逻辑。
- [ISO-TP 路由与会话结构](ISO_TP/ISO_TP.h)、[帧编解码](ISO_TP/ISO_TP.c) 和 [UDS 报文结构](UDS/UDS.h) 定义上下层交换的数据。
- [CAN 驱动与过滤器](HardWare/CAN/CAN_Driver.c)、[CAN 时序与引脚](Core/Src/can.c) 和 [中断入口与回调](Core/Src/stm32f1xx_it.c) 对应硬件收发路径。
- [OLED 驱动](HardWare/OLED/OLED.c)、[FreeRTOS 配置](Core/Inc/FreeRTOSConfig.h) 和 [CubeMX 工程](CAN_ISOTP.ioc) 保存外设与系统配置。
