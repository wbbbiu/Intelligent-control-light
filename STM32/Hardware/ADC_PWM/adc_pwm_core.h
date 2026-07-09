#ifndef ADC_PWM_CORE_H
#define ADC_PWM_CORE_H
#include "adc_pwm_module.h"
#include "use.h"
void sample_state(Enviroment_Controller_t *enviroment);
void trigger_state(Enviroment_Controller_t *enviroment);
void loop_adc_pwm(Enviroment_Controller_t *enviroment,int x,int y);
void erro_handler(Enviroment_Controller_t *enviroment,int x,int y);
Enviroment_Controller_State EC_get_state(Enviroment_Controller_t *enviroment);
#endif