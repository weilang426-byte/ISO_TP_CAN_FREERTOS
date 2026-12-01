#include "ISO_TP.h"
#include "stm32f1xx_hal_def.h"
#include <string.h>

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



/** @brief Encode a first frame
  * @param payload Pointer to the payload data
  * @param len Length of the payload data
  * @param data Pointer to the encoded data frame
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_IsoTp_EncodeFF(const uint8_t* payload,uint8_t len,uint8_t data[8])
{

}




/** @brief Encode a consecutive frame
  * @param payload Pointer to the payload data
  * @param len Length of the payload data
  * @param data Pointer to the encoded data frame
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_IsoTp_EncodeCF(const uint8_t* payload,uint8_t len,uint8_t data[8])
{

}



/** @brief Encode a flow control frame
  * @param payload Pointer to the payload data
  * @param len Length of the payload data
  * @param data Pointer to the encoded data frame
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_IsoTp_EncodeFC(const uint8_t* payload,uint8_t len,uint8_t data[8])
{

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