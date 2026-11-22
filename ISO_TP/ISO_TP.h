#ifndef ISO_TP_H
#define ISO_TP_H
#include "main.h"
#include "cmsis_os.h"
#include "stm32f1xx_it.h"
//ISO层目前先封装单帧，打包单帧。（8字节）

//第一个参数为上层传来的数据，第二个参数为数据的长度，第三个参数为打包好的数据帧
HAL_StatusTypeDef HAL_IsoTp_EncodeSF(const uint8_t* payload,uint8_t len,uint8_t data[8]);//单帧
HAL_StatusTypeDef HAL_IsoTp_EncodeFF(const uint8_t* payload,uint8_t len,uint8_t data[8]);//首帧
HAL_StatusTypeDef HAL_IsoTp_EncodeCF(const uint8_t* payload,uint8_t len,uint8_t data[8]);//连续帧
HAL_StatusTypeDef HAL_IsoTp_EncodeFC(const uint8_t* payload,uint8_t len,uint8_t data[8]);//流控帧



//解包
HAL_StatusTypeDef HAL_IsoTp_DecodeSF(const uint8_t data[8], uint32_t dlc,
                                     uint8_t payload[7], uint8_t *len);//dlc始终是8，len是交给上层的数据长度

#endif /*ISO_TP_H*/