#include "Voice.h"

#include "IoT_Usart.h"
#include "Led/WS2812_Base.h"
#include "Led/WS2812_Config.h"
#include "WS2812_Core.h"
#include "main_config.h"
#include "string.h"

uint8_t voice_rx_dma_buf[VOICE_DMA_BUF_SIZE] = {0};
uint8_t voice_tx_dma_buf[VOICE_DMA_BUF_SIZE] = {0};
IoT_Usart_t voice_usart = {0};

UsartFunc_Config voice_usart_context = {0};

void Usart_Load(void) {
    UsartDevice_Config* usart_context = &voice_usart_context.usart_config;
    usart_context->usart = VOICE_USART_NOW;
    usart_context->baud = VOICE_BAUD;
    usart_context->RX_port = VOICE_RX_PORT;
    usart_context->TX_port = VOICE_TX_PORT;
    usart_context->RX_pin = VOICE_RX_PIN;
    usart_context->TX_pin = VOICE_TX_PIN;
    Dma_Arg* rx_dma_arg = &voice_usart_context.rx_dma_arg;
    rx_dma_arg->dma_mem_addr = (uint32_t)voice_rx_dma_buf;
    rx_dma_arg->dma_periph_addr = VOICE_RX_PER_ADDR;
    rx_dma_arg->dma_buf_size = VOICE_DMA_BUF_SIZE;
    rx_dma_arg->dma_priority = DMA_Priority_VeryHigh;
    rx_dma_arg->channel = VOICE_RX_DMA_CHANNEL;
    rx_dma_arg->dma_stream = VOICE_RX_DMA_STREAM;
    Dma_Arg* tx_dma_arg = &voice_usart_context.tx_dma_arg;
    tx_dma_arg->dma_mem_addr = (uint32_t)voice_tx_dma_buf;
    tx_dma_arg->dma_periph_addr = VOICE_TX_PER_ADDR;
    tx_dma_arg->dma_buf_size = VOICE_DMA_BUF_SIZE;
    tx_dma_arg->dma_priority = DMA_Priority_VeryHigh;
    tx_dma_arg->channel = VOICE_TX_DMA_CHANNEL;
    tx_dma_arg->dma_stream = VOICE_TX_DMA_STREAM;
}
void Voice_Init(void) {
    Usart_Load();
    UsartFunc_Init(&voice_usart.usart_func, Voice_Idle_Handler, NULL,
                   &voice_usart_context);
    NVIC_Configuration(DMA1_Stream1_IRQn, 0, 0);
}

void Voice_Frame_Handler(IoT_Protocol_Frame_t* frame) {
    print_str(0, 1, "voice frame");
    switch (frame->cmd_type) {
        case VOICE_LAMP_ON:
            print_str(0, 2, "voice lamp on");
            Lamp_Start();
            break;
        case VOICE_LAMP_OFF:
            print_str(0, 2, "voice lamp off");
            Lamp_Stop();
            break;
        case VOICE_LAMP_BRIGHT:
            print_str(0, 2, "voice lamp bright");
            Lamp_Bright();
            break;
        case VOICE_LAMP_DARK:
            print_str(0, 2, "voice lamp dark");
            Lamp_Dark();
            break;
        case VOICE_LAMP_COLOR:
            print_str(0, 2, "voice lamp color");
            Lamp_SetColor(frame->payload[0]);
            break;
        case VOICE_QUERY_WEATHER:
            print_str(0, 2, "voice query weather");
            Event_Push(TEMP_QUERY_EVENT, NULL);
            break;
        case VOICE_QUERY_DATE:
            print_str(0, 2, "voice tts");
            Event_Push(CALENDAR_QUEUE_EVENT, NULL);
            break;
        default:
            break;
    }
}
void Voice_Idle_Handler(void* context) {
    IoT_NewDataPush(&voice_usart);
    Event_Push(VOICE_FRAME_PARSE, &voice_usart.protocol);
}
void DMA1_Stream1_IRQHandler(void) {
    if (DMA_GetITStatus(VOICE_RX_DMA_STREAM, DMA_IT_TCIF1) != RESET) {
        IoT_NewDataPush(&voice_usart);
        Event_Push(VOICE_FRAME_PARSE, &voice_usart.protocol);
        DMA_ClearITPendingBit(VOICE_RX_DMA_STREAM, DMA_IT_TCIF1);
    }
    if (DMA_GetITStatus(VOICE_RX_DMA_STREAM, DMA_IT_HTIF1) != RESET) {
        // print_str(0,3,"htif1");
        IoT_NewDataPush(&voice_usart);
        Event_Push(VOICE_FRAME_PARSE, &voice_usart.protocol);
        DMA_ClearITPendingBit(VOICE_RX_DMA_STREAM, DMA_IT_HTIF1);
    }
}
// 设置音量
void Voice_Volume_Set(uint8_t volume) {
    uint16_t len = Build_IoT_Frame(voice_tx_dma_buf, VOICE_DMA_BUF_SIZE,
                                   &volume, 1, STM32, VOICE, VOICE_VOLUME);
    UsartFunc_Send(&voice_usart.usart_func, voice_tx_dma_buf, len);
}
// 文本转语音
void Voice_TTS(char* text) {
    uint16_t len =
        Build_IoT_Frame(voice_tx_dma_buf, VOICE_DMA_BUF_SIZE, (uint8_t*)text,
                        strlen(text), STM32, VOICE, VOICE_TTS);
    UsartFunc_Send(&voice_usart.usart_func, voice_tx_dma_buf, len);
}
