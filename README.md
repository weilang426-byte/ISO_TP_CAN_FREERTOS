# CAN_ISOTP · ECUA

本文以 `ecu-a-tx` 分支提交 `82063cc` 为主，记录三节点联调项目的架构、实际代码路径和调试方法。A、B、C 分别运行各自的固件。当前 UDS 应用任务用于循环生成测试报文、接收重组数据和更新 OLED 显示。

## 1. 平台与通信配置

| 项目 | 配置 |
|---|---|
| 微控制器 | STM32F103C8T6，使用 bxCAN、STM32 HAL |
| 实时系统 | FreeRTOS，使用 CMSIS-RTOS2 接口，系统节拍为 1 kHz，1 tick 为 1 ms |
| CAN 模式 | 经典 CAN、正常模式。支持标准 11 位 ID 和扩展 29 位 ID，单个 CAN 数据帧的数据域最多 8 字节 |
| 位时序 | APB1 为 36 MHz，预分频为 10，位时间为 `1 + 2 + 3 = 6 TQ`，总线位率为 **600 kbit/s**，SJW 为 2 TQ |
| 引脚 | PA12 为 CAN_TX，PA11 为 CAN_RX。各板通过 CAN 收发器接入 CANH/CANL。OLED 使用 PB8（SCL）、PB9（SDA） |
| ISO-TP | 普通寻址。每个方向的寻址关系由 CAN ID 表达，CAN 数据域从 `N_PCI` 开始 |
| 应用报文 | `uds_payload` 包含 `SA`、`TA`、`Type`、`uds_data[35]` 和 `uds_len`。35 字节是结构体缓冲区容量，当前发送任务的有效路径为 1 至 7 字节 SF、8 至 34 字节 FF + CF |

### 1.1 寻址与 CAN ID

`SA`、`TA`、`Type` 分别对应 `N_SA`（源地址）、`N_TA`（目标地址）、`N_TAtype`（寻址类型），三者构成本项目使用的网络层地址信息 `N_AI`。物理寻址用于一对一通信，功能寻址用组地址向两个 ECU 发送单帧测试报文。

发送时，`FindTxRoute(SA, TA, Type)` 查出 `IDE` 和 CAN ID。接收时，`FindRxRoute(IDE, can_id)` 还原地址信息。路由表在 `ISO_TP/ISO_TP.h`，查找实现位于 `ISO_TP/ISO_TP.c`。

| 发送方 | 物理寻址路由（标准 ID） | 功能寻址路由（扩展 ID） |
|---|---|---|
| ECUA · `0x3A` | A→B `0x3EF`，A→C `0x3A0` | A→B/C `0x032546BC`，目标 `ECUGroup_BC` |
| ECUB · `0x3B` | B→A `0x23A`，B→C `0x249` | B→A/C `0x02E5A4D0`，目标 `ECUGroup_AC` |
| ECUC · `0x3C` | C→A `0x12B`，C→B `0x103` | C→A/B `0x0135ACD1`，目标 `ECUGroup_AB` |

下表列出核对时三个本地分支的接收配置。**每个接收 ECU 决定自己回给对端的 FC 参数。** 例如 A→C 使用 C 回出的 BS 和 STmin。

| 分支与提交 | 接收过滤器 | 收到 FF 后发出的 CTS |
|---|---|---|
| `ecu-a-tx` · `82063cc` | Bank 0 匹配 `0x23A`、`0x12B`。Bank 1 匹配 B、C 的扩展广播。均进 FIFO0 | `30 01 7F`，BS=1，STmin=127 ms |
| `ecu-b-rx` · `63c95c1` | Bank 2 匹配 `0x3EF`、`0x103`。Bank 3 匹配 A、C 的扩展广播。均进 FIFO1 | `30 01 7F`，BS=1，STmin=127 ms |
| `ecu-c-rx` · `0b8dfb3` | Bank 4 匹配 `0x3A0`、`0x249`。Bank 5 匹配 A、B 的扩展广播。均进 FIFO0 | `30 04 64`，BS=4，STmin=100 ms |

