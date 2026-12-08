#ifndef UDS_H
#define UDS_H
#include "main.h"
#include "cmsis_os.h"
#include "stm32f1xx_it.h"
#include "Public.h"






typedef enum
{
    UDS_RESULT_OK = 0x00,
    UDS_RESULT_ERROR = 0x01,
    UDS_RESULT_PENDING = 0x02,
    UDS_RESULT_NOT_SUPPORTED = 0x03,
    UDS_RESULT_INVALID_FORMAT = 0x04,
    UDS_RESULT_TIMEOUT = 0x05
};



extern uds_payload payload_data[];//payload数组。

#endif