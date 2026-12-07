#include "led_strip_voice.h"
#include "asm/adc_api.h"
#include "led_strip_driver.h"

#include "../../../apps/user_app/ws2812-fx-lib/WS2812FX_C/WS2812FX.H"
#include "user_include.h"
#include "led_strip_white_schedule.h"

static volatile u8 flag_sound_triggered_in_colorful_lights = 0; // 标志位，七彩灯触发声控。0--未触发，1--触发
static volatile u8 flag_sound_triggered_in_meteor_lights = 0;   // 标志位，流星灯触发声控。0--未触发，1--触发

static volatile u8 flag_sound_triggered_in_motor = 0; // 标志位，电机声控模式下，触发声控，0--未触发，1--触发

static volatile u8 flag_sound_triggered_in_led_strip_white = 0; // 纯白色流星灯使用到的声控触发标志位
static volatile u8 flag_sound_triggered_in_led_strip_rgb = 0;   // RGB 幻彩灯使用到的声控触发标志位

u8 get_sound_triggered_by_led_strip_white(void)
{
    u8 ret = flag_sound_triggered_in_led_strip_white;
    flag_sound_triggered_in_led_strip_white = 0;
    return ret;
}

u8 get_sound_triggered_by_led_strip_rgb(void)
{
    u8 ret = flag_sound_triggered_in_led_strip_rgb;
    flag_sound_triggered_in_led_strip_rgb = 0;
    return ret;
}

// 获取七彩灯的声控结果
u8 get_sound_triggered_by_colorful_lights(void)
{
    u8 ret = flag_sound_triggered_in_colorful_lights;
    flag_sound_triggered_in_colorful_lights = 0;
    return ret;
}

// 获取流星灯的声控结果
u8 get_sound_triggered_by_meteor_lights(void)
{
    u8 ret = flag_sound_triggered_in_meteor_lights;
    flag_sound_triggered_in_meteor_lights = 0;
    return ret;
}

// 电机声控模式下，获取声控结果
// u8 get_sound_triggered_by_motor(void)
u8 sound_triggered_by_motor_get(void)
{
    // u8 ret = flag_sound_triggered_in_motor;
    // flag_sound_triggered_in_motor = 0;
    // return ret;

    return flag_sound_triggered_in_motor;
}

void sound_triggered_by_motor_clear(void)
{
    flag_sound_triggered_in_motor = 0;
}

/**
 * @brief 七彩灯声控模式下的灵敏度 增加
 *      由遥控器调节时调用
 *
 */
void colorful_lights_sound_sensitivity_add(void)
{
    if (IS_light_music != fc_effect.Now_state)
    {
        return;
    }

    const u8 step = 10;
    if (fc_effect.colorful_lights_sensitivity < 100 - step)
    {
        fc_effect.colorful_lights_sensitivity += step;
    }
    else
    {
        fc_effect.colorful_lights_sensitivity = 100;
    }

    printf("fc_effect.colorful_lights_sensitivity %u\n", (u16)fc_effect.colorful_lights_sensitivity);
}

/**
 * @brief 七彩灯声控模式下的灵敏度 减少
 *      由遥控器调节时调用
 *
 */
void colorful_lights_sound_sensitivity_sub(void)
{
    if (IS_light_music != fc_effect.Now_state)
    {
        return;
    }

    const u8 step = 10;
    if (fc_effect.colorful_lights_sensitivity > step)
    {
        fc_effect.colorful_lights_sensitivity -= step;
    }
    else
    {
        fc_effect.colorful_lights_sensitivity = 0;
    }

    printf("fc_effect.colorful_lights_sensitivity %u\n", (u16)fc_effect.colorful_lights_sensitivity);
}

/**
 * @brief 流星灯声控模式下的灵敏度 增加
 *       由遥控器调节时调用
 *
 */
void meteor_lights_sound_sensitivity_add(void)
{
    const u8 step = 10;
    if (fc_effect.meteor_lights_sensitivity < 100 - step)
    {
        fc_effect.meteor_lights_sensitivity += step;
    }
    else
    {
        fc_effect.meteor_lights_sensitivity = 100;
    }

    printf("fc_effect.meteor_lights_sensitivity %u\n", (u16)fc_effect.meteor_lights_sensitivity);
}

