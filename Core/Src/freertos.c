/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "OLED.h"
#include <stdint.h>
#include "CAN_Driver.h"
#include <string.h>
#include "UDS.h"
#include "ISO_TP.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

extern CAN_HandleTypeDef hcan;
extern uint8_t CAN_Transmit_Data_32Mask[6][8];
extern CAN_TxHeaderTypeDef MsgHeader_32Mask[6];
extern uint8_t CAN_Transmit_Data_32Mask_T[6][8];
extern CAN_TxHeaderTypeDef MsgHeader_32Mask_T[6];


/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
extern TxDatas TxHead_Data ;
extern RxDatas RxHead_Data ;
/* USER CODE END Variables */
/* Definitions for CAN_TX */
osThreadId_t CAN_TXHandle;
const osThreadAttr_t CAN_TX_attributes = {
  .name = "CAN_TX",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityHigh5,
};
/* Definitions for CAN_RX */
osThreadId_t CAN_RXHandle;
const osThreadAttr_t CAN_RX_attributes = {
  .name = "CAN_RX",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityHigh4,
};
/* Definitions for OLED_Shows */
osThreadId_t OLED_ShowsHandle;
const osThreadAttr_t OLED_Shows_attributes = {
  .name = "OLED_Shows",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityHigh4,
};
/* Definitions for ISO_TP_TX */
osThreadId_t ISO_TP_TXHandle;
const osThreadAttr_t ISO_TP_TX_attributes = {
  .name = "ISO_TP_TX",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityHigh6,
};
/* Definitions for UDS_TX */
osThreadId_t UDS_TXHandle;
const osThreadAttr_t UDS_TX_attributes = {
  .name = "UDS_TX",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityHigh7,
};
/* Definitions for ISO_TP_RX */
osThreadId_t ISO_TP_RXHandle;
const osThreadAttr_t ISO_TP_RX_attributes = {
  .name = "ISO_TP_RX",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityHigh3,
};
/* Definitions for UDS_RX */
osThreadId_t UDS_RXHandle;
const osThreadAttr_t UDS_RX_attributes = {
  .name = "UDS_RX",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityHigh2,
};
/* Definitions for Queue_TxDatas */
osMessageQueueId_t Queue_TxDatasHandle;
const osMessageQueueAttr_t Queue_TxDatas_attributes = {
  .name = "Queue_TxDatas"
};
/* Definitions for Queue_RxDatas */
osMessageQueueId_t Queue_RxDatasHandle;
const osMessageQueueAttr_t Queue_RxDatas_attributes = {
  .name = "Queue_RxDatas"
};
/* Definitions for Queue_CanISOtoTx */
osMessageQueueId_t Queue_CanISOtoTxHandle;
const osMessageQueueAttr_t Queue_CanISOtoTx_attributes = {
  .name = "Queue_CanISOtoTx"
};
/* Definitions for Queue_CanRxToIsoTp */
osMessageQueueId_t Queue_CanRxToIsoTpHandle;
const osMessageQueueAttr_t Queue_CanRxToIsoTp_attributes = {
  .name = "Queue_CanRxToIsoTp"
};
/* Definitions for QueueUDStoISO */
osMessageQueueId_t QueueUDStoISOHandle;
const osMessageQueueAttr_t QueueUDStoISO_attributes = {
  .name = "QueueUDStoISO"
};
/* Definitions for QueueISOtoUDS */
osMessageQueueId_t QueueISOtoUDSHandle;
const osMessageQueueAttr_t QueueISOtoUDS_attributes = {
  .name = "QueueISOtoUDS"
};
/* Definitions for Queue_FC */
osMessageQueueId_t Queue_FCHandle;
const osMessageQueueAttr_t Queue_FC_attributes = {
  .name = "Queue_FC"
};
/* Definitions for OLED_Mutex */
osMutexId_t OLED_MutexHandle;
const osMutexAttr_t OLED_Mutex_attributes = {
  .name = "OLED_Mutex"
};
/* Definitions for TX_Flag */
osSemaphoreId_t TX_FlagHandle;
const osSemaphoreAttr_t TX_Flag_attributes = {
  .name = "TX_Flag"
};
/* Definitions for RX_Flag */
osSemaphoreId_t RX_FlagHandle;
const osSemaphoreAttr_t RX_Flag_attributes = {
  .name = "RX_Flag"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void CAN_P_TX_Task(void *argument);
void CAN_P_RX_Task(void *argument);
void OLED_Shows_Task(void *argument);
void ISO_TP_TX_Task(void *argument);
void UDS_TX_Task(void *argument);
void ISO_TP_RX_Task(void *argument);
void UDS_RX_Task(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */
  /* Create the mutex(es) */
  /* creation of OLED_Mutex */
  OLED_MutexHandle = osMutexNew(&OLED_Mutex_attributes);

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* Create the semaphores(s) */
  /* creation of TX_Flag */
  TX_FlagHandle = osSemaphoreNew(1, 0, &TX_Flag_attributes);

  /* creation of RX_Flag */
  RX_FlagHandle = osSemaphoreNew(1, 0, &RX_Flag_attributes);

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of Queue_TxDatas */
  Queue_TxDatasHandle = osMessageQueueNew (4, sizeof(TxDatas), &Queue_TxDatas_attributes);

  /* creation of Queue_RxDatas */
  Queue_RxDatasHandle = osMessageQueueNew (4, sizeof(uds_payload), &Queue_RxDatas_attributes);

  /* creation of Queue_CanISOtoTx */
  Queue_CanISOtoTxHandle = osMessageQueueNew (10, sizeof(TxDatas), &Queue_CanISOtoTx_attributes);

  /* creation of Queue_CanRxToIsoTp */
  Queue_CanRxToIsoTpHandle = osMessageQueueNew (10, sizeof(RxDatas), &Queue_CanRxToIsoTp_attributes);

  /* creation of QueueUDStoISO */
  QueueUDStoISOHandle = osMessageQueueNew (10, sizeof(uds_payload), &QueueUDStoISO_attributes);

  /* creation of QueueISOtoUDS */
  QueueISOtoUDSHandle = osMessageQueueNew (10, sizeof(uds_payload), &QueueISOtoUDS_attributes);

  /* creation of Queue_FC */
  Queue_FCHandle = osMessageQueueNew (3, sizeof(RxDatas), &Queue_FC_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of CAN_TX */
  CAN_TXHandle = osThreadNew(CAN_P_TX_Task, NULL, &CAN_TX_attributes);

  /* creation of CAN_RX */
  CAN_RXHandle = osThreadNew(CAN_P_RX_Task, NULL, &CAN_RX_attributes);

  /* creation of OLED_Shows */
  OLED_ShowsHandle = osThreadNew(OLED_Shows_Task, NULL, &OLED_Shows_attributes);

  /* creation of ISO_TP_TX */
  ISO_TP_TXHandle = osThreadNew(ISO_TP_TX_Task, NULL, &ISO_TP_TX_attributes);

  /* creation of UDS_TX */
  UDS_TXHandle = osThreadNew(UDS_TX_Task, NULL, &UDS_TX_attributes);

  /* creation of ISO_TP_RX */
  ISO_TP_RXHandle = osThreadNew(ISO_TP_RX_Task, NULL, &ISO_TP_RX_attributes);

  /* creation of UDS_RX */
  UDS_RXHandle = osThreadNew(UDS_RX_Task, NULL, &UDS_RX_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_CAN_P_TX_Task */
/**
  * @brief  Function implementing the CAN_TX thread.
  * @param  argument: Not used
  * @retval 兼顾数据链路层与物理层
  */
/* USER CODE END Header_CAN_P_TX_Task */
void CAN_P_TX_Task(void *argument)
{
  /* USER CODE BEGIN CAN_P_TX_Task */
  TxDatas TxRequest_Data = {0};//接收ISO队列发来的数据：头+数据


  /* Infinite loop */
  for(;;)//接收来自ISO-TP层的数据，封装成CAN报文发送出去（兼顾数据链路层与物理层的内容）
  {

     //这里会有一个队列，接收来自上层的数据和经过映射表映射的头信息。 ISO-TP任务往队列里面放数据。
    if(osMessageQueueGet(Queue_CanISOtoTxHandle,&TxRequest_Data,0,osWaitForever)
    !=osOK) continue;//获取发送队列数据


    
    HAL_CAN_ActivateNotification(&hcan, CAN_IT_TX_MAILBOX_EMPTY);//开启通知
    HAL_CAN_Transmit(&TxRequest_Data.TxHeader,TxRequest_Data.TxData);
    //如果发送成功中断中释放二进制信号量TX_Flag,在这里判断然后将数据加入队列中。
    osSemaphoreAcquire(TX_FlagHandle, osWaitForever);//申请信号量
    
    //用于OLED显示
    TxHead_Data.TxHeader = TxRequest_Data.TxHeader;//结构体赋值
    memcpy(TxHead_Data.TxData, TxRequest_Data.TxData, 8);//入队列。

    //将数据加入队列 接收到的数据要么就是SF FF CF，Header都是一样的
    osMessageQueuePut(Queue_TxDatasHandle,&TxHead_Data,0,0);//将数据加入队列
    
    osDelay(15);//2秒发一次   

  }
  /* USER CODE END CAN_P_TX_Task */
}

/* USER CODE BEGIN Header_CAN_P_RX_Task */
/**
* @brief Function implementing the CAN_RX thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_CAN_P_RX_Task */
void CAN_P_RX_Task(void *argument)
{
  /* USER CODE BEGIN CAN_P_RX_Task */
  CAN_RxHeaderTypeDef RxHeader;
  uint8_t RxData[8];
  RxDatas RxtoISOTP_Data = {0};//接收ISO队列发来的数据：头+数据
  
  
  /* Infinite loop */
  for(;;)
  {//接收

    HAL_CAN_ActivateNotification(&hcan, CAN_IT_RX_FIFO0_MSG_PENDING  |CAN_IT_RX_FIFO1_MSG_PENDING); 
    //接收中断在接收邮箱有CAN报文时进入，此时中断中释放信号量，才能在这里读取
    osSemaphoreAcquire(RX_FlagHandle, osWaitForever);//申请信号量
    HAL_CAN_Receive(&RxHeader, RxData);

    //接收到数据后打包发给ISO-TP层。
    RxtoISOTP_Data.RxHeader = RxHeader;
    memcpy(RxtoISOTP_Data.RxData,RxData,8);
    osMessageQueuePut(Queue_CanRxToIsoTpHandle,&RxtoISOTP_Data,0,osWaitForever);//将数据加入队列
    //显示的内容交给ISO-TP层，这里显示内容应该为ISO-TP层去解包，而不是直接接收到的CAN报文。



    osDelay(1);//1500ms接收一次
  }
   
  /* USER CODE END CAN_P_RX_Task */
}

/* USER CODE BEGIN Header_OLED_Shows_Task */
/**
* @brief Function implementing the OLED_Shows thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_OLED_Shows_Task */
void OLED_Shows_Task(void *argument)
{
  /* USER CODE BEGIN OLED_Shows_Task */
  TxDatas TxData = {0};
<<<<<<< HEAD
  uds_payload uds_payload_data = {0};
=======
  uds_payload uds_payload_data = {0 };
>>>>>>> ecu-a-tx
  char type[3] ;
  uint8_t sn = 0;
  uint8_t len = 0;
  /* Infinite loop */
  for(;;)
  {
<<<<<<< HEAD
      //发送队列
    osMessageQueueGet(Queue_TxDatasHandle,&TxData,0,0);
   
=======
    //发送队列
    osMessageQueueGet(Queue_TxDatasHandle,&TxData,0,0);

>>>>>>> ecu-a-tx
    if((TxData.TxData[0] &0xF0) >> 4 == 0x00)//帧类型为单帧
    {
      sn = 0;//单帧没有SN
      len = TxData.TxData[0] & 0x0F;//低4位为长度
      strcpy(type,"SF");
    }else if((TxData.TxData[0] &0xF0) >> 4 == 0x01)//帧类型为首帧
    {
      sn = 0;//首帧没有SN
      len = 6;
      strcpy(type,"FF");
    }else if((TxData.TxData[0] &0xF0) >> 4 == 0x02)//帧类型为连续帧
    {
      sn = TxData.TxData[0] & 0x0F;//低4位为SN
      len = TxData.TxHeader.DLC - 1;
      strcpy(type,"CF");
    }else;

    //发送显示内容：第一行显示ID和报文类型（包括首帧） 第二行显示SN和数据长度
    OLED_Clear();
    if(TxData.TxHeader.IDE == CAN_ID_STD){
      OLED_ClearArea(48, 0, 80, 16);
      OLED_Printf(0, 0, OLED_8X16, "%x   %s " ,TxData.TxHeader.StdId,type);
    }else{
      
       OLED_Printf(0, 0, OLED_8X16, "%x %s" ,TxData.TxHeader.ExtId,type);
    }
    //第二行显示SN和长度 报文的SN和长度
    TxData.TxData[0] = TxData.TxData[0] & 0x0F;//低4位为长度
    OLED_Printf(0, 16, OLED_8X16, "SN: %d Length: %d" ,sn, len);
    //OLED_Update();
<<<<<<< HEAD
    


    //接收显示收到的ECUS ECUT 该数据的长度。 第二个显示SN的个数 长度。
    osMessageQueueGet(Queue_RxDatasHandle,&uds_payload_data,0,0);//将数据加入队列
=======

    
    osMessageQueueGet(Queue_RxDatasHandle,&uds_payload_data,0,0);//将数据加入队列

    OLED_Printf(0, 32, OLED_8X16, "S:%s len:%d" ,UDS_GetNodeName(uds_payload_data.SA),  uds_payload_data.uds_len);
    OLED_Printf(0, 48, OLED_8X16, "T:%s " ,UDS_GetNodeName(uds_payload_data.TA));
    OLED_Update();
    osDelay(500);
>>>>>>> ecu-a-tx
    
    
    OLED_Printf(0, 32, OLED_8X16, "S:%s len:%d" ,UDS_GetNodeName(uds_payload_data.SA),  uds_payload_data.uds_len);
    OLED_Printf(0, 48, OLED_8X16, "T:%s " ,UDS_GetNodeName(uds_payload_data.TA));
    OLED_Update();
    osDelay(500);
  /* USER CODE END OLED_Shows_Task */
  }
}

/* USER CODE BEGIN Header_ISO_TP_TX_Task */
/**
* @brief Function implementing the ISO_TP_TX thread.
* @param argument: Not used
* @retval 封装帧，然后依次发送到CANTX任务。
*/
/* USER CODE END Header_ISO_TP_TX_Task */
void ISO_TP_TX_Task(void *argument)
{
  /* USER CODE BEGIN ISO_TP_TX_Task */
  
  uds_payload payload;//UDS层传来的数据
  TxDatas  TxRequest_Data;//传给下层数据链路层的数据
  RxDatas RxFC_Data;//接收流控帧FC的数据
  IsoTpFrameType frame_type;//帧类型
  const IsoTpN_AI *IsoToTxData ;//发送记录对应的映射表
  

  /* Infinite loop */
  for(;;)
  {
    //该任务还需要接受上层UDS的数据内容。申请上层的内容
    if(osMessageQueueGet(QueueUDStoISOHandle,&payload,0,osWaitForever) != osOK)
    {
      continue;
    }


    //判断数据长度，看封装什么帧 frame_type
    if(HAL_IsoTp_SelectTxFrameType(payload.uds_len,&frame_type) != HAL_OK)
    {
      continue;
    }//查看frame_type这个变量

    //单帧
    if(frame_type == ISOTP_FRAME_SF)
    {
      //封装单帧SF
      uint8_t SF[8] = {0};
      HAL_IsoTp_EncodeSF(payload.uds_data,payload.uds_len,SF);//封装为单帧SF.

       //发出
      IsoToTxData = FindTxRoute(payload.SA, payload.TA, payload.Type);
      if(IsoToTxData == NULL) continue;//没有找到对应的映射表，直接丢弃数据。跳过本次for循环。
      //确定TxRequest_Data
      HAL_IsoTp_BuildCanTxRequest(IsoToTxData, SF, payload.uds_len + 1, &TxRequest_Data);

      //发出首帧。
      if(osMessageQueuePut(Queue_CanISOtoTxHandle,&TxRequest_Data,0,0)
       !=osOK) continue;//写入队列

    }else if(frame_type == ISOTP_FRAME_FF)
    {//如果不是单帧那就是FF配合CF发出
      //封装首帧FF
      uint8_t FF[8] = {0};
      HAL_IsoTp_EncodeFF(payload.uds_data,payload.uds_len,FF);//封装为首帧FF.

      //发出首帧，得先判断N_AI
      IsoToTxData = FindTxRoute(payload.SA, payload.TA, payload.Type);
      if(IsoToTxData == NULL) continue;//没有找到对应的映射表，直接丢弃数据。跳过本次for循环。
      //确定TxRequest_Data
      HAL_IsoTp_BuildCanTxRequest(IsoToTxData, FF, 8, &TxRequest_Data);

      //发出首帧。
      if(osMessageQueuePut(Queue_CanISOtoTxHandle,&TxRequest_Data,0,0)
       !=osOK) continue;//写入队列


 
      /*FC处理*/ 
       //发送首帧后，发送方ECUA 接收方ECUC，反过来要等待接搜房ECUC的FC，然后才能发送CF。 CANRX接收到的数据
      if(osMessageQueueGet(Queue_FCHandle,&RxFC_Data,0,4000) != osOK) continue;//等待1000ms

      //FF:SA(ECUA)->TA(ECUC)  FC:TA(ECUC)->SA(ECUA)
      //
      IsoTpN_AI* tempIso = FindRxRoute(RxFC_Data.RxHeader.IDE,RxFC_Data.RxHeader.IDE == CAN_ID_STD ? RxFC_Data.RxHeader.StdId : RxFC_Data.RxHeader.ExtId);
      
      if(tempIso->N_SA != IsoToTxData->N_TA)
      {
        continue;//如果不是当前设备的FC，直接丢弃数据。跳过本次for循环。
        
      }

      if((RxFC_Data.RxData[0] >> 4) != 0x03) continue;//如果不是流控帧FC，直接丢弃数据。跳过本次for循环。
      
      //发送FF后等待FC，A->C C发送FC给A，且对于A来说接下来给C发的FC都有肚子的fs bs stmin
      //发送FF后等待FC，A->B B发送FC给A，且对于A来说接下来给B发的FC都有肚子的fs bs stmin
      
      uint8_t fs, bs, stmin;
      HAL_IsoTp_DecodeFC(RxFC_Data.RxData,&fs, &bs, &stmin);
      if(fs == WAIT ) osDelay(1000);//等待1000ms
      else if(fs == OVFLW) continue;
      else;

      uint8_t BS_Count = bs; //CF的上限值。


       //等待流控帧FC收到再发送CF
      uint8_t remaning_len = payload.uds_len - 6;//剩余数据长度 

      //CF连续帧可以放7字节数据
      uint8_t count_CF = (remaning_len + 6U) / 7U;//连续帧的数量 最小为1
      uint8_t last_CF_len = remaning_len % 7;//最后一帧的长度，其余帧都是7字节数据。

      for(uint8_t i = 0; i < count_CF; i++)//countwei2
      {
        uint8_t CF[8] = {0};
        if(i ==count_CF - 1 && last_CF_len > 0)
        {
          //最后一次的连续帧CF
          HAL_IsoTp_EncodeCF(&payload.uds_data[6 + i * 7],last_CF_len,i+1,CF);
        }else
        {
          HAL_IsoTp_EncodeCF(&payload.uds_data[6 + i * 7],7,i+1,CF);//封装为连续帧CF.

        }


        //确定TxRequest_Data,前几个CFDLC都是8，最后一个为last_CF_len + 1
        if(i == count_CF - 1 && last_CF_len > 0)
        {
          HAL_IsoTp_BuildCanTxRequest(IsoToTxData, CF, last_CF_len + 1, &TxRequest_Data);
        }else
        {
          HAL_IsoTp_BuildCanTxRequest(IsoToTxData, CF, 8, &TxRequest_Data);
        }
       
        //发出
        if(osMessageQueuePut(Queue_CanISOtoTxHandle,&TxRequest_Data,0,osWaitForever)
        ==osOK)
        {
          //成功发出，
          BS_Count--;
          if(BS_Count == 0 )
          {
            //如果BS_Count为0，说明已经发送了BS个CF帧，需要等待接收方的FC帧。
            if(osMessageQueueGet(Queue_FCHandle,&RxFC_Data,0,4000) != osOK) break;//等待1000ms
            if(RxFC_Data.RxData[0] != 0x30) continue;//如果不是流控帧FC，直接丢弃数据。跳过本次for循环。
            
            
            HAL_IsoTp_DecodeFC(RxFC_Data.RxData,&fs, &bs, &stmin);
            if(fs == WAIT ) osDelay(1000);//等待1000ms
            else if(fs == OVFLW) continue;
            else;


            BS_Count = bs;


          }
        }

       osDelay(stmin);


      }
      osDelay(20);//等待接收方发送流控帧FC，才能继续发送CF
    
  
   
    }
  }
  /* USER CODE END ISO_TP_TX_Task */
}

/* USER CODE BEGIN Header_UDS_TX_Task */
/**
* @brief Function implementing the UDS_TX thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_UDS_TX_Task */
void UDS_TX_Task(void *argument)
{
  /* USER CODE BEGIN UDS_TX_Task */

  uint8_t i = 0;
  uds_payload payload[] = 
  {//循环发送九条数据 看接收情况
<<<<<<< HEAD
        {ECUB, ECUA, physical, {
        0xCA, 0x01, 0x02, 0x03, 0x04, 0x05,
        0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C,
        0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13
    }, 20},
    {ECUB, ECUC, physical, {
        0xCA, 0x21, 0x22, 0x23, 0x24, 0x25,
        0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C,
        0x2D, 0x2E, 0x2F, 0x30, 0x31
    }, 18},
        {ECUB, ECUGroup_AC, functional, {
        0xC0, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16
    }, 7}
=======

    {ECUA,ECUC,physical,{0x40,0xE1,0x30,0x5B,0x5A,0x4B,0x3a,
      0x59,0x13,0x29,0x5b,0x12,0x43,0x54,0x51,0x3F,
      0x1F,0x85,0x65,0x21}, 20},
      {ECUA, ECUB, physical, {
    0x40, 0xE1, 0x30, 0x5B, 0x5A, 0x4B,
    0x3A, 0x59, 0x13, 0x29, 0x5B, 0x12, 0x43,
    0x54, 0x51, 0x3F, 0x1F, 0x85, 0x65, 0x21,
    0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7,
    0xA8, 0xA9, 0xAA
    }, 30},
    {ECUA,ECUGroup_BC,functional,{0x3E,0xF1,0x90},3}

>>>>>>> ecu-a-tx
  };


  //UDS发送数据给ISO-TP层。

  /* Infinite loop */
  for(;;)
  {
   
    if(osMessageQueuePut(QueueUDStoISOHandle,&payload[i],0,osWaitForever) != osOK)
    {
      continue;
    }
    i = (i + 1) % 3;//循环发送9条数据

<<<<<<< HEAD
    osDelay(3000);
=======
    osDelay(5000);
>>>>>>> ecu-a-tx
  }


  /* USER CODE END UDS_TX_Task */
}

/* USER CODE BEGIN Header_ISO_TP_RX_Task */
/**
* @brief Function implementing the ISO_TP_RX thread.
* @param argument: Not used
* @retval 识别帧类型，然后将数据解包后传给UDS层，不包括N_PCI。
*/
/* USER CODE END Header_ISO_TP_RX_Task */
void ISO_TP_RX_Task(void *argument)
{
  /* USER CODE BEGIN ISO_TP_RX_Task */
<<<<<<< HEAD
  RxDatas RxtoISOTP_Data;//接收CAN_RX任务发来的数据：头+数据
  RxDatas temp;
  const IsoTpN_AI *isoTpN_AI;
  //static uds_payload uds_payload_data = {0};
  static uds_payload sf_payload = {0};


  IsoTpFrameType frame_type;//判断帧类型

  static IsoTpRxSession from_a = {0};  // A → B，0x3EF
  static IsoTpRxSession from_c= {0};  // C → B，0x103
  static IsoTpRxSession *rx=NULL; 
=======

  /*当前为ECUA*/
  RxDatas RxtoISOTP_Data;//接收CAN_RX任务发来的数据：头+数据
  TxDatas TxFC_Data;
  const IsoTpN_AI *isoTpN_AI;
  //static uds_payload uds_payload_data = {0};
  static uds_payload sf_payload = {0};
  IsoTpN_AI* temp;

  IsoTpFrameType frame_type;//判断帧类型
>>>>>>> ecu-a-tx

  static IsoTpRxSession from_b = {0};  // A → B，0x3EF
  static IsoTpRxSession from_c= {0};  // C → B，0x103
  static IsoTpRxSession *rx=NULL; 
  uint8_t FC[8] = { 0};
  /* Infinite loop */
  for(;;)
  {
    //接收来自数据链路层的数据。 DLC是data域的长度，而不仅仅是数据的长度。
    if(osMessageQueueGet(Queue_CanRxToIsoTpHandle,&RxtoISOTP_Data,0,osWaitForever) != osOK) continue;
<<<<<<< HEAD

    //判断帧类型，并识别路由，是否是正常的一条CAN帧。
    HAL_IsoTp_GetFrameType(RxtoISOTP_Data.RxData,RxtoISOTP_Data.RxHeader.DLC,&frame_type);

    if(frame_type == ISOTP_FRAME_SF)//单帧
    {
      //单帧则直接将数据发给UDS层，去掉N_PCI，不保留data[0]，直接将data[1]到data[len]发给UDS层。

      //检查是否是正常的路由 根据IDE和CANID确定ECUS和ECUT，目前是ECUB，相当于查找映射表
      isoTpN_AI = FindRxRoute(RxtoISOTP_Data.RxHeader.IDE,RxtoISOTP_Data.RxHeader.IDE == CAN_ID_STD ? RxtoISOTP_Data.RxHeader.StdId : RxtoISOTP_Data.RxHeader.ExtId);

      if(isoTpN_AI == NULL) continue;//没有找到对应的映射表，直接丢弃数据

      //确认目的ECU是自己 ECUB
      if(isoTpN_AI->N_TA != ECUB && isoTpN_AI->N_TA != ECUGroup_AB && isoTpN_AI->N_TA != ECUGroup_BC ) continue;//不是发给自己的报文，丢弃

      //确认是发给自己的报文且是单帧，则直接整备uds_payload数据发给UDS层。
      //NAI信息。
      sf_payload.SA = isoTpN_AI->N_SA;
      sf_payload.TA = isoTpN_AI->N_TA;
      sf_payload.Type = isoTpN_AI->N_TAType;

      //只保留数据，不要N_PCI
      sf_payload.uds_len = RxtoISOTP_Data.RxData[0] & 0x0F;//低4位为长度
      memcpy(sf_payload.uds_data,&RxtoISOTP_Data.RxData[1],sf_payload.uds_len);//将数据拷贝到uds_payload中

      

      //将数据发给UDS层
      osMessageQueuePut(QueueISOtoUDSHandle,&sf_payload,0,osWaitForever);//将数据加入队列
               


    }else if(frame_type == ISOTP_FRAME_FF)//首帧
    {
      //判断来自哪个设备
      isoTpN_AI = FindRxRoute(RxtoISOTP_Data.RxHeader.IDE,RxtoISOTP_Data.RxHeader.IDE == CAN_ID_STD ? RxtoISOTP_Data.RxHeader.StdId : RxtoISOTP_Data.RxHeader.ExtId);
      if(isoTpN_AI == NULL) continue;//没有找到对应的映射表，直接丢弃数据

      
      if(isoTpN_AI->N_SA == ECUA)//报文来自ECUA
      {
        //且是FF，收到FF,直为活跃状态，表明正在接收
        rx = &from_a;
      }else if(isoTpN_AI->N_SA == ECUC)//报文来自ECUC
      {
        rx = &from_c;

      }else;//可扩展设备

      rx->active = 1;

      //数据总长度
      rx->total_len = ((RxtoISOTP_Data.RxData[0] & 0x0F) << 8) | (RxtoISOTP_Data.RxData[1] & 0xFF);

      //开始拼接首帧数据。 FF只要后六个字节。
      memcpy(rx->message.uds_data,&RxtoISOTP_Data.RxData[2],6);

      rx->message.SA = isoTpN_AI->N_SA;
      rx->message.TA = isoTpN_AI->N_TA;
      rx->message.Type = isoTpN_AI->N_TAType;

      //目前收到多少字节？012345 
      rx->message.uds_len = 6;

      //下一帧的SN为1
      rx->expected_sn = 1;



    

    
    }else if(frame_type == ISOTP_FRAME_CF)//连续帧
    {
      //判断哪个处于激活状态？
      isoTpN_AI = FindRxRoute(RxtoISOTP_Data.RxHeader.IDE,RxtoISOTP_Data.RxHeader.IDE == CAN_ID_STD ? RxtoISOTP_Data.RxHeader.StdId : RxtoISOTP_Data.RxHeader.ExtId);
      if(isoTpN_AI == NULL) continue;//没有找到对应的映射表，直接丢弃数据
      if(isoTpN_AI->N_SA == ECUA)//报文来自ECUA 也可以来自于ECUC
      {//ECUA的报文，FF后续的CF
        rx = &from_a;
      }else if(isoTpN_AI->N_SA == ECUC)//报文来自ECUC
      {
        rx = &from_c;
      }else;//可扩展设备

      if(rx->active == 1)
      {
        //表明正在接收ECUA的报文，继续拼接数据
        //总长度与当前长度配合 比如总长度30：0-29 当前长度6：0-5 还剩余24字节 7 7 7 3 那接受长度如何确定？
        //total udslen            CF_Count      是否最后一帧CF   拼接长度
        //  30    6  （total-udslen + 6) / 7 4     !=1            7
        //  30    13  (total-udslen + 6) / 7 3     !=1            7
        //  30    20  (total-udslen + 6) / 7 2     !=1            7
        //  30    27  (total-udslen + 6) / 7 1     ==1            3 (total-udslen) %7
        uint8_t CF_SN = RxtoISOTP_Data.RxData[0] & 0x0F;//该CF帧的 SN
        //参照SN开始拼接数据
        if(rx->expected_sn != CF_SN)
        {
          rx->active = 0;
          continue;//漏帧
        }
        //当前CF需要拼接的长度。
        uint8_t len  =  (rx->total_len -rx->message.uds_len + 6) / 7 == 1 ? (rx->total_len -rx->message.uds_len) : 7;
        //数据拼接
        memcpy(&rx->message.uds_data[rx->message.uds_len], &RxtoISOTP_Data.RxData[1],len );//该CF帧的长度。
        rx->message.uds_len += len;


        //拼接完成后，下一帧的SN是什么？是否是最后一帧？
        if(rx->message.uds_len == rx->total_len)//拼接完成
        {
          //接收完毕
          rx->active = 0;
          osMessageQueuePut(QueueISOtoUDSHandle,&rx->message,0,osWaitForever);//将数据加入队列


        }else rx->expected_sn = (rx->expected_sn + 1) % 16;

      }



      }
    

=======

    //判断帧类型，并识别路由，是否是正常的一条CAN帧。
    HAL_IsoTp_GetFrameType(RxtoISOTP_Data.RxData,RxtoISOTP_Data.RxHeader.DLC,&frame_type);

    if(frame_type == ISOTP_FRAME_SF)//单帧
    {
      //单帧则直接将数据发给UDS层，去掉N_PCI，不保留data[0]，直接将data[1]到data[len]发给UDS层。

      //检查是否是正常的路由 根据IDE和CANID确定ECUS和ECUT，目前是ECUB，相当于查找映射表
      isoTpN_AI = FindRxRoute(RxtoISOTP_Data.RxHeader.IDE,RxtoISOTP_Data.RxHeader.IDE == CAN_ID_STD ? RxtoISOTP_Data.RxHeader.StdId : RxtoISOTP_Data.RxHeader.ExtId);

      if(isoTpN_AI == NULL) continue;//没有找到对应的映射表，直接丢弃数据

      //确认目的ECU是自己 
      if(isoTpN_AI->N_TA != ECUA && isoTpN_AI->N_TA != ECUGroup_AB && isoTpN_AI->N_TA != ECUGroup_AC ) continue;//不是发给自己的报文，丢弃

      //确认是发给自己的报文且是单帧，则直接整备uds_payload数据发给UDS层。
      //NAI信息。
      sf_payload.SA = isoTpN_AI->N_SA;
      sf_payload.TA = isoTpN_AI->N_TA;
      sf_payload.Type = isoTpN_AI->N_TAType;

      //只保留数据，不要N_PCI
      sf_payload.uds_len = RxtoISOTP_Data.RxData[0] & 0x0F;//低4位为长度
      memcpy(sf_payload.uds_data,&RxtoISOTP_Data.RxData[1],sf_payload.uds_len);//将数据拷贝到uds_payload中


      //将数据发给UDS层
      osMessageQueuePut(QueueISOtoUDSHandle,&sf_payload,0,osWaitForever);//将数据加入队列
               


    }else if(frame_type == ISOTP_FRAME_FF)//首帧
    {
      //判断来自哪个设备
      isoTpN_AI = FindRxRoute(RxtoISOTP_Data.RxHeader.IDE,RxtoISOTP_Data.RxHeader.IDE == CAN_ID_STD ? RxtoISOTP_Data.RxHeader.StdId : RxtoISOTP_Data.RxHeader.ExtId);
      if(isoTpN_AI == NULL) continue;//没有找到对应的映射表，直接丢弃数据



      if(isoTpN_AI->N_SA == ECUB)//报文来自ECUA
      {
        //且是FF，收到FF,直为活跃状态，表明正在接收
        rx = &from_b;
      }else if(isoTpN_AI->N_SA == ECUC)//报文来自ECUC
      {
        rx = &from_c;

      }else;//可扩展设备

      rx->active = 1;

      //数据总长度
      rx->total_len = ((RxtoISOTP_Data.RxData[0] & 0x0F) << 8) | (RxtoISOTP_Data.RxData[1] & 0xFF);

      //开始拼接首帧数据。 FF只要后六个字节。
      memcpy(rx->message.uds_data,&RxtoISOTP_Data.RxData[2],6);

      rx->message.SA = isoTpN_AI->N_SA;
      rx->message.TA = isoTpN_AI->N_TA;
      rx->message.Type = isoTpN_AI->N_TAType;

      //目前收到多少字节？012345 
      rx->message.uds_len = 6;

      //下一帧的SN为1
      rx->expected_sn = 1;

      //发送流控帧FC 走CANTX通道，先找到对应的映射表，然后转为TxDatas类型，在CANTX接搜
      
       temp = FindTxRoute(isoTpN_AI->N_TA, isoTpN_AI->N_SA, isoTpN_AI->N_TAType);
      
      //拼接FC
      HAL_IsoTp_EncodeFC(CTS, BS_0, STMIN_F, FC);

      //转为TxDatas数据发给CANTX层。
      HAL_IsoTp_BuildCanTxRequest(temp, FC, 3, &TxFC_Data);

      rx->BS_Count = BS_0;

      //发给CANTX任务进行发送。
      osMessageQueuePut(Queue_CanISOtoTxHandle,&TxFC_Data,0,2000);
    

    
    }else if(frame_type == ISOTP_FRAME_CF)//连续帧
    {
      //判断哪个处于激活状态？
      isoTpN_AI = FindRxRoute(RxtoISOTP_Data.RxHeader.IDE,RxtoISOTP_Data.RxHeader.IDE == CAN_ID_STD ? RxtoISOTP_Data.RxHeader.StdId : RxtoISOTP_Data.RxHeader.ExtId);
      if(isoTpN_AI == NULL) continue;//没有找到对应的映射表，直接丢弃数据
      if(isoTpN_AI->N_SA == ECUB)//报文来自ECUA 也可以来自于ECUC
      {//ECUA的报文，FF后续的CF
        rx = &from_b;
      }else if(isoTpN_AI->N_SA == ECUC)//报文来自ECUC
      {
        rx = &from_c;
      }else;//可扩展设备

      if(rx->active == 1)
      {

        uint8_t CF_SN = RxtoISOTP_Data.RxData[0] & 0x0F;//该CF帧的 SN
        //参照SN开始拼接数据
        if(rx->expected_sn != CF_SN)
        {
          rx->active = 0;
          continue;//漏帧
        }
        //当前CF需要拼接的长度。
        uint8_t len  =  (rx->total_len -rx->message.uds_len + 6) / 7 == 1 ? (rx->total_len -rx->message.uds_len) : 7;
        //数据拼接
        memcpy(&rx->message.uds_data[rx->message.uds_len], &RxtoISOTP_Data.RxData[1],len );//该CF帧的长度。
        rx->message.uds_len += len;


        //拼接完成后，下一帧的SN是什么？是否是最后一帧？
        if(rx->message.uds_len == rx->total_len)//拼接完成
        {
          //接收完毕
          rx->active = 0;
          
          osMessageQueuePut(QueueISOtoUDSHandle,&rx->message,0,osWaitForever);//将数据加入队列
          rx->BS_Count--;
          if(rx->BS_Count == 0)
          {
            //重新发送流控帧
            
            HAL_IsoTp_EncodeFC(CTS, BS_0, STMIN_F, FC);

            //转为TxDatas数据发给CANTX层。
            HAL_IsoTp_BuildCanTxRequest(temp, FC, 3, &TxFC_Data);

            rx->BS_Count = BS_0;

            //发给CANTX任务进行发送。
            osMessageQueuePut(Queue_CanISOtoTxHandle,&TxFC_Data,0,2000);




          }
        }else rx->expected_sn = (rx->expected_sn + 1) % 16;

      }

      }else if(frame_type == ISOTP_FRAME_FC)//流控帧
      {
        //如果是FC，通过队列发送给ISO-TX任务，ISO-TX任务在等待FC的时候就会接收到这个队列数据。
        osMessageQueuePut(Queue_FCHandle,&RxtoISOTP_Data,0,2000);//将数据加入
        

      continue;
      }
    

>>>>>>> ecu-a-tx
  }
 
    osDelay(1);
  /* USER CODE END ISO_TP_RX_Task */
}

/* USER CODE BEGIN Header_UDS_RX_Task */
/**
* @brief Function implementing the UDS_RX thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_UDS_RX_Task */
void UDS_RX_Task(void *argument)
{
  /* USER CODE BEGIN UDS_RX_Task */

  //UDS层通过队列接收到7字节的数据，然后显示到OLED屏幕上。
  uds_payload uds_payload_data;
  uint8_t Receive_data[40] = {0};

  /* Infinite loop */
  for(;;)
  {
    osMessageQueueGet(QueueISOtoUDSHandle,&uds_payload_data,0,osWaitForever);//将数据加入队列

    memcpy(Receive_data,uds_payload_data.uds_data,uds_payload_data.uds_len);//就可得到数据了。
    //将数据显示到OLED屏幕上。
    osMessageQueuePut(Queue_RxDatasHandle,&uds_payload_data,0,osWaitForever);//将数据加入队列
    osDelay(1);
  }
  /* USER CODE END UDS_RX_Task */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

