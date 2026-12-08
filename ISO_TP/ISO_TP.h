#ifndef ISO_TP_H
#define ISO_TP_H
#include "main.h"
#include "cmsis_os.h"
#include "stm32f1xx_it.h"
#include "Public.h"

//ISO层目前先封装单帧，打包单帧。（8字节）



//映射表结构体
typedef struct {
    uint8_t  N_SA;       // 源地址
    uint8_t  N_TA;       // 目标 ECU 或功能组地址
    uint8_t  N_TAType;    // 物理寻址 / 功能寻址
    uint32_t IDE;        // CAN_ID_STD / CAN_ID_EXT
    uint32_t CAN_ID;     // CAN ID
} IsoTpN_AI;


/*映射表*/

extern IsoTpN_AI routes[];

/*OLED映射*/
typedef struct {
    uint8_t sa;
    const char *name;
} UDS_NodeMap;

extern UDS_NodeMap g_uds_node_map[];




/* ISO-TP 发送状态，共 5 个 */
typedef enum
{
    ISOTP_TX_STATE_IDLE = 0,         // 等待 UDS 发送请求
    ISOTP_TX_STATE_SEND_FRAME,       // 封装当前 SF、FF 或 CF，并提交给 CAN_TX
    ISOTP_TX_STATE_WAIT_CAN_RESULT,  // 等待当前帧的 CAN 发送结果
    ISOTP_TX_STATE_WAIT_FC,          // 等待对端的流控帧
    ISOTP_TX_STATE_WAIT_STMIN        // 等待下一条 CF 的可发送时刻
} IsoTpTxState;

/* ISO-TP 发送事件，共 7 类 */
typedef enum
{
    ISOTP_TX_EVENT_UDS_REQUEST = 0,  // 收到一条 UDS 发送请求
    ISOTP_TX_EVENT_CAN_TX_RESULT,    // 收到 CAN_TX 返回的发帧结果
    ISOTP_TX_EVENT_CAN_TIMEOUT,      // 限时内未收到本帧的发送结果
    ISOTP_TX_EVENT_FC_RECEIVED,      // 收到流控帧
    ISOTP_TX_EVENT_N_BS_TIMEOUT,     // 等待匹配的流控帧超时
    ISOTP_TX_EVENT_STMIN_ELAPSED,    // 到达下一条 CF 的可发送时刻
    ISOTP_TX_EVENT_CAN_BUS_OFF       // CAN 控制器进入 bus-off
} IsoTpTxEventType;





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
    STMIN_1 = 0x01,//最小分隔时间，
    STMIN_2 = 0x02,
    STMIN_F = 0xFF,//255ms

}STmin;













/**/
HAL_StatusTypeDef HAL_IsoTp_GetFrameType(
    const uint8_t data[8],
    uint32_t dlc,
    IsoTpFrameType *frame_type);



HAL_StatusTypeDef HAL_IsoTp_SelectTxFrameType(uint16_t total_len,IsoTpFrameType *State);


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



//解包
HAL_StatusTypeDef HAL_IsoTp_DecodeSF(const uint8_t data[8], uint32_t dlc,
                                     uint8_t payload[7], uint8_t *len);//dlc始终是8，len是交给上层的数据长度

HAL_StatusTypeDef HAL_IsoTp_DecodeFC(const uint8_t data[8],uint8_t* fs, uint8_t* bs, uint8_t* stmin);                                     

//查找函数(指针函数，返回值是指针)
const IsoTpN_AI *FindTxRoute(uint8_t n_sa, uint8_t n_ta, uint8_t ta_type);
const IsoTpN_AI *FindRxRoute(uint32_t ide, uint32_t can_id);



//映射输出图
const char *UDS_GetNodeName(uint8_t sa);


//TxHeader和数据分装为TxDatas类型
HAL_StatusTypeDef HAL_IsoTp_BuildCanTxRequest(
    const IsoTpN_AI *route,
    const uint8_t *frame_data,
    uint32_t dlc,
    TxDatas *tx_request);




#endif /*ISO_TP_H*/