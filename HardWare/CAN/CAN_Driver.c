#include "CAN_Driver.h"



/**
 *
 * @return 返回过滤器配置状态，成功为HAL_OK
 * @retval 配置过滤器，共14个
 */
HAL_StatusTypeDef HAL_CAN_Filter(void) {

  CAN_FilterTypeDef FilterStructure;
/*ECUA:过滤器0/1，使用FIFO0*/
  //目前接收0x23A 0x12B 0x2E5A4D0 0x135ACD1
  FilterStructure.FilterBank = 0;//第0个过滤器 配置ECUA

  //16位屏蔽模式
  FilterStructure.FilterMode =CAN_FILTERMODE_IDMASK;//列表模式还是屏蔽模式 
  FilterStructure.FilterScale =CAN_FILTERSCALE_16BIT;//16位还是32位 目前16

  //高位和低位分别是什么，Mask位1表示必须匹配 0x23A 0x12B
  FilterStructure.FilterIdHigh = (0x023A <<5) |0x00;
  FilterStructure.FilterIdLow =(0x012B<<5)|0x00;
  FilterStructure.FilterMaskIdHigh =0xFFFF;
  FilterStructure.FilterMaskIdLow =0xFFFF;

  FilterStructure.FilterFIFOAssignment =CAN_FILTER_FIFO0;//指定两个接收邮箱中的一个 FIFO0

  //启动
  FilterStructure.FilterActivation = CAN_FILTER_ENABLE;


  HAL_CAN_ConfigFilter(&hcan, &FilterStructure);//返回执行结果



  FilterStructure.FilterBank = 1;//第0个过滤器 配置ECUA

  //32位列表  0x2E5A4D0 0x135ACD1
  FilterStructure.FilterMode =CAN_FILTERMODE_IDLIST;//列表模式还是屏蔽模式 
  FilterStructure.FilterScale =CAN_FILTERSCALE_32BIT;//16位还是32位 目前16

  //高位和低位分别是什么
  FilterStructure.FilterIdHigh = (((0x02E5A4D0<<3) |0x04) >> 16) & 0xFFFF; 
  FilterStructure.FilterIdLow =((0x02E5A4D0<<3) |0x04) & 0xFFFF;
  FilterStructure.FilterMaskIdHigh =(((0x0135ACD1<<3) |0x04) >> 16) & 0xFFFF;
  FilterStructure.FilterMaskIdLow =((0x0135ACD1<<3) |0x04) & 0xFFFF;

  FilterStructure.FilterFIFOAssignment =CAN_FILTER_FIFO0;//指定两个接收邮箱中的一个 FIFO0

  //启动
  FilterStructure.FilterActivation = CAN_FILTER_ENABLE;


  HAL_CAN_ConfigFilter(&hcan, &FilterStructure);//返回执行结果





//ECUB 使用过滤器2/3，过滤ID 0x3EF  0x103 0x32546BC  0x135ACD1 使用FIFO1
   /* FilterStructure.FilterBank = 2;//第0个过滤器 配置ECUA

  //16位屏蔽模式 
  FilterStructure.FilterMode =CAN_FILTERMODE_IDMASK;//列表模式还是屏蔽模式 
  FilterStructure.FilterScale =CAN_FILTERSCALE_16BIT;//16位还是32位 目前16

  //高位和低位分别是什么，Mask位1表示必须匹配 0x23A 0x12B
  FilterStructure.FilterIdHigh = (0x03EF <<5) |0x00;
  FilterStructure.FilterIdLow =(0x0103<<5)|0x00;
  FilterStructure.FilterMaskIdHigh =0xFFFF;
  FilterStructure.FilterMaskIdLow =0xFFFF;

  FilterStructure.FilterFIFOAssignment =CAN_FILTER_FIFO1;//指定两个接收邮箱中的一个 FIFO0

  //启动
  FilterStructure.FilterActivation = CAN_FILTER_ENABLE;


  HAL_CAN_ConfigFilter(&hcan, &FilterStructure);//返回执行结果


  FilterStructure.FilterBank = 3;//第0个过滤器 配置ECUA

  //32位列表  0x32546BC 0x135ACD1
  FilterStructure.FilterMode =CAN_FILTERMODE_IDLIST;//列表模式还是屏蔽模式 
  FilterStructure.FilterScale =CAN_FILTERSCALE_32BIT;//16位还是32位 目前16

  //高位和低位分别是什么
  FilterStructure.FilterIdHigh = (((0x032546BC<<3) |0x04) >> 16) & 0xFFFF; 
  FilterStructure.FilterIdLow =((0x032546BC<<3) |0x04) & 0xFFFF;
  FilterStructure.FilterMaskIdHigh =(((0x0135ACD1<<3) |0x04) >> 16) & 0xFFFF;
  FilterStructure.FilterMaskIdLow =((0x0135ACD1<<3) |0x04) & 0xFFFF;

  FilterStructure.FilterFIFOAssignment =CAN_FILTER_FIFO1;//指定两个接收邮箱中的一个 FIFO0

  //启动
  FilterStructure.FilterActivation = CAN_FILTER_ENABLE;
  HAL_CAN_ConfigFilter(&hcan, &FilterStructure);//返回执行结果 */




  //ECUC 使用过滤器4/5，过滤ID 0x3A0  0x249 0x32546BC  0x2E5A4D0 使用FIFO0
/*   FilterStructure.FilterBank = 4;//
  //16位屏蔽模式 
  FilterStructure.FilterMode =CAN_FILTERMODE_IDMASK;//列表模式还是屏蔽模式 
  FilterStructure.FilterScale =CAN_FILTERSCALE_16BIT;//16位还是32位 目前16

  //高位和低位分别是什么，Mask位1表示必须匹配 0x23A 0x12B
  FilterStructure.FilterIdHigh = (0x03A0 <<5) |0x00;
  FilterStructure.FilterIdLow =(0x0249<<5)|0x00;
  FilterStructure.FilterMaskIdHigh =0xFFFF;
  FilterStructure.FilterMaskIdLow =0xFFFF;

  FilterStructure.FilterFIFOAssignment =CAN_FILTER_FIFO0;//指定两个接收邮箱中的一个 FIFO0

  //启动
  FilterStructure.FilterActivation = CAN_FILTER_ENABLE;


  HAL_CAN_ConfigFilter(&hcan, &FilterStructure);//返回执行结果


  FilterStructure.FilterBank = 5;//

  //32位列表  0x2E5A4D0 0x32546BC
  FilterStructure.FilterMode =CAN_FILTERMODE_IDLIST;//列表模式还是屏蔽模式 
  FilterStructure.FilterScale =CAN_FILTERSCALE_32BIT;//16位还是32位 目前16

  //高位和低位分别是什么
  FilterStructure.FilterIdHigh = (((0x032546BC<<3) |0x04) >> 16) & 0xFFFF; 
  FilterStructure.FilterIdLow =((0x032546BC<<3) |0x04) & 0xFFFF;
  FilterStructure.FilterMaskIdHigh =(((0x02E5A4D0<<3) |0x04) >> 16) & 0xFFFF;
  FilterStructure.FilterMaskIdLow =((0x02E5A4D0<<3) |0x04) & 0xFFFF;

  FilterStructure.FilterFIFOAssignment =CAN_FILTER_FIFO0;//指定两个接收邮箱中的一个 FIFO0

  //启动
  FilterStructure.FilterActivation = CAN_FILTER_ENABLE;
  HAL_CAN_ConfigFilter(&hcan, &FilterStructure);//返回执行结果  */
  

}


