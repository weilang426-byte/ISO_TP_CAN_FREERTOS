#ifndef _PUBLIC_H
#define _PUBLIC_H

//公共头文件 防止循环依赖

//////////////////////////////////////////////////////////*ISO-TP层*/
//定义ECU的地址，一共三个ECU A B C,设计物理寻址和功能寻址
enum {
    ECUA = 0x3A,
    ECUB = 0x3B,
    ECUC = 0x3C,
    ECUGroup_AB = 0x4A,
    ECUGroup_AC = 0x4B,
    ECUGroup_BC = 0x4C
};


enum{//区分物理地址和功能寻址
    physical = 0x5A,
    functional = 0x5B
};


typedef enum {
    ISOTP_OK = 0,//正确
    ISOTP_PENDING = 1,//待处理
    /* ---- 协议层：ISO 15765-2 定义的 N_Result ---- */
    ISOTP_ERR_TIMEOUT_A   = -1,  /* 发送方/接收方本地超时 (N_As / N_Ar) */
    ISOTP_ERR_TIMEOUT_BS  = -2,  /* 等待下一个流控帧 FC 超时 (N_Bs) */
    ISOTP_ERR_TIMEOUT_CR  = -3,  /* 等待下一个连续帧 CF 超时 (N_Cr) */

    ISOTP_ERR_WRONG_SN    = -4,  /* 连续帧序列号不匹配 */
    ISOTP_ERR_INVALID_FS  = -5,  /* 收到非法流控状态 (FS 不是 0/1/2) */
    ISOTP_ERR_UNEXP_PDU   = -6,  /* 在错误的时机收到了不该出现的 PDU */
    ISOTP_ERR_WFT_OVRN    = -7,  /* 连续 WAIT 流控帧次数超过 N_WFTmax */
    ISOTP_ERR_BUFFER_OVFLW = -8, /* 接收缓冲区不足（首帧声明长度 > 可用空间） */
    ISOTP_ERR_ERROR       = -9,  /* 协议层一般性错误 */

    /* ---- 实现层：协议栈/驱动特有错误 ---- */
    ISOTP_ERR_NO_FREE_FILTER   = -10, /* 无空闲 CAN 滤波器可用 */
    ISOTP_ERR_NO_NET_BUF_LEFT  = -11, /* 无空闲网络缓冲区 */
    ISOTP_ERR_NO_BUF_DATA_LEFT = -12, /* 缓冲区剩余空间不足 */
    ISOTP_ERR_NO_CTX_LEFT      = -13, /* 无空闲传输上下文 */
    ISOTP_ERR_RECV_TIMEOUT     = -14, /* 接收整体超时（非协议内 N_Cr） */

    /* ---- 底层 CAN 错误（可选，用于完整链路） ---- */
    ISOTP_ERR_CAN_BUS_ERROR    = -20, /* CAN 总线错误（位错误/仲裁丢失等） */
    ISOTP_ERR_CAN_TX_FULL      = -21, /* CAN 发送邮箱已满 */
    ISOTP_ERR_CAN_NO_MEMORY    = -22, /* CAN 驱动内存不足 */

    /*----映射表未找到记录-----*/
    ISOTP_ERR_YSBNULL = -23
} IsotpState;


//////////////////////////////////////////////////////////*UDS层*/
//UDS payload结构体


//UDS发送数据时的两种状态，不参与下层通信。
typedef enum {
    UDS_STATUS_READY = 0x00,   //数据就绪待发送
    UDS_STATUS_WAITING = 0x01,  //等待结果态。
} UdsTxStatus;


/*UDS层数据*/
typedef struct
{
    uint8_t ID;
    uint8_t SA;
    uint8_t TA;
    uint8_t Type;
    uint8_t uds_data[35];
    uint8_t uds_len;

}uds_payload;

/*帧类型*/
typedef enum
{
    ISOTP_FRAME_SF = 0x0,
    ISOTP_FRAME_FF = 0x1,
    ISOTP_FRAME_CF = 0x2,
    ISOTP_FRAME_FC = 0x3
} IsoTpFrameType;

typedef struct
{
    uint8_t id;//这条ID的对应数据是否成功通过CAN总线发出。
    IsotpState isotp_error;
} IsotptoUDSResult;//ISOTP层传给UDS层的结果结构体

typedef struct
{
    uint8_t id;
    IsoTpFrameType frame_type;
    uint8_t sn;
    IsotpState isotp_error;
} CANTXtoISOTPResult;//CANTX传给ISOTP层的结果结构体




/*ISO发送会话多帧上下文。*/
typedef struct {
    uds_payload message;      // 数据放在 message.uds_data，已收长度放在 message.uds_len
    uint16_t total_len;       // 这一条 FF 声明的总长度
    uint8_t expected_sn;      // 下一条 CF 应该是什么序号
    uint8_t active;           // 1 表示这一路已收到 FF，正在等 CF
    uint8_t BS_Count;         // 当前这一次接收流控帧的上限数量。
} IsoTpRxSession;



#endif /* _PUBLIC_H */