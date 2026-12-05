# Развёртывание проекта под К1921ВГ015 (BSRMK50-KV1921) на чистой Windows

Инструкция по настройке среды разработки (VS Code + PlatformIO), драйверов программатора **BSRPROGJTAGCH347T** и запуску базового проекта (системный таймер на 1 мс + мигание светодиодами `PB4` и `PB5`).

---

## Шаг 1. Установка базового ПО

1. Скачайте и установите **Visual Studio Code**.
2. В VS Code откройте вкладку расширений (`Ctrl + Shift + X`), найдите и установите расширение **PlatformIO IDE**.
3. Дождитесь завершения фоновой установки встроенного Python и ядра PlatformIO, после чего перезапустите VS Code.
4. Скачайте утилиту **Zadig** (из папки `files` репозитория `BSRPROGJTAGCH347T` или с официального сайта).

---

## Шаг 2. Установка драйвера программатора CH347T

1. Подключите программатор **BSRPROGJTAGCH347T** к USB-порту компьютера.
2. Запустите **Zadig** от имени администратора.
3. В верхнем меню выберите **Options → List All Devices**.
4. В выпадающем списке найдите устройство **USB to UART+JTAG (Interface 2)**.
5. В поле целевого драйвера (справа от зелёной стрелки) выберите **WinUSB** и нажмите **Replace Driver** (или **Install Driver**).

---

## Шаг 3. Установка платформы и пакетов в PlatformIO

Возьмите архивы из репозитория `BSRPROGJTAGCH347T` и распакуйте их в директорию `C:\Users\<Имя_пользователя>\.platformio\`:

1. **В папку `.platformio\platforms\`** распакуйте `k1921vg015.zip`.
2. **В папку `.platformio\packages\`** распакуйте:
   - `framework-k1921vg015-sdk.zip`
   - `tool-openocd-k1921vg015.zip`

> **Важно:** следите, чтобы при распаковке не создавались двойные вложенные папки. Например, внутри `.platformio\platforms\k1921vg015\` должны сразу лежать `platform.json` и папка `builder`.

---

## Шаг 4. Создание структуры проекта

Создайте папку для проекта по пути **без кириллицы и пробелов** (например, `C:\k1921_test\`) со следующей структурой:

```text
C:\k1921_test\
├── src\
│   └── main.c
└── platformio.ini
```

### Файл `platformio.ini`

```ini
[platformio]
src_dir = src

[env:generic_vg015]
platform = k1921vg015
board = generic_vg015
framework = framework-k1921vg015-sdk

build_type = debug
build_flags = 
    -D HSECLK_VAL=16000000
    -D SYSCLK_PLL
    -D CKO_NONE
    -D RETARGET

debug_build_flags = -O0 -ggdb3 -g3

; Прошивка и отладка через CH347T
upload_protocol = ch347t
debug_tool = openocd
debug_init_break = tbreak main

monitor_speed = 115200
```

### Файл `src\main.c`

```c
#include <plib015.h>
#include <system_k1921vg015.h>
#include <mtimer.h>
#include <riscv-irq.h>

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

int main(void)
{
    SystemInit();

    // Тактирование порта B
    RCU_AHBClkCmd(RCU_AHBClk_GPIOB, ENABLE);
    RCU_AHBRstCmd(RCU_AHBRst_GPIOB, ENABLE);

    // Настройка светодиодов: PB4 (красный) и PB5 (голубой)
    GPIO_Init_TypeDef GPIO_InitStruct;
    GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Pin = GPIO_Pin_4 | GPIO_Pin_5;
    GPIO_InitStruct.Out = ENABLE;
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    // Начальное состояние (перемигивание по очереди)
    GPIO_SetBits(GPIOB, GPIO_Pin_4);
    GPIO_ClearBits(GPIOB, GPIO_Pin_5);

    SysTick_Init();

    uint32_t last_blink = 0;

    while (1)
    {
        if ((sys_ticks - last_blink) >= 500)
        {
            last_blink = sys_ticks;
            GPIO_ToggleBits(GPIOB, GPIO_Pin_4 | GPIO_Pin_5);
        }
    }
}
```

---

## Шаг 5. Сборка, прошивка и отладка

1. В VS Code откройте вкладку **PlatformIO** (иконка муравья на левой панели) → **PIO Home → Open → Open Project** и выберите `C:\k1921_test`.
2. Нажмите **Build** (иконка галочки `✓` на нижней панели). При первой сборке PlatformIO автоматически скачает тулчейн `toolchain-riscv` из интернета.
3. Соедините программатор **CH347T** с отладочной платой **BSRMK50-KV1921** по интерфейсу JTAG:
   - Для простой прошивки достаточно питания `+3.3 В` с самого программатора.
   - Для стабильной пошаговой отладки подайте на плату штатное внешнее двухканальное питание.
4. **Прошивка:** нажмите **Upload** (стрелка `→` на нижней панели). Красный (`PB4`) и голубой (`PB5`) светодиоды на плате начнут перемигиваться с интервалом 500 мс.
5. **Отладка:** поставьте точку останова в `main.c` и нажмите **`F5`**.