## 2. 系统架构与收发流程

```mermaid
flowchart TB
    subgraph FWTX["发送任务"]
        UTX["UDS_TX<br/>生成测试报文"]
        ITX["ISO_TP_TX<br/>寻址映射与分段"]
        CTX["CAN_TX<br/>提交邮箱并等待确认"]
        UTX -->|QueueUDStoISO| ITX
        ITX -->|Queue_CanISOtoTx| CTX
    end

    subgraph HW["CAN 硬件与物理层"]
        BTX["bxCAN 发送邮箱 0/1/2"]
        PHY["CAN 收发器"]
        BUS["CANH / CANL 总线"]
        BRX["bxCAN 接收过滤器与 FIFO0/FIFO1"]
        BTX --> PHY
        PHY <--> BUS
        PHY --> BRX
    end

    subgraph FWRX["接收任务"]
        ISR["接收 IRQ 与 HAL 回调"]
        CRX["CAN_RX<br/>转发 CAN 帧"]
        IRX["ISO_TP_RX<br/>解帧与重组"]
        URX["UDS_RX<br/>接收完整应用报文"]
        ISR -->|Queue_FIFOToRX| CRX
        CRX -->|Queue_CanRxToIsoTp| IRX
        IRX -->|QueueISOtoUDS| URX
    end

    TIRQ["TX IRQ 与发送成功回调"]
    DSP["OLED_Shows"]
    CTX -->|HAL_CAN_Transmit| BTX
    BTX --> TIRQ
    TIRQ -. TX_Flag .-> CTX
    BRX --> ISR
    IRX -->|收到的 FC 经 Queue_FC| ITX
    IRX -->|待发送的 FC 经 Queue_CanISOtoTx| CTX
    CTX -->|Queue_TxDatas| DSP
    URX -->|Queue_RxDatas| DSP
```

**发送。** 应用任务将有效载荷与地址信息一起交给 ISO-TP。ISO-TP 根据长度选择 SF 或 FF + CF，生成 `N_PCI`，将对应的一段 `N_Data` 放入 CAN 数据域，再按路由填充 `IDE`、CAN ID、`RTR` 和 `DLC`。`CAN_TX` 把头和数据提交至 bxCAN 发送邮箱。bxCAN 完成仲裁、帧格式生成、位填充和 CRC，外部收发器负责在 CANH/CANL 上驱动差分信号。

**接收。** 收发器把总线信号送给 bxCAN。控制器校验帧并按过滤配置放入接收 FIFO。回调读出 `IDE`、CAN ID、`DLC`、数据等信息，经 `CAN_RX` 交给 `ISO_TP_RX`。ISO-TP 按 `N_PCI` 识别帧类型，结合路由解析单帧、重组长报文或转交流控帧。应用任务收到的是完整的 `uds_payload`。

## 3. FreeRTOS 任务与同步

### 3.1 七个任务

| 任务与入口 | 优先级 | 当前职责 |
|---|---|---|
| `UDS_TX` · `UDS_TX_Task()` | `osPriorityHigh7` | 依次提交 A→B 20 字节、A→C 18 字节、A→B/C 7 字节。入队成功才推进索引，每轮延时 7000 ms |
| `ISO_TP_TX` · `ISO_TP_TX_Task()` | `osPriorityHigh6` | 等待 `uds_payload`，查找发送路由，打包 SF 或 FF + CF。长报文发送过程中从 `Queue_FC` 取流控 |
| `CAN_TX` · `CAN_P_TX_Task()` | `osPriorityHigh5` | 从发送队列取 `TxDatas`，提交 bxCAN，等待成功回调释放信号量。记录并清理超时邮箱，将成功帧交给 OLED |
| `CAN_RX` · `CAN_P_RX_Task()` | `osPriorityHigh4` | 开启 FIFO0/FIFO1 消息挂起通知，从软件接收队列取 `RxDatas`，再转发给 ISO-TP |
| `OLED_Shows` · `OLED_Shows_Task()` | `osPriorityHigh4` | 从两个显示队列各轮询一条记录。上半屏显示发送 CAN ID、帧类型、SN 和长度，下半屏显示接收报文的源、目标和长度。刷新后延时 50 ms |
| `ISO_TP_RX` · `ISO_TP_RX_Task()` | `osPriorityHigh3` | 识别 SF、FF、CF、FC。完成单帧解析和多帧重组，生成待发送 FC，并将收到的 FC 分流给发送任务 |
| `UDS_RX` · `UDS_RX_Task()` | `osPriorityHigh2` | 接收完整 `uds_payload`，将有效数据复制到局部缓冲区 `Receive_data[40]`，把报文转给 OLED |