/**
 * @brief 流星灯声控模式下的灵敏度 减少
 *       由遥控器调节时调用
 *
 */
void meteor_lights_sound_sensitivity_sub(void)
{
    const u8 step = 10;
    if (fc_effect.meteor_lights_sensitivity > step)
    {
        fc_effect.meteor_lights_sensitivity -= step;
    }
    else
    {
        fc_effect.meteor_lights_sensitivity = 0;
    }

    printf("fc_effect.meteor_lights_sensitivity %u\n", (u16)fc_effect.meteor_lights_sensitivity);
}

void motor_sound_sensitivity_add(void)
{
    const u8 step = 10;
    if (fc_effect.base_ins.sensitivity < 100 - step)
    {
        fc_effect.base_ins.sensitivity += step;
    }
    else
    {
        fc_effect.base_ins.sensitivity = 100;
    }

#if USER_DEBUG_ENABLE
    printf("motor sensitivity %u\n", (u16)fc_effect.base_ins.sensitivity);
#endif
}

void motor_sound_sensitivity_sub(void)
{
    const u8 step = 10;
    if (fc_effect.base_ins.sensitivity > 0 + step)
    {
        fc_effect.base_ins.sensitivity -= step;
    }
    else
    {
        fc_effect.base_ins.sensitivity = 0;
    }

    printf("motor sensitivity %u\n", (u16)fc_effect.base_ins.sensitivity);
}

#if SOUND_DEBUG_PRINT
/*
    声控排查打印（临时）。只统计与打印，不参与任何判定。

    定时器（WS2812_circle_task / sound_handle）里**只累加**，不 printf——
    printf 可能阻塞几毫秒，不能放在 10ms 高优先级定时器里。
    真正的打印由 sound_debug_print_if_ready() 在 led_task 线程（main_while）里做。

    每秒一行：
      [SND] t=     上电后第几拍（每拍 10ms，t/100 = 秒；重启会归 1）
      adc/min/max  本秒最后一个采样值 / 本秒最小 / 本秒最大
      avg          本秒平均
      mean         判定用的长期均值 adc_sum/adc_sum_n（含本拍）
      need         本秒峰值 × 灵敏度（< mean 就永远触发不了）
      s/m/st       灵敏度 / 声控档位 / 当前状态（IS_light_music = 3）
      trg=rgb/wht  本秒 RGB / 白光触发次数
      early        本秒因 "adc >= 1000" 被丢掉（提前 return）的次数
      spike        本秒因 "adc > 3×均值" 被当作突变丢掉（第二个 return）的次数
      vm           1 = 上电时 VM 里读到了有效数据
*/
/* 采样被丢弃的原因 */
enum
{
    SAMPLE_KEPT = 0,
    SAMPLE_TOO_HIGH,   /* adc >= 1000 */
    SAMPLE_JUMPED,     /* adc > 3 × 均值 */
};

/* 由 save_flash.c 提供：1 = 上电时 VM 里读到了有效数据（否则走的是出厂默认值） */
extern u8 vm_data_valid;

/* 一秒窗口（100 拍）内的累计量 */
static u16 window_count = 0;
static u16 window_min = 0xFFFF;
static u16 window_max = 0;
static u32 window_sum = 0;
static u16 window_too_high = 0;
static u16 window_jumped = 0;
static u16 window_trigger_rgb = 0;
static u16 window_trigger_white = 0;
static u32 tick_count = 0;
static u32 long_term_mean = 0;

/* 窗口结束后的快照，交给线程打印 */
typedef struct
{
    u16 tick;
    u16 latest;
    u16 adc_min;
    u16 adc_max;
    u16 average;
    u16 mean;
    u16 sensitivity;
    u16 mode;
    u16 state;
    u16 trigger_rgb;
    u16 trigger_white;
    u16 too_high;
    u16 jumped;
} sound_report_t;

static volatile u8 report_ready = 0;
static sound_report_t sound_report;

