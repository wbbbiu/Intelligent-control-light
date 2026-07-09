#include "base_pwm.h"
#define PSC_MAX 65535
void Base_Pwm_Create(Base_Pwm_t *pwm,TIM_TypeDef *tim,uint16_t channel,uint32_t frequency,uint32_t resolution,uint8_t polarity){
    pwm->active_polarity=polarity;
    pwm->channel=channel;
    pwm->frequency=frequency;
    pwm->resolution=resolution;
    pwm->tim=tim;
}
static inline void pwm_oc_set(Base_Pwm_t *pwm,TIM_OCInitTypeDef *init){
     switch (pwm->channel)
     {
     case TIM_Channel_1:
       TIM_OC1Init(pwm->tim,init);
       TIM_OC1PreloadConfig(pwm->tim,TIM_OCPreload_Enable);
        break;
    case TIM_Channel_2:
       TIM_OC2Init(pwm->tim,init);
       TIM_OC2PreloadConfig(pwm->tim,TIM_OCPreload_Enable);
         break;
    case TIM_Channel_3:
       TIM_OC3Init(pwm->tim,init);
       TIM_OC3PreloadConfig(pwm->tim,TIM_OCPreload_Enable);
        break;
    case TIM_Channel_4:
       TIM_OC4Init(pwm->tim,init);
       TIM_OC4PreloadConfig(pwm->tim,TIM_OCPreload_Enable);
        break;
     default:
        break;
     }
}
System_Error_t  Base_Pwm_Init(Base_Pwm_t *pwm){
    uint32_t clock_source=84000000;
    TIM_Ret ret=TIM_Clock_Init(pwm->tim);

    System_Error_t err={.all=0};
    if(ret.id==6||ret.id==7){
        err.bits.module=MOD_PWM;
        err.bits.module=PWMERR_TIM_ERR;
        return err;
    }
    if(ret.aph==2){
        clock_source=168000000;
    }
    if(G_TIM_Usage_Bitmap&(1<<(ret.id-1))){
        err.bits.module=MOD_PWM;
        err.bits.errno=PWMERR_TIM_OCCUPY;
        return err;
    }else{
        G_TIM_Usage_Bitmap|=(1<<(ret.id-1));
    }
    if(pwm->resolution>=PSC_MAX){
        err.bits.module=MOD_PWM;
        err.bits.errno=PWMERR_RESOLUTION_LARGE;
        return err;
    }
    uint16_t psc=clock_source/(pwm->frequency*pwm->resolution)-1;
    if(psc>PSC_MAX){
        err.bits.module=MOD_PWM;
        err.bits.errno=PWMERR_FREQUENCY_LOW;
        return err;
    }
    TIM_TimeBaseInitTypeDef INIT;
    TIM_TimeBaseStructInit(&INIT);
    INIT.TIM_ClockDivision=TIM_CKD_DIV1;
    INIT.TIM_CounterMode=TIM_CounterMode_Up;
    INIT.TIM_Period=pwm->resolution-1;
    INIT.TIM_Prescaler=psc;
    TIM_TimeBaseInit(pwm->tim,&INIT);
    TIM_OCInitTypeDef OC_INIT;
    TIM_OCStructInit(&OC_INIT);
    OC_INIT.TIM_OCMode=TIM_OCMode_PWM1;
    if(pwm->active_polarity){
        OC_INIT.TIM_OCPolarity=TIM_OCPolarity_High;
    }else{
        OC_INIT.TIM_OCPolarity=TIM_OCPolarity_Low;
    }
    OC_INIT.TIM_OutputState=TIM_OutputState_Enable;
    OC_INIT.TIM_Pulse=pwm->resolution/2;
    pwm_oc_set(pwm,&OC_INIT);
    TIM_ARRPreloadConfig(pwm->tim,ENABLE);
    
    if(ret.id==1||ret.id==8){
        TIM_CtrlPWMOutputs(pwm->tim,ENABLE);
    }
    return err;

}
void Base_Pwm_SetDuty(Base_Pwm_t *pwm,uint32_t val){
      pwm->now_duty=val;
      switch (pwm->channel)
      {
      case TIM_Channel_1:
        TIM_SetCompare1(pwm->tim,val);
        break;
      case TIM_Channel_2:
        TIM_SetCompare2(pwm->tim,val);
        break;
      case TIM_Channel_3:
        TIM_SetCompare3(pwm->tim,val);
        break;
        case TIM_Channel_4:
        TIM_SetCompare4(pwm->tim,val);
        break;
      default:
        break;
      }
}
void Base_Pwm_Start(Base_Pwm_t *pwm)
{
    if (!pwm || !pwm->tim) return;
    TIM_SetCounter(pwm->tim, 0);
    switch(pwm->channel) {
        case TIM_Channel_1: TIM_SetCompare1(pwm->tim, pwm->now_duty); break;
        case TIM_Channel_2: TIM_SetCompare2(pwm->tim, pwm->now_duty); break;
        case TIM_Channel_3: TIM_SetCompare3(pwm->tim, pwm->now_duty); break;
        case TIM_Channel_4: TIM_SetCompare4(pwm->tim, pwm->now_duty); break;
    }
    TIM_Cmd(pwm->tim, ENABLE);
}

void Base_Pwm_Stop(Base_Pwm_t *pwm)
{
    if (!pwm || !pwm->tim) return;

    switch(pwm->channel) {
        case TIM_Channel_1: TIM_SetCompare1(pwm->tim, 0); break;
        case TIM_Channel_2: TIM_SetCompare2(pwm->tim, 0); break;
        case TIM_Channel_3: TIM_SetCompare3(pwm->tim, 0); break;
        case TIM_Channel_4: TIM_SetCompare4(pwm->tim, 0); break;
    }

    TIM_Cmd(pwm->tim, DISABLE);
}
/*
4表示一个数
客观性更强
转换更方便,位运算
位运算>+>->*>/>%
*/