每个应用任务配置为 256 个字，即 **1024 字节任务栈**。`configTOTAL_HEAP_SIZE` 为 12288 字节，动态创建的任务和队列等对象从 FreeRTOS 堆分配。等待队列、信号量或执行 `osDelay()` 时，任务会让出处理器，收发链路可交替运行。

### 3.2 队列和信号量

| 队列句柄 | 项数 | 消息类型 | 生产者 → 消费者 |
|---|---:|---|---|
| `QueueUDStoISOHandle` | 10 | `uds_payload` | UDS_TX → ISO_TP_TX |
| `Queue_CanISOtoTxHandle` | 10 | `TxDatas` | ISO_TP_TX（SF、FF、CF）或 ISO_TP_RX（FC）→ CAN_TX |
| `Queue_FIFOToRXHandle` | 8 | `RxDatas` | FIFO0/FIFO1 回调 → CAN_RX |
| `Queue_CanRxToIsoTpHandle` | 10 | `RxDatas` | CAN_RX → ISO_TP_RX |
| `Queue_FCHandle` | 4 | `RxDatas` | ISO_TP_RX → ISO_TP_TX |
| `QueueISOtoUDSHandle` | 10 | `uds_payload` | ISO_TP_RX → UDS_RX |
| `Queue_TxDatasHandle` | 8 | `TxDatas` | CAN_TX → OLED_Shows |
| `Queue_RxDatasHandle` | 8 | `uds_payload` | UDS_RX → OLED_Shows |

- 队列按消息项复制结构体。`TxDatas` 保存发送头和 8 字节数组，`RxDatas` 保存接收头和 8 字节数组。每帧在线上传输的有效数据域长度以 `DLC` 为准。
- `TX_FlagHandle` 是初始计数为 0、最大计数为 1 的二值信号量。三个发送邮箱的成功回调都释放它。`CAN_TX` 每次串行处理一条发送请求。
- 接收中断的 `osMessageQueuePut()` 使用 0 超时，回调可以立即返回。队列满时，本次入队失败，刚从硬件 FIFO 读出的帧会被丢弃。OLED 两个队列同样采用非阻塞访问，空队列时可继续显示此前取到的记录。
- `ISO_TP_RX` 是 `Queue_CanRxToIsoTp` 的唯一消费者。`ISO_TP_TX` 从独立的 `Queue_FC` 获取流控，避免两个任务竞争读取原始接收队列。

## 4. ISO-TP 分包、流控与重组

### 4.1 帧格式

| 帧 | `N_PCI` 与数据域 | 本项目的 CAN DLC |
|---|---|---:|
| SF，单帧 | `data[0]` 高 4 位为 `0`，低 4 位为有效载荷长度，后接 1 至 7 字节数据 | `1 + 载荷长度` |
| FF，首帧 | `data[0]` 高 4 位为 `1`，低 4 位与 `data[1]` 组成 12 位总长度，后接前 6 字节数据 | 8 |
| CF，连续帧 | `data[0]` 高 4 位为 `2`，低 4 位为 SN，后接 1 至 7 字节数据 | `1 + 本帧载荷长度` |
| FC，流控帧 | `data[0]` 高 4 位为 `3`，低 4 位为 FS。`data[1]` 为 BS，`data[2]` 为 STmin | 3 |

