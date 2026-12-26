#include <stdint.h>
#include "stm32f4xx.h"
enum { NONE, NULLBYTE };
typedef int USB_CDC_RXSTATUS_t;
#define RX_EMPTY 1
#define USB_CDC_CONNECTED 2
int USB_CDC_SendString(char *ptr, int end);
void USB_VCP_DataTx(uint8_t v);
void USB_CDC_Init(void);
int USB_CDC_GetStatus(void);