/**
 *
 * @param TxHeader 发送报文帧头，包含STDID EXTID等基本信息
 * @param TxData 发送数据，最多8Byte
 * @param TxMailbox 发送完成后返回邮箱号，0x01邮箱0 0x02邮箱1 0x04邮箱2 CAN_TX_MAILBOX0/1/2
 * @return 返回发送状态
 */
HAL_StatusTypeDef HAL_CAN_Transmit(CAN_TxHeaderTypeDef* TxHeader,uint8_t* TxData, uint32_t* TxMailbox) {
  
  if(TxHeader == NULL || TxData == NULL || TxMailbox == NULL)
  {
    return HAL_ERROR;
  }
  *TxMailbox = 0U;
  
  return HAL_CAN_AddTxMessage(&hcan, TxHeader, TxData, TxMailbox);//发送出去
  //调用方在返回HAL_OK后使用邮箱号。

}


/**
 *
 * @param RxHeader 接收报文帧头，包含STDID EXTID等基本信息
 * @param RxData 接收数据，最多8Byte
 * @return 返回接收状态
 */
HAL_StatusTypeDef HAL_CAN_Receive(CAN_RxHeaderTypeDef* RxHeader,uint8_t* RxData) {//FIFO0

  //从过滤器0中取帧
  if (HAL_CAN_GetRxFifoFillLevel(&hcan,CAN_RX_FIFO0) != 0)//获取指定接收 FIFO 中待读取报文的数量
  {
    return HAL_CAN_GetRxMessage(&hcan,CAN_RX_FIFO0, RxHeader,RxData);//从指定接收 FIFO 读取最早的一帧报文
  }else if (HAL_CAN_GetRxFifoFillLevel(&hcan,CAN_RX_FIFO1) != 0)
  {
    return HAL_CAN_GetRxMessage(&hcan,CAN_RX_FIFO1, RxHeader,RxData);//从指定接收 FIFO 读取最早的一帧报文
  }
}



/* 任务的流程
  //初始化CAN
  HAL_CAN_Init(&hcan);

  HAL_CAN_ActivateNotification(
    &hcan,
    CAN_IT_RX_FIFO0_MSG_PENDING
);//开启FIFO0接收中断通知

  HAL_CAN_Filter();//过滤器0的配置
  HAL_CAN_Start(&hcan);//启动CAN外设
  */




  //后续目标， 实现CAN的同时发送和接收，利用freertos，先不考虑遥控帧
  //后续实现ISOTP，先实现单帧通信。