`DLC` 描述这一条 CAN 帧的数据域，包含 `N_PCI`。`uds_len` 描述完整应用报文的有效载荷，FF 还会把该总长度编码到首帧中。调试时应按各帧 DLC 查看数据。

### 4.2 发送与流控

1. `ISO_TP_TX` 取出一条 `uds_payload`，调用 `HAL_IsoTp_SelectTxFrameType()` 与 `FindTxRoute()`。
2. SF 调用 `HAL_IsoTp_EncodeSF()` 一次成帧。长报文调用 `HAL_IsoTp_EncodeFF()` 写入总长度和前 6 字节，FF 入队后开始等待 FC，队列等待上限为 4000 tick。
3. 接收方根据 FF 初始会话，按反向路由发送 FC。`CTS`（FS=0）允许继续，`WAIT`（FS=1）请求等待，`OVFLW`（FS=2）表示接收容量不足。BS 表示一块内允许发送的 CF 数量，协议值 `0x00` 表示后续 CF 无需再等块间 FC。STmin 是连续帧之间的最小间隔，`0x00–0x7F` 对应 0 至 127 ms。
4. 发送任务从原载荷偏移 6 处开始分段，先计算 `remaining = uds_len - 6`，再按 `(remaining + 6) / 7` 向上取整得到 CF 数量。SN 从 1 开始，用低 4 位循环编码。同一传输的 FF 和 CF 使用相同 CAN ID。最后一个 CF 按本帧实际数据量设置 DLC。
5. 正常 CTS 路径中，提交一个 CF 后递减块计数。当前块耗尽且还有 CF 时，从 `Queue_FC` 等下一条流控。当前实现使用 `osDelay(stmin)` 安排发送任务的 CF 间隔，调试时可用 CAN 分析仪的时间戳核对实际帧间距。

### 4.3 接收和重组

- **SF**。按 `IDE` 和 CAN ID 反查路由，核对目标是 A 或含 A 的组地址。读取 SF 的有效长度，把数据复制到独立的 `sf_payload` 并上交 UDS。
- **FF**。A 按来源选 `from_b` 或 `from_c`，记录总长度、地址和接收状态，复制前 6 字节，设置 `expected_sn = 1`，初始化 `BS_Count`。例如 B→A 的 FF 使用 `0x23A`，A 用反向路由 `0x3EF` 回 FC。
- **CF**。按来源找到已激活的重组会话，核对 SN，再从 `message.uds_len` 处追加本帧载荷。SN 不符时结束该路重组。块计数用完且仍有剩余数据时回下一条 FC。收齐后清除激活状态，将完整报文一次写入 `QueueISOtoUDS`。
- **FC**。接收任务把原始 `RxDatas` 放入 `Queue_FC`，由本板的 `ISO_TP_TX` 使用。发送回复 FC 时，接收任务把 FC 封装成 `TxDatas`，走与其他帧共用的 CAN_TX 发送队列。

### 4.4 A→B 的 20 字节传输示例

A 发数据使用 `0x3EF`，B 回 FC 使用 `0x23A`。B 设置 BS=1，允许每次发送一个 CF。两条 CF 都携带 7 字节有效载荷。

```mermaid
sequenceDiagram
    participant A as ECUA 发送端
    participant B as ECUB 接收端
    A->>B: 0x3EF FF（10 14 CA 01 02 03 04 05）
    B-->>A: 0x23A FC（30 01 7F）
    A->>B: 0x3EF CF1（21 06 07 08 09 0A 0B 0C）
    B-->>A: 0x23A FC（30 01 7F）
    Note over A,B: CF1 与 CF2 按 127 ms 的 STmin 设置调度
    A->>B: 0x3EF CF2（22 0D 0E 0F 10 11 12 13）
    Note over B: 收齐 20 字节，上交 UDS
```

## 5. CAN 底层代码说明

### 5.1 CAN_TX、发送中断和超时

