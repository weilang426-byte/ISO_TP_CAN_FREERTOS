#include "ISO_TP.h"
#include "stm32f1xx_hal_def.h"
#include <string.h>



//发送方在ISO-TP封装单帧时要确定CANID，要查找这个映射表；
//发送方根据UDS发来的源地址和目标地址以及类型进行查找，找到CANID
//接收方将CAN报文发送给ISO-TP层时，要通过CANID查找映射表才知道是谁发来的报文。
//接收方根据CANID找到发送方

IsoTpN_AI routes[] = 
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


UDS_NodeMap g_uds_node_map[] = {
    { 0x3A, "ECUA" },
    { 0x3B, "ECUB" },
    { 0x3C, "ECUC" },
    { 0x4A, "ECUGroup_AB" },
    { 0x4B, "ECUGroup_AC" },
    { 0x4C, "ECUGroup_BC" }
};




/** @brief Select the frame type for transmission
  * @param total_len The total length of the data to be transmitted
  * @param State The selected frame type
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_IsoTp_SelectTxFrameType(uint16_t total_len,IsoTpFrameType *State)
{

  if(total_len <= 7) *State = ISOTP_FRAME_SF;
  else if(total_len > 7 && total_len < 35) *State = ISOTP_FRAME_FF;
  else return HAL_ERROR;

  return HAL_OK;
}









/** @brief Encode a single frame
  * @param payload 来自上层UDS的数据
  * @param len 数据的长度
  * @param data 封装为单帧的数据
  * @retval 返回封装状态
  */
HAL_StatusTypeDef HAL_IsoTp_EncodeSF(const uint8_t* payload,uint8_t len,uint8_t data[8])
{
    /*涉及N_PCI，N_Data*/
    if(payload == NULL || len == 0 || len > 7) return HAL_ERROR;
    //第一个字节的前4位为0b0000  后4位是数据长度
    memset(data, 0, 8);//先将data数据的8个字节都填充0
    memcpy(&data[1],payload,len);//从payload复制len字节到data[1]开头的7位数组中，N_Data

    //len只能在1-7之间
    data[0] = 0x00 | len;//N_PCI

    return HAL_OK;
}

//memset memcpy





/** @brief 封装首帧SF
  * @param payload 来自上层UDS的数据，完整报文
  * @param total_len 数据的总长度
  * @param data 封装为首帧的数据
  * @retval 返回封装状态
  */
HAL_StatusTypeDef HAL_IsoTp_EncodeFF(const uint8_t *payload, uint16_t total_len, uint8_t data[8])
{
  //FF 和 CF 属于同一次多帧传输，共用同一个 payload，等待接收方发送流控帧后，才会继续发送 CF
  if(payload == NULL || total_len <= 7 || total_len > 4095) return HAL_ERROR;

  //FF的前两个字节是N_PCI，后面6个字节是N_Data，前4位是0001 后8位是数据长度。
  data[0] = 0x10 | (total_len >> 8);//前4位是0001，后4位是数据长度的高4位
  data[1] = total_len & 0xFF;//数据长度的低8位

  //N_DATA
  memcpy(&data[2],payload,6);//将payload的前6个字节复制到data[2]开始的6个字节中，N_Data

  return HAL_OK;

}



/** @brief 封装连续帧CF
  * @param chunk 指向本帧要发送的片段的起始位开始的数据,由发送任务移动指针，FF不需要管
  * @param chunk_len 改连续帧的数据长度，最多为7字节。
  * @param sn 序列号，第几个连续帧，最多为15
  * @param data 封装为连续帧的数据
  * @retval 返回封装状态
  */
HAL_StatusTypeDef HAL_IsoTp_EncodeCF(const uint8_t *chunk, uint8_t chunk_len, uint8_t sn, uint8_t data[8])
{
  if(chunk == NULL || chunk_len == 0 || chunk_len > 7 || sn > 15) return HAL_ERROR;
  data[0] = 0x20 | (sn & 0x0F);//前4位是0010，后4位是序列号

  memcpy(&data[1],chunk,chunk_len);//将chunk_len字节的数据复制到data[1]开始的7个字节中，N_Data

  return HAL_OK;

}




/** @brief 封装流控帧FC
  * @param fs 流控状态，0x00表示继续发送，0x01表示等待，0x02表示溢出
  * @param bs 窗口大小，表示接收方可以接收的连续帧数量
  * @param stmin 最小分隔时间，单位为毫秒，表示发送方在发送下一帧之前需要等待的时间
  * @param data 封装为流控帧的数据
  * @retval 返回封装状态
  */
HAL_StatusTypeDef HAL_IsoTp_EncodeFC(uint8_t fs, uint8_t bs, uint8_t stmin, uint8_t data[8])
{
  
  //封装流控帧 第一字节的前4位固定为0x03，后4位位留空状态。
  data[0] = 0x30 | (fs & 0x0F);//前4位是0011，后4位FS
  data[1] = bs;//窗口大小 
  data[2] = stmin;//最小分隔时间

  return HAL_OK;

}

