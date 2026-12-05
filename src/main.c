#include <plib015.h>
#include <system_k1921vg015.h>
#include <mtimer.h>
#include <riscv-irq.h>
#include <stdio.h>

volatile uint32_t sys_ticks = 0;

void mtimer_irq_handler(void)
{
    sys_ticks++;
    mtimer_set_raw_time_cmp(MTIMER_MSEC_TO_CLOCKS(1));
}

void SysTick_Init(void)
{
    riscv_irq_init();
    riscv_irq_set_handler(RISCV_IRQ_MTI, mtimer_irq_handler);
    mtimer_set_raw_time_cmp(MTIMER_MSEC_TO_CLOCKS(1));
    riscv_irq_enable(RISCV_IRQ_MTI);
    riscv_irq_global_enable();
}

void UART2_Init(uint32_t baudrate)
{
    // 1. Тактирование и сброс GPIOA и UART2
    RCU_AHBClkCmd(RCU_AHBClk_GPIOA, ENABLE);
    RCU_AHBRstCmd(RCU_AHBRst_GPIOA, ENABLE);

    RCU_APBClkCmd(RCU_APBClk_UART2, ENABLE);
    RCU_APBRstCmd(RCU_APBRst_UART2, ENABLE);

    // 2. Тактируем UART2 напрямую от внешнего кварца HSE (16 МГц)
    RCU_UARTClkConfig(UART2_Num, RCU_PeriphClk_HseClk, 0, DISABLE);
    RCU_UARTClkCmd(UART2_Num, ENABLE);
    RCU_UARTRstCmd(UART2_Num, ENABLE);

    // 3. Пины PA4 (UART2_RX / LB2) и PA5 (UART2_TX / LB1) -> AF1
    GPIO_Init_TypeDef GPIO_InitStruct;
    GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Pin = GPIO_Pin_4 | GPIO_Pin_5;
    GPIO_InitStruct.AltFunc = ENABLE;
    GPIO_InitStruct.AltFuncNum = GPIO_AltFuncNum_1;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    // 4. Настройка параметров UART2 (115200 8N1)
    UART_Init_TypeDef UART_InitStruct;
    UART_StructInit(&UART_InitStruct);
    UART_InitStruct.BaudRate = baudrate;
    UART_InitStruct.DataWidth = UART_DataWidth_8;
    UART_InitStruct.StopBit = UART_StopBit_1;
    UART_InitStruct.ParityBit = UART_ParityBit_Disable;
    UART_InitStruct.FIFO = ENABLE;
    UART_Init(UART2, &UART_InitStruct);

    // 5. Включаем сам блок UART2, передатчик и приёмник
    UART_TxCmd(UART2, ENABLE);
    UART_RxCmd(UART2, ENABLE);
    UART_Cmd(UART2, ENABLE);
}

void UART2_SendString(const char *str)
{
    while (*str)
    {
        uint32_t timeout = 100000;
        while ((UART_FlagStatus(UART2, UART_Flag_TxFIFOFull) == SET) && (--timeout));
        if (timeout == 0) break;
        UART_SendData(UART2, (uint8_t)(*str++));
    }
}

int main(void)
{
    SystemInit();

    // Настройка светодиодов PB4 (красный) и PB5 (голубой)
    RCU_AHBClkCmd(RCU_AHBClk_GPIOB, ENABLE);
    RCU_AHBRstCmd(RCU_AHBRst_GPIOB, ENABLE);

    GPIO_Init_TypeDef GPIO_InitStruct;
    GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Pin = GPIO_Pin_4 | GPIO_Pin_5;
    GPIO_InitStruct.Out = ENABLE;
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_SetBits(GPIOB, GPIO_Pin_4);
    GPIO_ClearBits(GPIOB, GPIO_Pin_5);

    SysTick_Init();
    UART2_Init(115200);

    uint32_t last_blink = 0;
    uint32_t last_print = 0;
    char msg[64];

    while (1)
    {
        if ((sys_ticks - last_blink) >= 500)
        {
            last_blink = sys_ticks;
            GPIO_ToggleBits(GPIOB, GPIO_Pin_4 | GPIO_Pin_5);
        }

        if ((sys_ticks - last_print) >= 1000)
        {
            last_print = sys_ticks;
            snprintf(msg, sizeof(msg), "Uptime: %lu ms | SysClk: %lu Hz\r\n", sys_ticks, SystemCoreClock);
            UART2_SendString(msg);
        }
    }
}