1. `CAN_P_TX_Task()` 检查 `ESR.BOFF`。Bus-off 期间延时 10 tick 后再检查。工程启用了 `AutoBusOff`，控制器按总线恢复条件退出 Bus-off。
2. 从 `Queue_CanISOtoTx` 取一条发送请求，开启 `CAN_IT_TX_MAILBOX_EMPTY` 通知，再调用 `HAL_CAN_Transmit()`。这个封装调用 `HAL_CAN_AddTxMessage()`，`HAL_OK` 在此处表示帧已提交到硬件邮箱。`TxMailbox` 返回对应邮箱的位掩码。
3. 启用发送通知后，三个邮箱的 `RQCPx` 共用一个发送 IRQ。`USB_HP_CAN1_TX_IRQHandler()` 调用 `HAL_CAN_IRQHandler()`。HAL 从 `TSR` 快照区分成功、发送错误、仲裁失败和取消，再分别处理。
4. 确认发送成功后，对应的 `HAL_CAN_TxMailbox[0–2]CompleteCallback()` 关闭该发送通知并释放 `TX_Flag`。`CAN_TX` 取到信号量后将本帧放入 `Queue_TxDatas`，供 OLED 显示。
5. 等待 1000 tick 后仍未取到信号量，就关闭通知并把邮箱位掩码记为 `abort_mailbox`。下轮先通过 `HAL_CAN_IsTxMessagePending()` 检查该邮箱。仍有请求时调用 `HAL_CAN_AbortTxRequest()` 并等待释放。空闲后清理完成标志，尝试取走残留信号量，再接收下一条请求。当前工程关闭硬件自动重传。

| 位 | 作用 |
|---|---|
| `TXRQx` | 发送请求位，提交邮箱时置位，位于邮箱标识寄存器 |
| `TMEx` | `CAN_TSR` 的发送邮箱空闲位。发送完成、发送失败或取消后邮箱都可能转为空闲 |
| `RQCPx` | `CAN_TSR` 的请求完成事件位。硬件在请求结束时设置它，软件向该位写 `1` 清除事件 |
| `TXOKx` | `CAN_TSR` 的发送成功位。HAL 用它判断是否调用成功回调 |
| `ALSTx` / `TERRx` | 仲裁失败与发送错误标志，辅助区分请求完成的结果 |
| `ABRQx` | 取消请求位，由 `HAL_CAN_AbortTxRequest()` 设置 |

