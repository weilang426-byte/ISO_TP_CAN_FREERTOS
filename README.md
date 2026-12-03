使用stm32f103C8T6这款芯片，SRAM为20KB，Flash为64KB，当前freertos中Heap使用3072B，后续可以根据情况适当调整；
目前OLED的刷新至少需要600字节，所以给OLED任务分配256*4B（254字）。








第三次提交:单向通信。
发送队列以及接收队列，
当前三个任务：发送任务，接收任务，显示任务。

发送任务:开启发送中断，以及发送队列一个，同步信号量一个。
每2000ms发送一个CAN报文，任务初始开启中断通知，发送邮箱有数据后进入TX中断，此时关闭中断通知（防止多次进入），然后释放同步信号量。在任务中将CAN报文加入到发送队列中，供显示任务读取。

接收任务:开启RX0接收中断，以及接收队列一个，同步信号量一个。
每1000ms接收一个CAN报文，任务初始开启中断通知，接收函数接收，接收邮箱有数据后进入RX中断，此时关闭中断通知（防止多次进入），然后释放同步信号量。在任务中将CAN报文（成功接收后）加入到接收队列中，供显示任务读取。

显示任务：显示任务分别显示ID和数据。

关闭中断通知的原因：以接收为例，接收邮箱有数据后会进入发送中断，中断中如果只做唤醒接收任务的话，回调函数推出后，FIFO0邮箱还是有数据(取走任务在接收任务)。所以先关闭，等待接收任务将报文取走发送到队列中后下一次接收再开启。


第四次提交:双向通信。



第五次提交：经典CAN
ISO-TP层实现封装单帧，返回8字节数组，通过队列提供给数据链路层发送。
目前封装了SF的打包和解包，发送任务和接收任务。
发送任务用来接收来自上层ISO-TP的数据：ISO-TP任务会将UDS层发送来的数据打包成SF，然后通过队列发送给发送任务。
接收任务接收到CAN物理层的数据后(CAN报文)，传给上层ISO-TP层。


映射表设计：ECU/A/B/C 

源地址 N_SA	 目标地址 N_TA	寻址类型 N_TAtype	CAN ID
ECUA          ECUB           物理寻址           0x3EF
ECUA          ECUC           物理寻址           0x3A0
ECUB          ECUA           物理寻址           0x23A
ECUB          ECUC           物理寻址           0x249
ECUC          ECUA           物理寻址           0x12B
ECUC          ECUB           物理寻址           0x103


ECUA          ECUB/C          功能寻址           0x32546BC
ECUB          ECUA/C          功能寻址           0x2E5A4D0
ECUC          ECUA/B          功能寻址           0x135ACD1




发送端目前完成内容：


typedef struct
{
    uint8_t SA;
    uint8_t TA;
    uint8_t Type;
    uint8_t uds_data[7];
    uint8_t uds_len;

}uds_payload;
UDS层整备uds_payload数据，关键是数据和长度，其余三个变量为映射表服务。
通过QueueUDStoISO队列将该类型数据传给UDS层。

//映射表结构体
typedef struct {
    uint8_t  N_SA;       // 源地址
    uint8_t  N_TA;       // 目标 ECU 或功能组地址
    uint8_t  N_TAType;    // 物理寻址 / 功能寻址
    uint32_t IDE;        // CAN_ID_STD / CAN_ID_EXT
    uint32_t CAN_ID;     // CAN ID
} IsoTpN_AI;
ISO-TP层接收到uds_payload数据后，将uds_data和uds_len封装为SF（确定N_PCI和N_Data）;
ISO-TP层根据uds_payload的SA TA Type确定了对应IsoTpN_AI类型的那条记录（确定了N_AI）。
将N_AI N_PCI N_data结合后组成TxDatas数据（Txheader+Data），通过Queue_CanISOtoTx队列传给发送任务。


数据链路层+物理层：              显示内容待定。
该层接收到TxDatas数据后，将数据添加到发送邮箱中，触发发送中断后置同步信号量，在OLED上显示发送出去的内容。



接收端目前完成内容：

数据链路层+物理层： 
接收邮箱有数据后，触发接收中断读取到数据，封装为RxDatas数据。通过Queue_CanRxToIsoTp队列发送到ISO-TP层。


ISO-TP层：
接收到RxDatas数据后：
读取到RxHeader,根据CANID找到对应的ISOTpN_AI记录，如果SA和TA与自己符合，则才能交给UDS层。
读取到数据，读取后7位作为数据交给UDS层。

UDS层：
将数据发送到OLED任务显示

<<<<<<< HEAD




第六次提交：数据链路打通
分别用三个ECU测试，ECUA用来发送，ECUB/C用来接收，测试过滤器是否正确。单向通信。
=======
后续完成（识别单帧，UDS层回应）
>>>>>>> master


第六次提交：
发送端轮询发送内容，ECUB和ECUC来接收测试过滤器是否正常，单向模式。
后续测试双向发送ECUA和ECUB均发送，发送不同的CANID，看是否正常接收。



master第七次提交:
UDSTX任务发出任意字节数据；
ISO-TP任务接收到数据后判断用什么帧封装，如果是SF则直接封装发出；
如果超过7B，则使用FF和CF一次性将数据全部发出。

目前先完成发送与接收内容的测试并后续整合测试。