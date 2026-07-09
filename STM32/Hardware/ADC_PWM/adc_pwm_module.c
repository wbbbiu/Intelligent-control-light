#include"adc_pwm_module.h"
#define ADC_MAX_VALUE 4095
void Enivroment_Controller_Create(Enviroment_Controller_t *enivroment_controller,Sensor_Handle_t *sensors,uint8_t sensor_count,PWM_Info *pwm,uint32_t sample_interval_ms){
    enivroment_controller->current_duty=pwm->now_duty;
    enivroment_controller->pwm=pwm;
    enivroment_controller->sensor_count=sensor_count;
    enivroment_controller->sensors=sensors;
    enivroment_controller->proportion_base=0;
    enivroment_controller->last_sample_time=0;
    enivroment_controller->state=SAMPLE_STATE;
    enivroment_controller->error=pwm->error;
    for(int i=0;i<sensor_count;i++){
        enivroment_controller->proportion_base+=sensors[i].percentage;
        sensors[i].sample_interval_ms=sample_interval_ms;
    }
}
int Controller_Calculate_Duty(Enviroment_Controller_t *enviroment_controller){
    int val=0;
    Sensor_Handle_t *sensors=enviroment_controller->sensors;
    //查看是否到这个计算时间
    if(enviroment_controller->proportion_base==0){
        enviroment_controller->error.bits.module=MOD_ENV;
        enviroment_controller->error.bits.errno=DIV_ZERO;
    }
        //到达就计算
        for(int i=0;i<enviroment_controller->sensor_count;i++){
            if(sensors[i].polarity){
                //先扩大1000倍代表保留3位小数,将当前值*这个传感器的占比得到放大1000倍的在这个4096中对应的值
                  val+=sensors[i].raw_value*sensors[i].percentage*1000/enviroment_controller->proportion_base;
            }else{
                val+=(ADC_MAX_VALUE-sensors[i].raw_value)*sensors[i].percentage*1000/enviroment_controller->proportion_base;
            }
         }
         //除去4095,变成一个百分比然后再成这个分频率就是占空比
         val=((uint64_t)val*enviroment_controller->pwm->resolution)/(ADC_MAX_VALUE*1000);
         val=val>=0?val:0;
         PWM_SetDuty(enviroment_controller->pwm,val);
         enviroment_controller->last_sample_time=get_sys_tick();
         return 1;
}