**为什么在任务里读不到 TXOK。** 当前 HAL 中断处理函数先把 `TSR` 读到局部变量 `tsrflags`，再写 `RQCPx` 清完成事件。清除会连带清掉该邮箱的 `TXOKx`、`ALSTx`、`TERRx`，HAL 随后用 **清除前的快照**判断成功。所以调试成功事件时，观察 `tsrflags` 或进入成功回调。`CAN_TX` 中曾经直接读取 `TXOKx` 的 `switch` 目前处于注释状态。本版以成功回调释放的 `TX_Flag` 作为软件确认。 [RM0008 发送状态寄存器](https://www.st.com/resource/en/reference_manual/rm0008-stm32f103xx-advanced-armbased-32bit-mcus-stmicroelectronics.pdf#page=679)

### 5.2 CAN_RX、接收 FIFO 和中断

bxCAN 有 **两个接收 FIFO**，分别为 FIFO0 和 FIFO1，每个可暂存 3 条报文。A 启用 Bank 0/1 并将匹配帧送到 FIFO0。软件启用了两路消息挂起通知，FIFO0 通过 `USB_LP_CAN1_RX0_IRQHandler()`，FIFO1 通过 `CAN1_RX1_IRQHandler()` 进入 HAL。

1. `HAL_CAN_RxFifo0MsgPendingCallback()` 或 `HAL_CAN_RxFifo1MsgPendingCallback()` 调用 `HAL_CAN_GetRxFifoFillLevel()`，循环读取 FIFO 内的帧。
2. `HAL_CAN_Receive()` 封装 `HAL_CAN_GetRxMessage()`，取出头和数据并释放该 FIFO 的输出邮箱。回调使用 0 超时将 `RxDatas` 放入 `Queue_FIFOToRX`。
3. `CAN_RX` 从该队列读取，再写入 `Queue_CanRxToIsoTp`。A 轮询 `CAN_FLAG_FOV0`，发现溢出后清除。B 使用 FIFO1 时检查 `CAN_FLAG_FOV1`。Bus-off 期间 `CAN_RX` 会延时并重查 `ESR.BOFF`。

`CAN_RF0R` 和 `CAN_RF1R` 的 `FMP` 表示对应硬件 FIFO 内待取的帧数，`FULL` 表示 FIFO 满，`FOVR` 表示硬件 FIFO 溢出，`RFOM` 用于释放输出邮箱。调试时将硬件 FIFO 深度和 `Queue_FIFOToRX` 的软件队列占用分开观察。CAN TX、RX0、RX1 的 NVIC 优先级均为 5，与本工程允许调用 FreeRTOS API 的中断优先级边界一致。 [RM0008 接收 FIFO 寄存器](https://www.st.com/resource/en/reference_manual/rm0008-stm32f103xx-advanced-armbased-32bit-mcus-stmicroelectronics.pdf#page=679)

## 6. CAN_ESR 错误状态与调试

### 6.1 读取 TEC、REC、LEC 和状态标志

在 ST-LINK 调试器中观察 `hcan.Instance->ESR`。STM32F103 的 CAN1 基址为 `0x40006400`，`ESR` 偏移为 `0x18`，所以寄存器地址为 `0x40006418`。GDB 中执行 `p/x hcan.Instance->ESR`，即可查看十六进制值。

| 字段 | 位 | 怎么理解 |
|---|---|---|
| `REC` | `[31:24]` | 接收错误计数，由硬件按协议规则累计，成功接收后可以回落 |
| `TEC` | `[23:16]` | 发送错误计数的低 8 位，内部计数器可以超过寄存器字段的 8 位范围 |
| `LEC` | `[6:4]` | 最近错误代码，成功收发后硬件可将其清零 |
| `BOFF` | `[2]` | Bus-off。内部 TEC 超过 255 时置位，节点退出总线通信 |
| `EPVF` | `[1]` | 错误被动。TEC 或 REC 达到 128 时置位，节点仍可收发 |
| `EWGF` | `[0]` | 错误预警。TEC 或 REC 达到硬件警告阈值时置位 |

寄存器宜先读取一次，再从同一份快照提取字段。TEC 和 REC 的增减量与错误类型有关，调试时结合多个采样值判断趋势。 [RM0008 错误状态寄存器](https://www.st.com/resource/en/reference_manual/rm0008-stm32f103xx-advanced-armbased-32bit-mcus-stmicroelectronics.pdf#page=682)

```c
const uint32_t esr = hcan.Instance->ESR;
const uint32_t rec = (esr >> 24U) & 0xFFU;
const uint32_t tec = (esr >> 16U) & 0xFFU;
const uint32_t lec = (esr >>  4U) & 0x07U;
const uint32_t boff = (esr >> 2U) & 1U;
const uint32_t epvf = (esr >> 1U) & 1U;
const uint32_t ewgf = esr & 1U;
```

### 6.2 LEC 的 3 位错误码

| LEC | 含义 | 调试时怎么看 |
|---:|---|---|
| 0 | 无错误 | 结合 TEC、REC 与实时队列判断运行状态 |
| 1 | 位填充错误 | 在需要位填充的帧段检测到连续同值位异常 |
| 2 | 帧格式错误 | 固定格式的位或分隔符出现异常 |
| 3 | ACK 错误 | 发送端在 ACK 槽未收到显性确认 |
| 4 | 隐性位错误 | 在应采到显性 0 的位置采到了隐性 1 |
| 5 | 显性位错误 | 在应采到隐性 1 的位置采到了显性 0 |
| 6 | CRC 错误 | 接收端计算出的 CRC 与收到的值不一致 |
| 7 | 软件写入的标记 | 可用于观察硬件是否记录了新错误 |

仲裁字段和 ACK 槽允许其他节点覆盖隐性位，控制器按这些字段的规则判断。`LEC` 记录单次错误类型，TEC、REC 和状态位用来观察累积程度。 [Bosch CAN 2.0 错误处理](https://tekeye.uk/downloads/can2spec.pdf#page=60)

**B 板实例。** 之前读到 `ESR = 0x00F00053`。按位读取，`REC=0`、`TEC=240`、`LEC=5`、`EWGF=1`、`EPVF=1`、`BOFF=0`。这条快照表明 B 当时处于错误被动，最近记录的是显性位错误。后续同一固件恢复收发、错误计数归零。要进一步定位异常发生在 B 的 TXD、RXD 还是 CAN 总线上，需要复现时的波形。

### 6.3 按通信链路定位

| 现象 | 建议观察点 |
|---|---|
| 准备烧录或联调 | 先确认当前 Git 分支，再构建该分支的 `build/Debug/CAN_ISOTP.elf`，核对 ST-LINK 对应的板子。分支共用同名输出文件 |
| 发帧任务没有显示成功 | 从 `Queue_CanISOtoTx`、`HAL_CAN_AddTxMessage()`、邮箱完成 IRQ 和 `TX_Flag` 逐级检查。记录同一故障时段的 `ESR` |
| 能看到 FF，但迟迟没有 CF | 在接收端核对 FIFO、FF 会话以及反向 CAN ID 的 FC。在发送端检查 `Queue_FC`、FS、BS 与 STmin |
| 总线上有帧，应用层收不到 | 检查对端标准/扩展帧格式、过滤器和 FIFO 分配，再看 `Queue_FIFOToRX`、`Queue_CanRxToIsoTp`、`expected_sn` 和 `QueueISOtoUDS` |
| OLED 上的 SN 跳号或画面滞后 | 优先对照 CAN 总线捕获和接收队列。OLED 以约 50 tick 的任务延时轮询，显示队列也可能积压或满 |

### 6.4 当前实现边界

当前示例以受控报文和 CTS 路径做三板联调。`ISO_TP_TX` 在 FF、CF 入队后推进流程，CAN_TX 的发送确认通过显示队列留存。首个 FC 有来源判断，块间 FC 当前只检查首字节和解码内容。`WAIT`、块间路由校验和接收长度边界仍有待完善。`BS_0` 在当前头文件中定义为 `0xFF`，协议的无限块模式在线路上使用 `0x00`。A 的接收策略实际使用 `BS_1`。`uds_data` 容量为 35 字节，当前发送长度判断为 `total_len < 35`，35 字节的用例会被拒绝。

## 7. 源码索引

| 路径 | 内容 |
|---|---|
| `Core/Src/main.c`、`Core/Src/can.c` | 启动、系统时钟、CAN 初始化、GPIO 和 NVIC |
| `Core/Src/freertos.c`、`Core/Inc/FreeRTOSConfig.h` | 七个任务、队列、信号量、节拍和堆配置 |
| `Core/Src/stm32f1xx_it.c`、`Core/Inc/stm32f1xx_it.h` | CAN IRQ、收发回调、`TxDatas` 与 `RxDatas` |
| `HardWare/CAN/CAN_Driver.c` | 过滤器与 HAL 收发封装 |
| `ISO_TP/ISO_TP.c`、`ISO_TP/ISO_TP.h` | 路由表、帧编解码和接收会话结构 |
| `UDS/UDS.h` | 应用有效载荷结构 |
| `HardWare/OLED/OLED.c` | OLED 显存、绘制和刷新 |
| `Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_can.c` | HAL 邮箱状态快照、完成回调分派和接收 FIFO 读取 |

构建入口由 `CMakePresets.json` 提供。构建环境可调用支持 ARM 的 CMake、Ninja 和 `arm-none-eabi-gcc` 时，使用 Debug 预设生成对应 ELF。

```bash
cmake --preset Debug
cmake --build --preset Debug
```

后续补充UDS业务内容.
ISO-TP 普通寻址和流控字段的协议背景见 [ISO 15765-2（ISO-TP）Linux 内核文档](https://docs.kernel.org/networking/iso15765-2.html)。

