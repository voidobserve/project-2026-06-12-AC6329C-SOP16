
#include "system/includes.h"
#include "syscfg_id.h"
#include "save_flash.h" 
#include "user_include.h"

#define FLASH_CRC_DATA 0xC5

static volatile u16 time_count_down = 0; // 存放当前的倒计时
static volatile u8 flag_is_enable_count_down = 0;
static volatile u8 flag_is_enable_to_save = 0; // 标志位，是否使能了保存

volatile save_flash_t save_data;

#if SOUND_DEBUG_PRINT
/* 1 = VM 里读到了有效数据（长度对 + header 对）；0 = 走的是出厂默认值。
   给 [SND] 每秒打印用：这样即使抓不到开机那几行 [VM]/[BOOT]，也能判断状态来源。 */
u8 vm_data_valid = 0;
#endif

/*******************************************************************************************************
**函数名：上电读取FLASH里保存的指令数据
**输  出：
**输  入：读取 CFG_USER_COMMAND_BUF_DATA 里保存的最后一条接收到的指令，
**描  述：读取 CFG_USER_LED_LEDGTH_DATA 里保存的第一次上电标志，灯带长度，顺序是：：第1字节：第一次上电标志位，第2、3字节：灯带长度
**说  明：
**版  本：
**修改日期：
*******************************************************************************************************/
/*
    恢复参数时的兜底检查。

    VM 里可能是老固件写的，或曾被"只存 fc_save、没存 led_strip_white"的版本污染成全 0
    （见 docs/05 §4-19）。这些字段一旦是 0：
      - sensitivity = 0        → 声控判据恒不成立，有声也永不触发；
      - mode_index = 0         → 白光不跑任何档位；
      - speed/period_cnt = 0   → 动画周期算不出来。
    现象极难查，所以读回来先做一次范围检查。
*/
static void restore_param_guard(void)
{
    if ((0 == led_strip_white.sensitivity) || (led_strip_white.sensitivity > 100))
    {
        led_strip_white.sensitivity = 85;
    }
    if ((led_strip_white.mode_index < 1) || (led_strip_white.mode_index > 16))
    {
        led_strip_white.mode_index = 1;
    }
    if ((0 == led_strip_white.app_speed) || (led_strip_white.app_speed > 100))
    {
        led_strip_white.app_speed = 50;
    }
    if (0 == led_strip_white.speed)
    {
        led_strip_white.speed = (u16)((u32)330 * led_strip_white.app_speed / 100);
    }
    if (0 == led_strip_white.period)
    {
        led_strip_white.period = 2;
    }
    if (0 == led_strip_white.period_cnt)
    {
        led_strip_white.period_cnt = led_strip_white.period * 1000;
    }
    if ((0 == fc_effect.music.s) || (fc_effect.music.s > 100))
    {
        fc_effect.music.s = 85;
    }
    if (fc_effect.music.m > 3)
    {
        fc_effect.music.m = 0;
    }
    if (fc_effect.Now_state > COLORFUL_LIGHTS_STATIC)
    {
        fc_effect.Now_state = IS_STATIC;
    }
}

void read_flash_device_status_init(void)
{
    int ret = 0;
    // local_irq_disable(); // 禁用中断
    ret = syscfg_read(CFG_USER_LED_LEDGTH_DATA, (u8 *)(&save_data), sizeof(save_flash_t));
    // local_irq_enable(); // 使能中断
    if (ret != sizeof(save_flash_t))
    {
        // 如果读取到的数据个数不一致
        // printf("read save info error \n");
        memset((u8 *)&save_data, 0, sizeof(save_flash_t));
    }

#if SOUND_DEBUG_PRINT
    /* read = 实际读到的字节数，need = 结构体应有字节数；不一致就是 memset 成全 0，
       header 也就不是 0xC5，会走"第一次上电"的默认值分支。 */
    printf("[VM] read=%d need=%u header=0x%02x\r\n",
           ret, (u16)sizeof(save_flash_t), save_data.header);
    vm_data_valid =
        ((ret == sizeof(save_flash_t)) && (save_data.header == FLASH_CRC_DATA)) ? 1 : 0;
#endif

    if (save_data.header != FLASH_CRC_DATA) // 第一次上电
    {
        save_data.header = FLASH_CRC_DATA;
        led_strip_rgb_schedule_init();
        led_strip_white_schedule_init();
        os_taskq_post("msg_task", 1, MSG_USER_SAVE_INFO);
    }
    else
    {
        memcpy(
            (u8 *)(&fc_effect),
            (u8 *)(&save_data.fc_save),
            sizeof(fc_effect_t));
        memcpy(
            (u8 *)(&led_strip_white),
            (u8 *)(&save_data.led_strip_white),
            sizeof(led_strip_white_t));

        restore_param_guard(); // 脏 VM / 老固件的兜底，见上
    }

    // 每次上电，默认打开幻彩灯和流星灯
    fc_effect.on_off_flag = DEVICE_ON;
    led_strip_white.is_dev_open = 1;
}

// 写入flash时间倒计时
// void save_data_time_count_down(void *p)
/**
 * @brief 写入flash倒计时
 *      10ms调用一次，不需要特别准确
 *
 *      如果 flag_is_enable_count_down == 1，表示使能倒计时
 *      如果 flag_is_enable_count_down == 0，表示未使能倒计时
 *
 *      计时结束，将 flag_is_enable_to_save 置一
 */
void save_user_data_time_count_down(void)
{
    if (0 == flag_is_enable_count_down)
    {
        return;
    }

    if (time_count_down > 0)
    {
        time_count_down--;
    }

    if (0 == time_count_down)
    {
        flag_is_enable_count_down = 0;
        flag_is_enable_to_save = 1;
    }
}

// 把用户数据写到区域3
void save_user_data_area3(void)
{
    int ret = 0;

    save_data.header = FLASH_CRC_DATA; // 表示数据有效

    memcpy((u8 *)(&save_data.fc_save), (u8 *)(&fc_effect), sizeof(fc_effect_t));
    memcpy((u8 *)(&save_data.led_strip_white), (u8 *)(&led_strip_white), sizeof(led_strip_white_t));
#if RF_433_LEARN_ENABLE
    save_data.rf_433_addr = rf_433_addr_get();
#endif

    os_time_dly(1); // 先让出cpu，处理其他任务，防止看门狗复位
    // local_irq_disable(); // 禁用中断
    ret = syscfg_write(CFG_USER_LED_LEDGTH_DATA, (u8 *)(&save_data), sizeof(save_flash_t));
    // local_irq_enable(); // 使能中断

    flag_is_enable_to_save = 0;

    printf("save info done \n");
}

void save_user_data_enable(void)
{
    flag_is_enable_count_down = 0;
    time_count_down = DELAY_SAVE_FLASH_TIMES / 10; // DELAY_SAVE_FLASH_TIMES / 10 ms计时，实现 DELAY_SAVE_FLASH_TIMES ms延时
    flag_is_enable_count_down = 1;
}

/**
 * @brief 保存用户数据
 *          需要放到主循环执行
 *
 * @return * void
 */
void save_user_data_handle(void)
{
    if (flag_is_enable_to_save)
    {
        flag_is_enable_to_save = 0;
        save_user_data_area3();
    }
}
