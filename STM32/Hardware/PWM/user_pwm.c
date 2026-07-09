#include "user_pwm.h"
void user_pwm(){
   RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2,ENABLE);
   TIM_TimeBaseInitTypeDef INIT;
   INIT.TIM_ClockDivision=TIM_CKD_DIV1;
   INIT.TIM_CounterMode=TIM_CounterMode_Up;
   INIT.TIM_Period=10000-1;
   INIT.TIM_Prescaler=42-1;
   TIM_TimeBaseInit(TIM2,&INIT);

   TIM_OCInitTypeDef OC_INIT;
   TIM_OCStructInit(&OC_INIT);

   OC_INIT.TIM_OCMode=TIM_OCMode_PWM1;
   OC_INIT.TIM_OCPolarity=TIM_OCPolarity_High;
   OC_INIT.TIM_OutputState=TIM_OutputState_Enable;
   OC_INIT.TIM_Pulse=10000-1;
   TIM_OC2Init(TIM2,&OC_INIT);
   TIM_OC2PreloadConfig(TIM2,TIM_OCPreload_Enable);
   TIM_ARRPreloadConfig(TIM2,ENABLE);
   TIM_Cmd(TIM2,ENABLE);
  
}
void user_set_pwm(int value){
    int val=value*10000/4095;
    TIM_SetCompare2(TIM2,val);
}