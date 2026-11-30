/*
 * com_handler.c
 *
 *  Created on: Nov 26, 2026
 *      Author: Hamza
 */

#include "com_handler.h"

//internal functions

void _COM_Wakeup(void* ctx)
{
  ComPort_t* com = (ComPort_t*)ctx;

  BaseType_t high_woken = 0;

  vTaskNotifyGiveFromISR(com->_cp_task, &high_woken);

  portYIELD_FROM_ISR(high_woken);
}


void _COM_Task(void* pvParameters)
{
  ComPort_t* com = (ComPort_t*)(pvParameters);

  //UART setup
  if(com->_cp_v == ComPort_UART)
    {
      wUART_SetDRCallback(com->_lwrap._wuart, _COM_Wakeup, (void*)com);
      wUART_OpenRXDMA(com->_lwrap._wuart);
    }
  //USB setup
  else if(com->_cp_v == ComPort_USB)
    {
      USB_SetDRCallback(com->_lwrap._wusb, _COM_Wakeup, (void*)com);
    }

  //wait for parser setup
  while(com->_prs._prs_v == PARSER_NOCONF)
    {
      ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    }


  while(1)
    {
      uint32_t _to = (com->_prs._prs_v==TIMEOUT?pdMS_TO_TICKS(com->_prs._timeout._to):portMAX_DELAY);
      ulTaskNotifyTake(pdTRUE, _to);

      switch(com->_cp_v)
      {
	case ComPort_UART:
	  //flush the FIFO and parse it
	  while(FIFO_GetCount(&com->_lwrap._wuart->_rx_fifo) > 0)
	    {
	      uint32_t cnt = wUART_ReadRXFIFO(com->_lwrap._wuart, com->_temp_buf, MAX_PACKET_SIZE);
	      for(uint32_t i = 0; i < cnt; i++)
		{
		  Packet_t pckt = Parser_ParseByte(&com->_prs, (com->_temp_buf+i));
		  if(pckt._dp == NULL) continue;

		  //TODO: update to freeing stale packet instead of newest
		  BaseType_t sts = xQueueSend(com->_pckt_queue, (void*)&pckt, 0);
		  if(sts != pdPASS) FreePacket(pckt);
		}
	    }
	  break;

	case ComPort_USB:
	  //flush the FIFO and parse it
	  while(FIFO_GetCount(&com->_lwrap._wusb->_rx_fifo) > 0)
	    {
	      uint32_t cnt = USB_ReadRXFIFO(com->_lwrap._wusb, com->_temp_buf, MAX_PACKET_SIZE);
	      for(uint32_t i = 0; i < cnt; i++)
		{
		  Packet_t pckt = Parser_ParseByte(&com->_prs, (com->_temp_buf+i));
		  if(pckt._dp == NULL) continue;

		  BaseType_t sts = xQueueSend(com->_pckt_queue, (void*)&pckt, 0);
		  if(sts != pdPASS) FreePacket(pckt);
		}
	    }
	  break;
      }

      if(com->_prs._prs_v == TIMEOUT)
	{
	  Packet_t pckt = Parser_ParseByte(&com->_prs, NULL);
	  if(pckt._dp == NULL) continue;

	  BaseType_t sts = xQueueSend(com->_pckt_queue, (void*)&pckt, 0);
	  if(sts != pdPASS) FreePacket(pckt);
	}
    }
}

//interfacing functions
ComPort_Status COM_Open(ComPort_t* com, LWrapper lwrap, ComPortVal type)
{
  if(!(type == ComPort_UART || type == ComPort_USB)) return COM_ERROR;

  com->_lwrap = lwrap;

  com->_cp_v = type;

  com->_pckt_queue = xQueueCreate(MAX_PACKET_QUEUE_LEN, sizeof(Packet_t));

  com->_temp_buf = NULL;
  com->_temp_buf = pvPortMalloc(MAX_PACKET_SIZE);
  if(com->_temp_buf == NULL)
    {
      COM_Close(com);
      return COM_ERROR;
    }

  com->_prs._prs_v = PARSER_NOCONF;

  BaseType_t sts = xTaskCreate(_COM_Task, "COM", 256, (void*)com, configMAX_PRIORITIES-1, &com->_cp_task);
  if(sts != pdPASS)
    {
      COM_Close(com);
      return COM_ERROR;
    }

  return COM_OK;
}

void COM_Close(ComPort_t* com)
{
  com->_lwrap._wuart = NULL;
  com->_lwrap._wusb = NULL;

  if(com->_cp_task != NULL) vTaskDelete(com->_cp_task);
  if(com->_pckt_queue != NULL) vQueueDelete(com->_pckt_queue);
  vPortFree(com->_temp_buf);

  com->_cp_task = NULL;
  com->_pckt_queue = NULL;
  com->_temp_buf = NULL;
}

ComPort_Status COM_Write(ComPort_t* com, Packet_t packet);
Packet_t COM_Read(ComPort_t* com);

