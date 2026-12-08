#ifndef ISO_TP_H
#define ISO_TP_H
#include "main.h"
#include "cmsis_os.h"
#include "stm32f1xx_it.h"
#include "UDS.h"
//ISO层目前先封装单帧，打包单帧。（8字节）

enum {//定义ECU的地址，一共三个ECU A B C,设计物理寻址和功能寻址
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


//映射表结构体
typedef struct {
    uint8_t  N_SA;       // 源地址
    uint8_t  N_TA;       // 目标 ECU 或功能组地址
    uint8_t  N_TAType;    // 物理寻址 / 功能寻址
    uint32_t IDE;        // CAN_ID_STD / CAN_ID_EXT
    uint32_t CAN_ID;     // CAN ID
} IsoTpN_AI;

typedef struct {
    uint8_t sa;
    const char *name;
} UDS_NodeMap;

static const UDS_NodeMap g_uds_node_map[] = {
    { 0x3A, "ECUA" },
    { 0x3B, "ECUB" },
    { 0x3C, "ECUC" },
    { 0x4A, "ECUGroup_AB" },
    { 0x4B, "ECUGroup_AC" },
    { 0x4C, "ECUGroup_BC" }
};




/*映射表*/
//发送方在ISO-TP封装单帧时要确定CANID，要查找这个映射表；
//发送方根据UDS发来的源地址和目标地址以及类型进行查找，找到CANID


//接收方将CAN报文发送给ISO-TP层时，要通过CANID查找映射表才知道是谁发来的报文。
//接收方根据CANID找到发送方

//vscode上有copilot可以给出内敛建议，请问这个可以用codex代替吗
static const IsoTpN_AI routes[] = 
{
    {ECUA,ECUB,physical,CAN_ID_STD,0x3EF},
    {ECUA,ECUC,physical,CAN_ID_STD,0x3A0},
    {ECUB,ECUA,physical,CAN_ID_STD,0x23A},
    {ECUB,ECUC,physical,CAN_ID_STD,0x249},
    {ECUC,ECUA,physical,CAN_ID_STD,0x12B},
    {ECUC,ECUB,physical,CAN_ID_STD,0x103},

    {ECUA,ECUGroup_BC,functional,CAN_ID_EXT,0x32546BC},
    {ECUB,ECUGroup_AC,functional,CAN_ID_EXT,0x2E5A4D0},
    {ECUC,ECUGroup_AB,functional,CAN_ID_EXT,0x135ACD1}
};


typedef struct {
    uds_payload message;      // 数据放在 message.uds_data，已收长度放在 message.uds_len
    uint16_t total_len;       // 这一条 FF 声明的总长度
    uint8_t expected_sn;      // 下一条 CF 应该是什么序号
    uint8_t active;           // 1 表示这一路已收到 FF，正在等 CF
    uint8_t BS_Count;         // 当前这一次接收流控帧的上限数量。
} IsoTpRxSession;






/*帧类型*/
typedef enum
{
    ISOTP_FRAME_SF = 0x0,
    ISOTP_FRAME_FF = 0x1,
    ISOTP_FRAME_CF = 0x2,
    ISOTP_FRAME_FC = 0x3
} IsoTpFrameType;


typedef enum
{
    CTS = 0x00,//继续发送
    WAIT = 0x01,//暂时等待
    OVFLW = 0x02 //终止传输。

}FS;//流控帧状态

typedef enum
{
    BS_0 = 0xFF,//不限制
    BS_1 = 0x01,
    BS_4 = 0x04,
    BS_8 = 0x08

}BS;//窗口大小，表示接收方可以接收的连续帧数量

typedef enum
{
    /* ---- 毫秒级 (0x00 ~ 0x7F) ---- */
    STMIN_0MS   = 0x00,   // 0 ms (最快，不限制)
    STMIN_1MS   = 0x01,   // 1 ms
    STMIN_2MS   = 0x02,   // 2 ms
    STMIN_5MS   = 0x05,   // 5 ms
    STMIN_10MS  = 0x0A,   // 10 ms (工程中最常用)
    STMIN_20MS  = 0x14,   // 20 ms
    STMIN_50MS  = 0x32,   // 50 ms
    STMIN_100MS = 0x64,   // 100 ms
    STMIN_127MS = 0x7F,   // 127 ms (标准协议规定的毫秒最大值)

    /* ---- 微秒级 (0xF1 ~ 0xF9) ---- */
    /* 注意：部分老旧 CAN 控制器不支持微秒级，收到后会按 127ms 处理 */
    STMIN_100US = 0xF1,   // 100 us
    STMIN_200US = 0xF2,   // 200 us
    STMIN_300US = 0xF3,   // 300 us
    STMIN_400US = 0xF4,   // 400 us
    STMIN_500US = 0xF5,   // 500 us
    STMIN_600US = 0xF6,   // 600 us
    STMIN_700US = 0xF7,   // 700 us
    STMIN_800US = 0xF8,   // 800 us
    STMIN_900US = 0xF9,   // 900 us

    /* ---- 默认推荐值 ---- */
    STMIN_DEFAULT = STMIN_0MS // 如果你希望全速发送，直接填 0x00


}STmin;

HAL_StatusTypeDef HAL_IsoTp_GetFrameType(
    const uint8_t data[8],
    uint32_t dlc,
    IsoTpFrameType *frame_type);


HAL_StatusTypeDef HAL_IsoTp_SelectTxFrameType(
    uint16_t total_len,
    IsoTpFrameType *frame_type);

/*发送方*/
// 单帧
HAL_StatusTypeDef HAL_IsoTp_EncodeSF(
    const uint8_t *payload, uint8_t len, uint8_t data[8]);

// 首帧
HAL_StatusTypeDef HAL_IsoTp_EncodeFF(
    const uint8_t *payload, uint16_t total_len, uint8_t data[8]);

// 连续帧
HAL_StatusTypeDef HAL_IsoTp_EncodeCF(
    const uint8_t *chunk, uint8_t chunk_len, uint8_t sn, uint8_t data[8]);

// 流控帧
HAL_StatusTypeDef HAL_IsoTp_EncodeFC(
    uint8_t fs, uint8_t bs, uint8_t stmin, uint8_t data[8]);


    
const char *UDS_GetNodeName(uint8_t sa);


/*接收方*/

HAL_StatusTypeDef HAL_IsoTp_DecodeFC(const uint8_t data[8],uint8_t* fs, uint8_t* bs, uint8_t* stmin);                                     


//查找函数(指针函数，返回值是指针) 从映射表中查找
const IsoTpN_AI *FindTxRoute(uint8_t n_sa, uint8_t n_ta, uint8_t ta_type);
const IsoTpN_AI *FindRxRoute(uint32_t ide, uint32_t can_id);




//TxHeader和数据分装为TxDatas类型
HAL_StatusTypeDef HAL_IsoTp_BuildCanTxRequest(
    const IsoTpN_AI *route,
    const uint8_t *frame_data,
    uint32_t dlc,
    TxDatas *tx_request);




#endif /*ISO_TP_H*/