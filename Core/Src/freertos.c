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
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityHigh5,
};
/* Definitions for CAN_RX */
osThreadId_t CAN_RXHandle;
const osThreadAttr_t CAN_RX_attributes = {
  .name = "CAN_RX",
  .stack_size = 128 * 4,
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
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityHigh6,
};
/* Definitions for UDS_TX */
osThreadId_t UDS_TXHandle;
const osThreadAttr_t UDS_TX_attributes = {
  .name = "UDS_TX",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityHigh7,
};
/* Definitions for ISO_TP_RX */
osThreadId_t ISO_TP_RXHandle;
const osThreadAttr_t ISO_TP_RX_attributes = {
  .name = "ISO_TP_RX",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityHigh3,
};
/* Definitions for UDS_RX */
osThreadId_t UDS_RXHandle;
const osThreadAttr_t UDS_RX_attributes = {
  .name = "UDS_RX",
  .stack_size = 128 * 4,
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
  Queue_TxDatasHandle = osMessageQueueNew (3, sizeof(TxDatas), &Queue_TxDatas_attributes);

  /* creation of Queue_RxDatas */
  Queue_RxDatasHandle = osMessageQueueNew (3, sizeof(uds_payload), &Queue_RxDatas_attributes);

  /* creation of Queue_CanISOtoTx */
  Queue_CanISOtoTxHandle = osMessageQueueNew (3, sizeof(TxDatas), &Queue_CanISOtoTx_attributes);

  /* creation of Queue_CanRxToIsoTp */
  Queue_CanRxToIsoTpHandle = osMessageQueueNew (3, sizeof(RxDatas), &Queue_CanRxToIsoTp_attributes);

  /* creation of QueueUDStoISO */
  QueueUDStoISOHandle = osMessageQueueNew (3, sizeof(uds_payload), &QueueUDStoISO_attributes);

  /* creation of QueueISOtoUDS */
  QueueISOtoUDSHandle = osMessageQueueNew (3, sizeof(uds_payload), &QueueISOtoUDS_attributes);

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
/*     if(osMessageQueueGet(Queue_CanISOtoTxHandle,&TxRequest_Data,0,osWaitForever)
    !=osOK) continue;//获取发送队列数据


    
    HAL_CAN_ActivateNotification(&hcan, CAN_IT_TX_MAILBOX_EMPTY);//开启通知
   HAL_CAN_Transmit(&TxRequest_Data.TxHeader,TxRequest_Data.TxData);
    //如果发送成功中断中释放二进制信号量TX_Flag,在这里判断然后将数据加入队列中。
    osSemaphoreAcquire(TX_FlagHandle, osWaitForever);//申请信号量
    
      
    TxHead_Data.TxHeader = TxRequest_Data.TxHeader;//结构体赋值
    memcpy(TxHead_Data.TxData, TxRequest_Data.TxData, 8);//入队列。

    //这里显示内容待定为CANID和实际数据
    //将数据加入队列
    osMessageQueuePut(Queue_TxDatasHandle,&TxHead_Data,0,0);//将数据加入队列 */
     
 
    osDelay(1);//2秒发一次   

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
  uds_payload uds_payload_data = {0,0,0,0,0};//接收ISO队列发来的数据：头+数据

  /* Infinite loop */
  for(;;)
  {
<<<<<<< Updated upstream
/*     //发送队列
    if(osMessageQueueGet(Queue_TxDatasHandle,&TxData,0,0) != osOK){
=======
    //发送队列
/*     if(osMessageQueueGet(Queue_TxDatasHandle,&TxData,0,0) != osOK){
>>>>>>> Stashed changes
      continue;
    }
    if(TxData.TxHeader.IDE == CAN_ID_STD){
      OLED_ClearArea(48, 0, 80, 16);
      OLED_Printf(0, 0, OLED_8X16, "CANID: %x" ,TxData.TxHeader.StdId);
    }else{
      
      OLED_Printf(0, 0, OLED_8X16, "CANID: %x" ,TxData.TxHeader.ExtId);
    }
    //第二行显示发送的数据
    for(uint8_t i = 0; i < TxData.TxHeader.DLC; i++)
    {
      OLED_Printf(0, 16, OLED_6X8, "%x " ,TxData.TxData[i]);
    }
    OLED_Update(); */


<<<<<<< Updated upstream


    //接收队列数据
=======
>>>>>>> Stashed changes
     osMessageQueueGet(Queue_RxDatasHandle,&uds_payload_data,0,0);//将数据加入队列
 
      OLED_ClearArea(40, 32, 88, 16);
      OLED_Printf(0, 32, OLED_8X16, "SECU: %x" ,uds_payload_data.SA);
    for(int i = 0; i < uds_payload_data.uds_len; i++)
    {
<<<<<<< Updated upstream
<<<<<<< HEAD
      OLED_Printf(0 + i* 16, 48, OLED_6X8, " %x " ,uds_payload_data.uds_data[i]);
=======
      OLED_Printf(0 + i*16, 48, OLED_6X8, "%x " ,uds_payload_data.uds_data[i]);
>>>>>>> 52bacdd4822d6f6645a562e9da1751faaf3ede60
    }
    OLED_Update();

    
=======
      OLED_Printf(0 + i*16, 48, OLED_6X8, "%x " ,uds_payload_data.uds_data[i]);

    }
    OLED_Update();

>>>>>>> Stashed changes
    osDelay(500);//500ms显示一次
  }
  /* USER CODE END OLED_Shows_Task */
}

