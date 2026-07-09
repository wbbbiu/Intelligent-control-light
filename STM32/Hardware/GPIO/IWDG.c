#include "IWDG.h"

/**
 * @brief  初始化独立看门狗
 * @param  prer: 预分频数: 0~7(只有低 3 位有效)
 * @param  rlr: 重装载寄存器值: 低 11 位有效 (最大 0xFFF)
 * @note   溢出时间计算公式: Tout = ((4 * 2^prer) * rlr) / 40 (单位: ms)
 * 例如: prer=4 (64分频), rlr=1000, 那么 Tout = (64 * 1000) / 40 = 2000ms = 2秒
 */
void IWDG_Init(uint8_t prer, uint16_t rlr) {
    // 1. 取消寄存器写保护 (向 IWDG_KR 写入
    // 0x5555)，允许修改预分频器和重装载寄存器
    IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable);

    // 2. 设置看门狗预分频值
    IWDG_SetPrescaler(prer);

    // 3. 设置看门狗重装载值
    IWDG_SetReload(rlr);

    // 4. 重载计数值喂狗 (向 IWDG_KR 写入 0xAAAA)，将重装载值赋给计数器
    IWDG_ReloadCounter();

    // 5. 启动看门狗 (向 IWDG_KR 写入 0xCCCC)
    IWDG_Enable();
}

/**
 * @brief  喂狗函数 (需要在主循环中定期调用，防止系统复位)
 */
void IWDG_Feed(void) {
    // 重载计数值 (向 IWDG_KR 写入 0xAAAA)
    IWDG_ReloadCounter();
}