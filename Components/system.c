#include "system.h"
#include "crsf.h"
#include "si24r1.h"
#include "motor.h"
#include "lcd.h"
#include "lcd_func.h"
extern rc_data_t crsf_data; // 最新RC数据

/////////////////////////////////////////DEBUG/////////////////////////////////////////
// 调试串口相关配置 若改动注意修改对应中断函数!
#define DEBUG_UART USART1 
#define DEBUG_UART_TX_DMA DMA2 
#define DEBUG_UART_TX_DMA_STREAM LL_DMA_STREAM_7
#define DEBUG_UART_TX_BUFFER_SIZE 128
uint8_t log_buffer[DEBUG_UART_TX_BUFFER_SIZE];
void slog(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf((char*)log_buffer, sizeof(log_buffer), fmt, args);
    va_end(args);
    debug_uart_tx(log_buffer, strlen((char*)log_buffer));
}
void slog_dma(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf((char*)log_buffer, sizeof(log_buffer), fmt, args);
    va_end(args);
    debug_uart_tx_dma((uint32_t)log_buffer, strlen((char*)log_buffer));
}
void debug_uart_tx(uint8_t *buffer, uint32_t len)
{
    uint32_t index = 0;
    uint8_t *p = buffer;
    for (index = 0; index < len; index++){
        while (!LL_USART_IsActiveFlag_TXE(DEBUG_UART));
        LL_USART_TransmitData8(DEBUG_UART, *p++);
        }
    while(!LL_USART_IsActiveFlag_TC(DEBUG_UART));
}
void debug_uart_tx_dma(uint32_t buffer_addr, uint32_t len)
{
    debug_uart_configure_tx_dma(buffer_addr, len);
    debug_uart_tx_dma_enable();
}
void debug_uart_tx_dma_cplt_callback(void){}
void debug_uart_tx_dma_enable(void)
{
    LL_USART_EnableDMAReq_TX(DEBUG_UART);
    LL_DMA_EnableStream(DEBUG_UART_TX_DMA, DEBUG_UART_TX_DMA_STREAM);
}
void debug_uart_tx_dma_disable(void)
{
    LL_DMA_DisableStream(DEBUG_UART_TX_DMA, DEBUG_UART_TX_DMA_STREAM);
}
void debug_uart_configure_tx_dma(uint32_t buffer_addr, uint32_t len)
{
    LL_DMA_ConfigAddresses(DEBUG_UART_TX_DMA, DEBUG_UART_TX_DMA_STREAM, (uint32_t)buffer_addr, LL_USART_DMA_GetRegAddr(DEBUG_UART), LL_DMA_DIRECTION_MEMORY_TO_PERIPH);
    LL_DMA_SetDataLength(DEBUG_UART_TX_DMA, DEBUG_UART_TX_DMA_STREAM, len);
    LL_DMA_EnableIT_TC(DEBUG_UART_TX_DMA, DEBUG_UART_TX_DMA_STREAM);
    LL_DMA_EnableIT_TE(DEBUG_UART_TX_DMA, DEBUG_UART_TX_DMA_STREAM);
}
/////////////////////////////////////////DEBUG/////////////////////////////////////////

/////////////////////////////////////////CRSF//////////////////////////////////////////
// CRSF 串口相关配置 若改动注意修改对应中断函数!
#define CRSF_UART USART2            // UART2作为CRSF接收串口
#define CRSF_UART_BUFFER_SIZE 128   // CRSF UART RX BUFFER
volatile uint8_t crsf_uart_buffer_1[CRSF_UART_BUFFER_SIZE];
volatile uint16_t crsf_uart_buffer_1_size = 0;
volatile uint8_t crsf_uart_buffer_2[CRSF_UART_BUFFER_SIZE];
volatile uint16_t crsf_uart_buffer_2_size = 0;
volatile uint8_t crsf_uart_buffer_index = 0;
// CRSF 串口接收中断回调函数
void crsf_callback(void)
{
    uint8_t data = LL_USART_ReceiveData8(CRSF_UART);
    if(crsf_uart_buffer_index == 0){
        if(crsf_uart_buffer_1_size >= CRSF_UART_BUFFER_SIZE){//full
            crsf_uart_buffer_2_size = 0;
            crsf_uart_buffer_index = 1;
            crsf_uart_buffer_2[crsf_uart_buffer_2_size] = data;
            crsf_uart_buffer_2_size ++;
        }else{
            crsf_uart_buffer_1[crsf_uart_buffer_1_size] = data;
            crsf_uart_buffer_1_size ++;
        }
    }else if(crsf_uart_buffer_index == 1){
        if(crsf_uart_buffer_2_size >= CRSF_UART_BUFFER_SIZE){//full
            crsf_uart_buffer_1_size = 0;
            crsf_uart_buffer_index = 0;
            crsf_uart_buffer_1[crsf_uart_buffer_1_size] = data;
            crsf_uart_buffer_1_size ++;
        }else{
            crsf_uart_buffer_2[crsf_uart_buffer_2_size] = data;
            crsf_uart_buffer_2_size ++;
        }
    }
}
// 高频率运行 处理UART缓冲区数据
void crsf_process(void)
{
    if(crsf_uart_buffer_index == 1){ // 当前buffer1空闲 可以读取
        for(uint16_t i=0; i< crsf_uart_buffer_1_size; i++){
            crsf_process_byte(crsf_uart_buffer_1[i]);
        }
        crsf_uart_buffer_1_size = 0; // 复位
    }else if(crsf_uart_buffer_index == 0){ // 当前buffer2空闲 可以读取
        for(uint16_t i=0; i< crsf_uart_buffer_2_size; i++){
            crsf_process_byte(crsf_uart_buffer_2[i]);
        }
        crsf_uart_buffer_2_size = 0; // 复位
    }
}
// 启动CRSF串口中断接收
void crsf_start(void)
{
    LL_USART_ClearFlag_ORE(CRSF_UART);
    LL_USART_EnableIT_RXNE(CRSF_UART);
}
/////////////////////////////////////////CRSF//////////////////////////////////////////

