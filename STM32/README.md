设计时采用从上至下的设计思路根据用户需求设计项目结构并分为五层
实现的时候采用从下至上逐步实现项目，划分模块解耦，封装，使得整体逻辑更清不互相依赖
struct Light_Device_t{
    color,//颜色这个地方可以直接使用一个enum规定好颜色和rgb数组
    brightness,//亮度
     uint32_t timer_shutdown_sec//设置定时关闭
    void *hw_context;
    void (*Init)(Light_Device_t *);//初始化
    void (*Set_Color)(Light_Device_t*,color_code); //设置颜色
    void (*Set_Brightness)(Light_Device_t*,uint8_t percentage); // 0-100% 设置亮度
    void (*Turn_Off)(Light_Device_t*);//开关
    void (*Mode_Switch)(Ligth_Device);//模式切换
   
};
struct ligth_hw_context{
    pwm,
    ligth,
    sensor,
    dma
}

- 1个开灯/语音,关灯状态切换

控制小灯开关
控制小灯亮度
控制小灯颜色
控制小灯模式
长按变动






