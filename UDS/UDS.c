#include "UDS.h"




uds_payload payload_data[] = 
{

    // 1. len = 7 (单帧极限，刚好不触发转义SF)

    {0x01, ECUA, ECUB, physical, 
     {0x10, 0x03, 0x01, 0x02, 0x03, 0x04, 0x05}, 
     7, UDS_STATUS_READY, ISOTP_OK},

    // 2. len = 10 (多帧，触发首帧 FF + 连续帧 CF)
 
    {0x02, ECUA, ECUC, physical, 
     {0x27, 0x02, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF, 0x11, 0x22}, 
     10, UDS_STATUS_READY, ISOTP_OK},

    // 3. len = 14 (多帧，功能寻址)

    {0x03, ECUA, ECUGroup_BC, functional, 
     {0x2E, 0xF1, 0x84, 'S', 'T', 'M', '3', '2', 'F', '1', '0', '3', 'C', '8'}, 
     14, UDS_STATUS_READY, ISOTP_OK}
    
};