static void sound_stats_add(u16 adc, u32 mean, u8 reason)
{
    tick_count++;
    if (adc < window_min)
    {
        window_min = adc;
    }
    if (adc > window_max)
    {
        window_max = adc;
    }
    window_sum += adc;
    window_count++;
    if (SAMPLE_TOO_HIGH == reason)
    {
        window_too_high++;
    }
    else if (SAMPLE_JUMPED == reason)
    {
        window_jumped++;
    }
    if (mean)
    {
        long_term_mean = mean;
    }

    if (window_count >= 100) // 100 * 10ms = 1s
    {
        sound_report.tick = (u16)tick_count;
        sound_report.latest = adc;
        sound_report.adc_min = window_min;
        sound_report.adc_max = window_max;
        sound_report.average = (u16)(window_sum / window_count);
        sound_report.mean = (u16)long_term_mean;
        sound_report.sensitivity = (u16)fc_effect.music.s;
        sound_report.mode = (u16)fc_effect.music.m;
        sound_report.state = (u16)fc_effect.Now_state;
        sound_report.trigger_rgb = window_trigger_rgb;
        sound_report.trigger_white = window_trigger_white;
        sound_report.too_high = window_too_high;
        sound_report.jumped = window_jumped;
        report_ready = 1;

        window_count = 0;
        window_min = 0xFFFF;
        window_max = 0;
        window_sum = 0;
        window_too_high = 0;
        window_jumped = 0;
        window_trigger_rgb = 0;
        window_trigger_white = 0;
    }
}

static void sound_stats_trigger(u8 is_rgb)
{
    if (is_rgb)
    {
        window_trigger_rgb++;
    }
    else
    {
        window_trigger_white++;
    }
}
#endif /* SOUND_DEBUG_PRINT */

/* 由 led_task（main_while）每 10ms 调一次；没有开 SOUND_DEBUG_PRINT 时是空函数 */
void sound_debug_print_if_ready(void)
{
#if SOUND_DEBUG_PRINT
    if (!report_ready)
    {
        return;
    }
    report_ready = 0;

    printf("[SND] t=%u adc=%u min=%u max=%u avg=%u mean=%u need=%u s=%u m=%u st=%d trg=%u/%u early=%u spike=%u vm=%u\n",
           sound_report.tick,
           sound_report.latest,
           sound_report.adc_min,
           sound_report.adc_max,
           sound_report.average,
           sound_report.mean,
           (u16)((u32)sound_report.adc_max * sound_report.sensitivity / 100),
           sound_report.sensitivity,
           sound_report.mode,
           (int)sound_report.state,
           sound_report.trigger_rgb,
           sound_report.trigger_white,
           sound_report.too_high,
           sound_report.jumped,
           (u16)vm_data_valid);
#endif
}

