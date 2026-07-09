#include "Usart_Context.h"
#if RECV_NVIC
static  Usart_context context={0};
#endif
#if RECV_NVIC
void _usart_read_buf(uint8_t data,void *context){
    Usart_context *usart_context=(Usart_context*)(context);
    uint8_t *buf;
    if(usart_context->mode==1){
       buf=usart_context->buf1;
    }else{
      buf=usart_context->buf2;
    }
  if(usart_context->write_index < 128) {
    buf[usart_context->write_index++] = data;
  }
}
#endif
#if ((RECV_IDLE)&&(RECV_NVIC))
void _usart_idel_deal(void *context){
  Usart_context *usart_context=(Usart_context*)(context);
  usart_context->flag=1;
  usart_context->cur_len=usart_context->write_index;
  usart_context->write_index=0;
  if(usart_context->mode==1){
    usart_context->mode=2;
  }else{
    usart_context->mode=1;
  }
}
#endif 
void usart_context_init(Usart_Device *device){
    #if RECV_NVIC
     usart_nvic_register(device,_usart_read_buf,&context);
     #endif
     #if ((RECV_IDLE)&&(RECV_NVIC))
     usart_idle_register(device,_usart_idel_deal,&context);
     #endif
}
#if ((RECV_IDLE)&&(RECV_NVIC))
uint8_t Usart_Context_Read(uint8_t **buf){
    if(context.mode==1){
        *buf=context.buf2;
      }else{
        *buf=context.buf1;
      }
      context.flag=0;
      context.write_index=0;
      return context.cur_len;
}
//判断当前是否接收完成一个完整字符串
uint8_t Usart_Context_IsComplete(void){
    return context.flag;
}
#endif