////////////////////////////////////////SYSTICK////////////////////////////////////////
// 系统tick相关配置 若改动注意修改对应中断函数!
#define SYSTEN_TICK_TIM TIM10 // TIM10作为系统1KHz tick中断定时器
volatile bool _millis_update = false; // 系统tick更新标志
volatile uint32_t _millis = 0; // 系统tick时间戳
void system_tick_start(void)
{
    LL_TIM_ClearFlag_UPDATE(SYSTEN_TICK_TIM);
    LL_TIM_EnableIT_UPDATE(SYSTEN_TICK_TIM);
    LL_TIM_EnableCounter(SYSTEN_TICK_TIM);
}
void system_tick_callback(void)
{
    _millis_update = true;
    _millis ++;
}
uint32_t millis(void)
{
    return _millis;
}
void handle_systick_led(void)
{
    static uint16_t _ms_tick=0;
    _ms_tick ++;
    if(_ms_tick >= 1000)_ms_tick = 0;
    if(_ms_tick==0 || _ms_tick==130){LED2_ON();}
    if(_ms_tick==30 || _ms_tick==160){LED2_OFF();}
}
////////////////////////////////////////SYSTICK////////////////////////////////////////

// 900ms
void led_init_show(void)
{
    LED1_OFF(); LED2_OFF(); LED3_OFF();
    for(uint8_t i=0; i<3; i++){
        LED1_ON(); HAL_Delay(100); LED1_OFF();
        LED2_ON(); HAL_Delay(100); LED2_OFF();
        LED3_ON(); HAL_Delay(100); LED3_OFF();
    }
}

void system_init(void)
{
    led_init_show();
    slog("System Init\r\n");

    for(uint8_t i=0; i<5; i++){
        if(si24r1_check_connection()){
            slog("SI24R1 Init Success\r\n");
            si24r1_init(MODE_TX);
            break;
        }
        if(i==4){
            slog("SI24R1 Detect Failed\r\n");
        }
    }

    slog("CRSF Init\r\n");
    crsf_start();

    slog("Motor Init\r\n");
    motor_open_stop();
    motor_tim_start();

    slog("LCD Init\r\n");
    lcd_pwm_start();
    lcd_pwm_set(1.0);

    // 这个LCD需要初始化两遍才能开启显示 不知道为什么
    lcd_init();
    lcd_init();

    LCD_Fill(0,0,160,80, BLACK); // clear

    slog("SYSTEM Timer Start\r\n");
    system_tick_start();
}

void system_loop(void)
{
    if(_millis_update){ // 1kHz
        _millis_update = false;
        handle_systick_led();

        if(crsf_data.button1){ // break mode 刹车模式
            motor_set_norm(MOTOR1, crsf_data.pitch, true);
        }else{ // slide mode 滑行模式
            motor_set_norm(MOTOR1, crsf_data.pitch, false);
        }

    }else{
        crsf_process();
    }
}

// LCD_ShowString(0, 0, (uint8_t*)"OmniCar", WHITE, BLACK, 12, 0); // size: 12 16 24 32
// LCD_ShowString(0, 13, (uint8_t*)"OmniCar", WHITE, BLACK, 16, 0); // size: 12 16 24 32
// LCD_ShowString(0, 29, (uint8_t*)"OmniCar", WHITE, BLACK, 24, 0); // size: 12 16 24 32
// LCD_ShowString(0, 53, (uint8_t*)"OmniCar", WHITE, BLACK, 32, 0); // size: 12 16 24 32
