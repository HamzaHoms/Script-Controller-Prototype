/*
 * com_handler.h
 *
 *  Created on: Nov 26, 2026
 *      Author: Hamza
 */

#ifndef INC_COM_HANDLER_H_
#define INC_COM_HANDLER_H_

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "usb_cdc_wrapper.h"
#include "uart_wrapper_stream.h"
#include "packets.h"


//Packet Parser Section===========================================================

typedef enum
{
  PARSER_NOCONF = 0,
  PARSER_NONE = 1,
  DELIM = 2,
  SYNC = 3,
  TIMEOUT = 4
} ParserVal;


typedef enum
{
  DELIM_IDLE = 0,
  DELIM_START = 1,
  DELIM_PAYLOAD = 2,
  DELIM_DELIMITER = 3
} Parser_DelimState;

typedef enum
{
  SYNC_IDLE = 0,
  SYNC_S_CHUNK = 1,
  SYNC_HEADER = 2,
  SYNC_PAYLOAD = 3,
  SYNC_CRC = 4
} Parser_SyncState;

typedef enum
{
  CRC_NONE = 0,
  CRC_XOR8 = 1,
  CRC_CCITT16 = 2,
  CRC_CRC32 = 3
} CRC_Type;

typedef enum
{
  TIMEOUT_IDLE = 0,
  TIMEOUT_READING = 1,
} Parser_TimeoutState;


typedef struct Delim_Conf
{
  uint8_t _delim_start_cnt; //number of start delimiter bytes, should not be more than 2
  uint8_t _delim_start_val[2]; //delimiter start byte values

  uint8_t _delim_end_cnt; //number of start delimiter bytes, should not be more than 2
  uint8_t _delim_end_val[2]; //delimiter start byte values

  bool _start_delim; //if false, no start delimiter is used, if true, the start delimiter is used
  //if not start delimiter is used, the first byte after startup
  //is always taken as the first byte of the first packet

} Delim_Conf;


typedef struct Sync_Conf
{
  uint8_t _sync_val_len; //how many sync bytes to look for
  uint8_t _sync_val[4]; //what the sync bytes are

  uint8_t _packet_len_cnt; //how many bytes store the length of the packet

  uint8_t _crc_len; //how many bytes the CRC value appended to the packet will be
  CRC_Type _crc_t;

  bool _b_endian; //are the _sync_val and _crc_val big endian or little endian
} Sync_Conf;


typedef struct
{
  //parser mode
  ParserVal _prs_v;

  uint8_t* _pckt_start;

  union
  {

    //delimiter parser config and state machine data
    struct
    {
      //config
      uint8_t _delim_start_cnt; //number of start delimiter bytes, should not be more than 2
      uint8_t _delim_start_val[2]; //delimiter start byte values

      uint8_t _delim_end_cnt; //number of start delimiter bytes, should not be more than 2
      uint8_t _delim_end_val[2]; //delimiter start byte values

      bool _start_delim; //if false, no start delimiter is used, if true, the start delimiter is used
      //if no start delimiter is used, the first byte after startup
      //is always taken as the first byte of the first packet

      //state machine
      uint32_t _pckt_size; //size of the packet after parsing is complete
      uint32_t _pckt_idx; //how many bytes the parser has parsed since the beginning of the state change
      //important to note that this index not only tracks payload
      //but also tracks how many sync bytes and crc bytes have been read
      Parser_DelimState _sts;
    } _delim;

    //sync byte parser config and state machine data
    struct
    {
      //config
      uint8_t _sync_val_len; //how many sync bytes to look for
      uint8_t _sync_val[4]; //what the sync bytes are

      uint8_t _packet_len_cnt; //how many bytes store the length of the packet

      uint8_t _crc_len; //how many bytes the CRC value appended to the packet will be
      CRC_Type _crc_t;

      bool _b_endian; //are the _sync_val and _crc_val big endian or little endian

      //state machine
      uint32_t _pckt_len; //length of the packet from the header
      uint32_t _pckt_idx; //how many packets the parser has parsed since the beginning of the state change
      //important to note that this packet not only tracks payload
      //but also tracks how many sync bytes and crc bytes have been read
      uint8_t _crc_val[4]; //the crc byte values

      Parser_SyncState _sts;
    } _sync;

    //timeout parser config and state machien data
    struct
    {
      //config
      uint32_t _to; //the max timeout

      //state machine
      uint32_t _pckt_idx; //how many packets the parser has parsed since the beginning of the state change
      uint32_t _pckt_size; //size of the packet after parsing is complete
      uint32_t _last_tick; //the tick value of the last parse
      Parser_TimeoutState _sts;
    } _timeout;

  };

} Parser_t;

//internal functions
Packet_t _Parser_ParseByte_DELIM(Parser_t* prs, uint8_t* byte);
Packet_t _Parser_ParseByte_SYNC(Parser_t* prs, uint8_t* byte);
Packet_t _Parser_ParseByte_TIMEOUT(Parser_t* prs, uint8_t* byte);

//interfacing functions
void Parser_SetMode(Parser_t* prs, ParserVal mode);

void Parser_DELIM_Conf(Parser_t* prs, Delim_Conf dlm_conf);
void Parser_SYNC_Conf(Parser_t* prs, Sync_Conf sync_conf);
void Parser_TIMEOUT_Conf(Parser_t* prs, uint32_t timeout);

Packet_t Parser_ParseByte(Parser_t* prs, uint8_t* byte);


//Packet Section==================================================================


//ComPort Section=================================================================


#define MAX_PACKET_QUEUE_LEN 16

typedef enum
{
  ComPort_NoVal = 0,
  ComPort_UART = 1,
  ComPort_USB = 2
} ComPortVal;

typedef enum
{
  COM_OK = 0,
  COM_ERROR = 1
}ComPort_Status;

typedef union
{
  wUART* _wuart;
  wUSBD* _wusb;
} LWrapper;

typedef struct
{
  ComPortVal _cp_v;

  LWrapper _lwrap;

  TaskHandle_t _cp_task;
  QueueHandle_t _pckt_queue;
  Parser_t _prs;

  uint8_t* _temp_buf;

} ComPort_t;

//Access Macros

//internal functions

void _COM_Task(void*);
void _COM_Wakeup(void* ctx);

//interfacing functions
ComPort_Status COM_Open(ComPort_t* com, LWrapper lwrap, ComPortVal type);
void COM_Close(ComPort_t* com);

ComPort_Status COM_Write(ComPort_t* com, Packet_t packet);
Packet_t COM_Read(ComPort_t* com);


#endif /* INC_COM_HANDLER_H_ */
