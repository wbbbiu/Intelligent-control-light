#include"pwm_base.h"
#define PSC_MAX 65535
static inline void pwm_oc_set(PWM_Info *info,TIM_OCInitTypeDef *INIT){ 
  
     switch (info->channel)
     {
     case 1:
       TIM_OC1Init(info->tim,INIT);
       TIM_OC1PreloadConfig(info->tim,TIM_OCPreload_Enable);
        break;
    case 2:
         TIM_OC2Init(info->tim,INIT);
        TIM_OC2PreloadConfig(info->tim,TIM_OCPreload_Enable);
         break;
    case 3:
       TIM_OC3Init(info->tim,INIT);
       TIM_OC3PreloadConfig(info->tim,TIM_OCPreload_Enable);
        break;
    case 4:
       TIM_OC4Init(info->tim,INIT);
       TIM_OC4PreloadConfig(info->tim,TIM_OCPreload_Enable);
        break;
     default:
        break;
     }
}
int PWM_BaseInit(PWM_Info *info){
    uint32_t tim_hz=84000000;
     //基础计时器本身就不支持PWM
    if(info->tim==TIM6||info->tim==TIM7){
        info->error.bits.module=MOD_PWM;
        info->error.bits.errno=PWMERR_TIM_ERR;
        return -1;
    }
    //初始化这个TIM时钟
    TIM_Ret ret=TIM_Clock_Init(info->tim);
    //查看时钟是否已经被占用
     if(G_TIM_Usage_Bitmap&(1<<(ret.id-1))){
        info->error.bits.module=MOD_PWM;
        info->error.bits.errno=PWMERR_TIM_OCCUPY;
        return -1;
     }else{
        //根据APB1和2这个时钟频率不同
        if(ret.aph==1){
            tim_hz=84000000;
        }else{
            tim_hz=168000000;
        }
        G_TIM_Usage_Bitmap|=(1<<(ret.id-1));
        
     }
    TIM_TimeBaseInitTypeDef TINIT;
    TIM_TimeBaseStructInit(&TINIT);
    //不分频
    TINIT.TIM_ClockDivision=TIM_CKD_DIV1;
    //如果大于我们的最大分配
    if(info->resolution>PSC_MAX){
        info->error.bits.module=MOD_PWM;
        info->error.bits.errno=PWMERR_RESOLUTION_LARGE;
        return -1;
    }
    TINIT.TIM_Period=info->resolution-1;
    uint32_t val =(tim_hz/(info->resolution*info->frequency_pwm))-1;
    //这个要求下的周期达不到说明,频率太低
    if(val>PSC_MAX){
        info->error.bits.module=MOD_PWM;
        info->error.bits.errno=PWMERR_FREQUENCY_LOW;
        return -1;
    }
    TINIT.TIM_Prescaler=val;//频率设置
    TINIT.TIM_CounterMode=TIM_CounterMode_Up;//计数模式
    TIM_TimeBaseInit(info->tim,&TINIT);

    TIM_OCInitTypeDef OC_INIT;
    OC_INIT.TIM_Pulse=info->resolution/2;
    info->now_duty=info->resolution/2;
    OC_INIT.TIM_OCMode=TIM_OCMode_PWM1;//使用PWM1波形
    if(info->active_polarity){
     OC_INIT.TIM_OCPolarity=TIM_OCPolarity_High;
    }
    else{
        OC_INIT.TIM_OCPolarity=TIM_OCPolarity_Low; 
    }
    OC_INIT.TIM_OutputState=ENABLE;
    //通道设置
    pwm_oc_set(info,&OC_INIT);
    TIM_ARRPreloadConfig(info->tim,ENABLE);
    TIM_Cmd(info->tim,ENABLE);
    if(info->tim == TIM1 || info->tim == TIM8) {
        TIM_CtrlPWMOutputs(info->tim, ENABLE); 
    }
    return 1;
    
}
void PWM_Create(PWM_Info *pwm,TIM_TypeDef *tim,uint16_t channel,uint32_t frequency_pwm,uint32_t resoulution,uint8_t active_polarity){
    pwm->active_polarity=active_polarity;
    pwm->channel=channel;
    pwm->frequency_pwm=frequency_pwm;
    pwm->resolution=resoulution;
    pwm->tim=tim;
}
void PWM_SetDuty(PWM_Info *info,uint16_t duty){
    info->now_duty=duty;
    switch (info->channel)
    {
    case 1:
        TIM_SetCompare1(info->tim,duty);
        break;
    case 2:
        TIM_SetCompare2(info->tim,duty);
        break;
    case 3:
        TIM_SetCompare3(info->tim,duty);
        break;
    case 4:
        TIM_SetCompare4(info->tim,duty);
        break;
    default:
        break;
    }
}