void sound_handle(void)
{
#if 1 // 移植其他项目的声控程序

#define SAMPLE_N 20
    static volatile u32 adc_sum = 0;
    static volatile u32 adc_sum_n = 0;
    static volatile u8 adc_v_n = 0;
    static volatile u8 adc_avrg_n = 0;
    static volatile u16 adc_v[SAMPLE_N] = {0};
    static volatile u32 adc_avrg[10] = {0}; // 记录5个平均值
    static volatile u32 adc_total[15] = {0};
    // u8 trg = 0;
    u8 trg_v = 0;
    volatile u16 adc = 0;
    u32 adc_all = 0;
    u32 adc_ttl = 0;

    // 记录adc值
    adc = check_mic_adc(); // 每次进入，采集一次ad值（即使不在声控模式，也会占用一些时间）

    // printf("adc == %u\n", adc);

    if (adc >= 1000)
    {
#if SOUND_DEBUG_PRINT
        sound_stats_add(adc, 0, SAMPLE_TOO_HIGH); // 早退也统计，才看得出"是不是每拍都被丢掉"
#endif
        return;
    }

    if (adc_sum_n < 2000)
    {
        // 从0开始，一直加到2000，每10ms加一，总共要20s
        adc_sum_n++;
    }

    if (adc_sum_n == 2000)
    {
        if (adc / (adc_sum / adc_sum_n) > 3)
        {
#if SOUND_DEBUG_PRINT
            sound_stats_add(adc, adc_sum / adc_sum_n, SAMPLE_JUMPED);
#endif
            return; // adc突变，大于平均值的3倍，丢弃该值
        }

        adc_sum = adc_sum - adc_sum / adc_sum_n;
    }

    adc_sum += adc; // 累加adc值

#if SOUND_DEBUG_PRINT
    sound_stats_add(adc, adc_sum / (adc_sum_n ? adc_sum_n : 1), SAMPLE_KEPT);
#endif

    adc_v_n %= SAMPLE_N;
    adc_v[adc_v_n] = adc;
    adc_v_n++;
    adc_all = 0;

    // 计算ad值总和
    for (u8 i = 0; i < SAMPLE_N; i++)
    {
        adc_all += adc_v[i];
    }

    // 获取ad值平均值
    adc_avrg_n %= 10;
    adc_avrg[adc_avrg_n] = adc_all / SAMPLE_N;
    adc_avrg_n++;
    adc_ttl = 0;

    // 在平均值的基础上，再求总和
    for (u8 i = 0; i < 10; i++)
    {
        adc_ttl += adc_avrg[i];
    }

    memmove((u8 *)adc_total, (u8 *)adc_total + 4, 14 * 4); // 将 src 指向的内存区域中的前 n 个字节复制到 dest 指向的内存区域（能够安全地处理内存重叠的情况）

    adc_total[14] = adc_ttl / 10; // 总数平均值
    // trg = 0;

    if (adc_sum_n != 0)
    {
        if (adc * fc_effect.music.s / 100 > adc_sum / adc_sum_n)
        {
            u32 adc_sum_avrg = adc_sum / adc_sum_n;

            /*
                白光：用自己的灵敏度（led_strip_white.sensitivity）判。
                注意不能再把它当成 RGB 的门槛——两路灵敏度各自独立，
                否则白光灵敏度一旦被写成 0，RGB 声控也跟着失效（docs/05 §4-19）。
            */
            if (DEVICE_ON == led_strip_white.is_dev_open &&
                (15 == led_strip_white.mode_index ||
                 16 == led_strip_white.mode_index) &&
                (adc * led_strip_white.sensitivity / 100 > adc_sum_avrg))
            {
                // 如果流星灯处于声控模式，会进入这里
                flag_sound_triggered_in_led_strip_white = 1;
                WS2812FX_triggered_by_led_strip_white();
#if SOUND_DEBUG_PRINT
                sound_stats_trigger(0);
#endif
            }

            // RGB：只认 music.s（外层已判过）
            if (DEVICE_ON == fc_effect.on_off_flag &&
                fc_effect.Now_state == IS_light_music)
            {
                // RGB 幻彩灯处于声控模式，会进入这里。
                // colorful_lights_sound_*（Auto Light 的四档）读"七彩灯"标志；
                // led_strip_rgb_anim_sound_control_*（旧的四档）读 led_strip_rgb 标志。
                // 两个都置位，日后切 RGB_SOUND_LEGACY_ENABLE 不用再动这里。
                flag_sound_triggered_in_colorful_lights = 1;
                flag_sound_triggered_in_led_strip_rgb = 1;
                WS2812FX_triggered_by_led_strip_rgb();
#if SOUND_DEBUG_PRINT
                sound_stats_trigger(1);
#endif
            }

            if (adc > adc_sum_avrg)
            {
#if RGB_SOUND_LEGACY_ENABLE
                if (fc_effect.Now_state == IS_light_music &&
                    fc_effect.music.m == 2)
                {
                    /*
                        处于声控模式，并且正在跑
                        led_strip_rgb_anim_sound_control_feq_rise 模式(动画)
                        —— 该动画已停用（RGB_SOUND_LEGACY_ENABLE = 0），
                        现在的 m=2 是"跳变"档（colorful_lights_sound_static_max_brightness），
                        它只需要触发标志，不需要幅度。
                    */
                    __led_strip_rgb_anim_sound_control_feq_rise_set__(
                        (adc - adc_sum_avrg) * 100 * fc_effect.music.s /
                        100 / adc_sum_avrg);
                }
#endif /* RGB_SOUND_LEGACY_ENABLE */
            }
        }
    }

#endif // 移植其他项目的声控程序
}