/** @brief Decode a flow control frame
  * @param data 接收到的流控帧数据，8字节
  * @param fs 流控状态
  * @param bs 窗口大小
  * @param stmin 最小分隔时间
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_IsoTp_DecodeFC(const uint8_t data[8],uint8_t* fs, uint8_t* bs, uint8_t* stmin)
{
  if(data[0] >> 4 != 0x03) return HAL_ERROR;
  *fs = data[0] & 0x0F;
  *bs = data[1];
  *stmin = data[2];
  
  return HAL_OK;

}



/** @brief Decode a single frame
  * @param data 接收到的单帧SF数据，8字节
  * @param dlc 接收的数据长度，目前采用填充0的方式，所以始终是8
  * @param payload 解包得到的CAN数据。
  * @param len 实际需要交给上层的数据长度
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_IsoTp_DecodeSF(const uint8_t data[8], uint32_t dlc,uint8_t payload[7], uint8_t *len)
{
    //data[8]是输入，dlc是输入
    if(dlc == 0 || dlc > 8 ||data == NULL || payload == NULL) return HAL_ERROR;

    if(data[0] >> 4 != 0x00) return HAL_ERROR;//前4wei不是00，说明不是单帧 

    //计算数据长度
    uint8_t len_data = data[0] & 0x0F;//计算后4未
    if(len_data > 7 ||len_data <1) return HAL_ERROR;//长度超过7，说明不是单帧


    /*核心处理逻辑，将SF的N_Data存放到payload中，并把数据长度保存到len中*/
    memcpy(payload,&data[1],len_data);//payload不包含填充字节
    *len = len_data;//前len位是有效数据。

    return HAL_OK;

}


//发送方根据SATA Type查找记录，返回这条记录的地址，供封装时使用
const IsoTpN_AI *FindTxRoute(uint8_t n_sa, uint8_t n_ta, uint8_t ta_type)
{
  uint8_t i = 0;
  for(i = 0; i < 9; i++)
  {
    if(routes[i].N_SA == n_sa && routes[i].N_TA == n_ta && routes[i].N_TAType == ta_type)
    {
      break;
    }
  }
  if(i == 9) return NULL;//没有找到记录

  return &routes[i];


}

//接收方根据ide CANID查找记录，返回这条记录的地址，供封装时使用
const IsoTpN_AI *FindRxRoute(uint32_t ide, uint32_t can_id)
{
  uint8_t i = 0;
  for(i = 0; i < 9; i++)
  {
    if(routes[i].IDE == ide && routes[i].CAN_ID == can_id )
    {
      break;
    }
  }
  if(i == 9) return NULL;//没有找到记录
  return &routes[i];

}







const char *UDS_GetNodeName(uint8_t sa)
{
    for (uint8_t i = 0; i < sizeof(g_uds_node_map)/sizeof(g_uds_node_map[0]); i++)
    {
        if (g_uds_node_map[i].sa == sa)
            return g_uds_node_map[i].name;
    }
    return "UNKNOWN";
}














/** @brief Get the frame type of a received ISO-TP frame
  * @param data Pointer to the received data frame
  * @param dlc Length of the received data frame
  * @param frame_type Pointer to the variable to store the frame type
  * @retval 识别帧类型是SF还是FF还是CF还是FC，供读取时解包
  */
HAL_StatusTypeDef HAL_IsoTp_GetFrameType(const uint8_t data[8],uint32_t dlc,IsoTpFrameType *frame_type)
{
  if(dlc == 0 || dlc > 8 || data == NULL) return HAL_ERROR;

  if(data[0] >> 4 == 0x00) *frame_type = ISOTP_FRAME_SF;//0000 ****
  else if(data[0] >> 4 == 0x01) *frame_type = ISOTP_FRAME_FF;//首帧
  else if(data[0] >> 4 == 0x02) *frame_type = ISOTP_FRAME_CF;//连续帧
  else if(data[0] >> 4 == 0x03) *frame_type = ISOTP_FRAME_FC;//流控帧

  else return HAL_ERROR;



}



/** @brief Build a CAN transmission request from an ISO-TP route and frame data
  * @param IsoToTxData 封装好的ISOToTx数据，设置IDE等等
  * @param frame_data 打包好的SFFFFCCF
  * @param dlc 当前这个CAN帧的长度
  * @param tx_request 封装好的TxDatas数据。
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_IsoTp_BuildCanTxRequest(
    const IsoTpN_AI *IsoToTxData,
    const uint8_t *frame_data,
    uint32_t dlc,
    TxDatas *tx_request)
{
  CAN_TxHeaderTypeDef Txheader;


  //头的确定 soTpN_AI类型转换为TxHeader类型。然后实现帧和头的分装
  
  if(IsoToTxData == NULL || frame_data == NULL || dlc == 0 || dlc > 8) return HAL_ERROR;
    if(IsoToTxData->IDE ==CAN_ID_STD ) 
    {
      Txheader.IDE = CAN_ID_STD;
      Txheader.StdId = IsoToTxData->CAN_ID;

    }else {
      Txheader.IDE = CAN_ID_EXT;
      Txheader.ExtId = IsoToTxData->CAN_ID;
    }
    Txheader.RTR = CAN_RTR_DATA;
    Txheader.DLC = dlc;//数据长度 这里要包含N_PCI 所以3+1

    tx_request->TxHeader = Txheader;

    memcpy(tx_request->TxData,frame_data,dlc);//拷贝数据到TxDatas中

    return HAL_OK;


}