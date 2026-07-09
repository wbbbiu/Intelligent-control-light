#include "adc_pwm_core.h"
void sample_state(Enviroment_Controller_t *enviroment){
    if(enviroment->error.all){
        enviroment->state=ERROR_STATE;
    }
    //当前时间-上一次时间>间隔
    //
    if(get_sys_tick()-enviroment->last_sample_time>=enviroment->sample_interval_ms){
        Sensor_Handle_t *sensors=enviroment->sensors;
    for(int i=0;i<enviroment->sensor_count;i++){
      if(sensors[i].trigger_mode==TRIGGER_SOFT){
        sensors[i].raw_value=adc_soft_read(&sensors[i].adc);
      }else{
        sensors[i].raw_value=adc_hard_read(&sensors[i].adc);
      }
      if(sensors[i].raw_value==ADC_ERR_VLAUE){
        enviroment->error.bits.module=MOD_ADC;
        enviroment->error.bits.errno=ADC_TIME_OUT;
    }
    }
    enviroment->last_sample_time=get_sys_tick();
    enviroment->state=TRIGGER_STATE;
    }
    
}
void trigger_state(Enviroment_Controller_t *enviroment){
    if(enviroment->error.all){
        enviroment->state=ERROR_STATE;
    }
    int ret=Controller_Calculate_Duty(enviroment);
    if(ret){
        enviroment->state=SAMPLE_STATE;
    }
}
//处理错误函数,x,y错误信息打印坐标
void erro_handler(Enviroment_Controller_t *enviroment,int x,int y){
     System_Error_t error=enviroment->error;
     print_str(x,y,Err_Str[error.bits.module][error.bits.errno]);
}
void loop_adc_pwm(Enviroment_Controller_t *enviroment,int x,int y){
      switch (enviroment->state)
      {
      case SAMPLE_STATE:
        sample_state(enviroment);
        break;
        case TRIGGER_STATE:
        trigger_state(enviroment);
        break;
        case ERROR_STATE:
          erro_handler(enviroment,x,y);
      default:
        break;
      }
}
Enviroment_Controller_State EC_get_state(Enviroment_Controller_t *enviroment){
    return enviroment->state;
}