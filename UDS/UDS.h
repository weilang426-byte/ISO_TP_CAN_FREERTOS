#ifndef UDS_H
#define UDS_H
#include "main.h"
#include "cmsis_os.h"
#include "stm32f1xx_it.h"




typedef struct
{
    uint8_t SA;
    uint8_t TA;
    uint8_t Type;
    uint8_t uds_data[128];
    uint8_t uds_len;

}uds_payload;


#endif