/* USER CODE BEGIN Header_ISO_TP_TX_Task */
/**
* @brief Function implementing the ISO_TP_TX thread.
* @param argument: Not used
* @retval 封装单帧SF，然后将内容通过队列传给发送任务
*/
/* USER CODE END Header_ISO_TP_TX_Task */
void ISO_TP_TX_Task(void *argument)
{
  /* USER CODE BEGIN ISO_TP_TX_Task */
  uint8_t SF[8];//封装好的单帧，作为CAN报文的数据
  uds_payload payload;//UDS层传来的数据
  TxDatas  TxRequest_Data;//传给下层数据链路层的数据
  CAN_TxHeaderTypeDef Txheader;//传给下层数据链路层的数据头
  /* Infinite loop */
  for(;;)
  {
  /*   //同时该任务还需要接受上层UDS的数据内容。申请上层的内容
    if(osMessageQueueGet(QueueUDStoISOHandle,&payload,0,osWaitForever) != osOK)
    {
      continue;
    }

    //得到UDS的内容后，直接封装为单帧（N_PCI N_Data)
    if(payload.uds_len <=7 && payload.uds_len >0) 
    {
      HAL_IsoTp_EncodeSF(payload.uds_data,payload.uds_len,SF);//封装为单帧SF.

    }


    //目前已经有单帧SF了,开始查找映射表对应的CANID，(N_AI)
    const IsoTpN_AI *IsoToTxData ;
    IsoToTxData = FindTxRoute(payload.SA, payload.TA, payload.Type);
    if(IsoToTxData == NULL) continue;//没有找到对应的映射表，直接丢弃数据。跳过本次for循环。
    

    //IsoTpN_AI类型转换为TxHeader类型。
    if(IsoToTxData->IDE ==CAN_ID_STD ) 
    {
      Txheader.IDE = CAN_ID_STD;
      Txheader.StdId = IsoToTxData->CAN_ID;

    }else {
      Txheader.IDE = CAN_ID_EXT;
      Txheader.ExtId = IsoToTxData->CAN_ID;
    }
    Txheader.RTR = CAN_RTR_DATA;
    Txheader.DLC = payload.uds_len + 1;//数据长度 这里要包含N_PCI 所以3+1



    //封装数据，传给下层队列
    TxRequest_Data.TxHeader = Txheader;
    memcpy(TxRequest_Data.TxData,SF,8);

    if(osMessageQueuePut(Queue_CanISOtoTxHandle,&TxRequest_Data,0,0)
    !=osOK) continue;//写入队列 */

    osDelay(1);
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

/*   uint8_t n = 0;
  uds_payload payload;//先将payload传下去打通，后续写数据
  payload.SA = ECUA;
  payload.TA = ECUC;
  payload.Type = physical;


  payload.uds_data[n++] = 0x22;
  payload.uds_data[n++] = 0xF1;
  payload.uds_data[n++] = 0x90;
  payload.uds_len = n;//此时为3 */
     



  /* Infinite loop */
  for(;;)
  {
/*       payload.uds_data[0] ++;
     payload.uds_data[1] ++;
     payload.uds_data[2] ++;
    if(osMessageQueuePut(QueueUDStoISOHandle,&payload,0,0) != osOK)
    {
      continue;
    } */

    osDelay(10);
  }


  /* USER CODE END UDS_TX_Task */
}

/* USER CODE BEGIN Header_ISO_TP_RX_Task */
/**
* @brief Function implementing the ISO_TP_RX thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_ISO_TP_RX_Task */
void ISO_TP_RX_Task(void *argument)
{
  /* USER CODE BEGIN ISO_TP_RX_Task */
  RxDatas RxtoISOTP_Data;
  const IsoTpN_AI *isoTpN_AI;
  uds_payload uds_payload_data = {0};//接收ISO队列发来的数据：头+数据
  //比如本机是ECUC

  
  //根据RxDatas.Data得到数据，结合上面的内容才能将数据发送到UDS层。

  /* Infinite loop */
  for(;;)
  {
    

    //接收来自CAN_RX任务的数据，经过ISO-TP层解包后，传给UDS层。
    osMessageQueueGet(Queue_CanRxToIsoTpHandle,&RxtoISOTP_Data,0,osWaitForever);//将数据加入队列
    
    
    //根据RxDatas.RxHeader的CANID得到对应的ISOTpN_AI数据，确定记录，然后确定该条记录的SA和TA是谁
    isoTpN_AI = FindRxRoute(RxtoISOTP_Data.RxHeader.IDE,RxtoISOTP_Data.RxHeader.IDE == CAN_ID_STD ? RxtoISOTP_Data.RxHeader.StdId : RxtoISOTP_Data.RxHeader.ExtId);//准确才可以发给UDS层。
    //准确才可以发给UDS层。 ECUC
    if(isoTpN_AI == NULL) continue;//没有找到对应的映射表，直接丢弃数据。跳过本次for循环。
    if(isoTpN_AI->N_TA ==ECUC ||isoTpN_AI->N_TA ==ECUGroup_AC ||isoTpN_AI->N_TA ==ECUGroup_BC)
    {
      //解析数据然发给UDS层。
      uds_payload_data.SA = isoTpN_AI->N_SA;
      uds_payload_data.uds_len = RxtoISOTP_Data.RxHeader.DLC - 1;//这里的uds_len包含N_PCI
      memcpy(uds_payload_data.uds_data,&RxtoISOTP_Data.RxData[1],uds_payload_data.uds_len);//将数据保存

      osMessageQueuePut(QueueISOtoUDSHandle,&uds_payload_data,0,osWaitForever);//将数据加入队列
      
    
    }
    osDelay(1);
  }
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
  uds_payload uds_payload_data = {0};

  /* Infinite loop */
  for(;;)
  {
    osMessageQueueGet(QueueISOtoUDSHandle,&uds_payload_data,0,osWaitForever);//将数据加入队列
    
    //将数据显示到OLED屏幕上。
    osMessageQueuePut(Queue_RxDatasHandle,&uds_payload_data,0,osWaitForever);//将数据加入队列
    osDelay(1);
  }
  /* USER CODE END UDS_RX_Task */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

