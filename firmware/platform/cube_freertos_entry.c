#include "freertos_application.h"
#include "runtime_hooks.h"

/*
 * 在 CubeMX 生成的 MX_FREERTOS_Init() USER CODE 区域调用此函数。
 * 调用时调度器尚未启动，但 HAL、时钟和必要外设应已初始化。
 */
void MX_SchoolBus_FreeRTOS_Init(void)
{
    if (!freertos_application_start()) {
        runtime_log_text("FreeRTOS application initialization failed");
        for (;;) {
            /* 初始化失败时保持在安全停机状态，等待硬件看门狗复位。 */
        }
    }
}
