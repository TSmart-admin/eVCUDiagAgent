#ifndef CCPPROTOCOLDEFINITIONS_H
#define CCPPROTOCOLDEFINITIONS_H

#include <stdint.h>

#define CCP_PID 0

namespace CCP_HELPER {
	const uint8_t RESERVED = 0x00;
}

/*-------------------------------------------------------------------------*/
/* Packet Identifiers Slave -> Master */
namespace CCP_CMD_RESPONSE_PACKET {
	const uint8_t RES_POSITIVE = 0xFF;   // Positive response
	const uint8_t ERR = 0xFE;            // Error response
}

/******************************************************
* Error codes
*******************************************************/
namespace CCP_ERROR {
	const uint8_t CRC_ERROR = 0x01;
	const uint8_t COMMAND_SYNTAX = 0x20;
	const uint8_t COMMAND_UNKNOWN = 0x21;
	const uint8_t PARAM_OUT_OF_RANGE = 0x22;
	const uint8_t ACCESS_DENIED = 0x23;
	const uint8_t OVERLOAD = 0x24;
	const uint8_t ACCESS_LOCKED = 0x25;
	const uint8_t RESOURCE_BUSY = 0x26;
	const uint8_t TIMEOUT = 0x27;
	const uint8_t VERIFICATION = 0x28;
}

/******************************************************
* Commands CTO
*******************************************************/
namespace CCP_CMD {
	const uint8_t CONNECT = 0x01;
	const uint8_t SET_MTA = 0x02;
	const uint8_t DNLOAD = 0x03;
	const uint8_t UPLOAD = 0x04;
	const uint8_t START_STOP = 0x06;
	const uint8_t DISCONNECT = 0x07;
	const uint8_t CLEAR_MEMORY = 0x10;
	const uint8_t GET_CCP_VERSION = 0x1B;
	const uint8_t SHORT_UP = 0x0F;
	const uint8_t BUILD_CHKSUM = 0x0E;
	const uint8_t EXCHANGE_ID = 0x17;
	const uint8_t PROGRAM = 0x18;
	const uint8_t PROGRAM6 = 0x22;
//blee@260629 1V04
	const uint8_t GET_ACTIVE_CAL_PAGE = 0x09;
	const uint8_t GET_S_STATUS = 0x0D;
	const uint8_t SELECT_CAL_PAGE = 0x11;
//End of (blee@260629 1V04)
}

/******************************************************
* Connect
*******************************************************/
namespace CCP_CONNECT {
	const uint8_t CMD = CCP_CMD::CONNECT;
	const uint8_t LENGTH = 3;
	const uint8_t CTR = 1;
	const uint8_t STATION_ADDR = 2;
}

/******************************************************
* Set MTA
*******************************************************/
namespace CCP_SET_MTA {
	const uint8_t CMD = CCP_CMD::SET_MTA;
	const uint8_t LENGTH = 8;
	const uint8_t CTR = 1;
	const uint8_t MTA_NUM = 2;
	const uint8_t ADDR_EXT = 3;
	const uint8_t ADDR_0 = 4;
	const uint8_t ADDR_1 = 5;
	const uint8_t ADDR_2 = 6;
	const uint8_t ADDR_3 = 7;
}

/******************************************************
* DNLOAD
*******************************************************/
namespace CCP_DNLOAD {
	const uint8_t CMD = CCP_CMD::DNLOAD;
	const uint8_t HEADER_LENGTH = 3;
	const uint8_t CTR = 1;
	const uint8_t SIZE = 2;
	const uint8_t DATA_START = 3;
}

/******************************************************
* UPLOAD
*******************************************************/
namespace CCP_UPLOAD {
	const uint8_t CMD = CCP_CMD::UPLOAD;
	const uint8_t LENGTH = 3;
	const uint8_t CTR = 1;
	const uint8_t SIZE = 2;
}

/******************************************************
* BUILD CHKSUM
*******************************************************/
namespace CCP_BUILD_CHKSUM {
	const uint8_t CMD = CCP_CMD::BUILD_CHKSUM;
	const uint8_t LENGTH = 8;
	const uint8_t CTR = 1;
	const uint8_t BLOCK_SIZE_0 = 4;
	const uint8_t BLOCK_SIZE_1 = 5;
	const uint8_t BLOCK_SIZE_2 = 6;
	const uint8_t BLOCK_SIZE_3 = 7;
}

#endif // CCPPROTOCOLDEFINITIONS_H

