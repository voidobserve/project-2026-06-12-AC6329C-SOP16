#ifndef __USER_CONFIG_H__ 
#define __USER_CONFIG_H__

#define USER_DEBUG_ENABLE 1

/*
    声控（IS_light_music / fc_effect.music.m）四档模式的实现选择：

    0 = 用 Auto Light 工程（2026-09-21）的四档（对外名称：渐变 / 呼吸 / 跳变 / 频闪）：
        0 渐变 colorful_lights_sound_gradual_max_brightness
        1 呼吸 colorful_lights_sound_breath_max_brightness
        2 跳变 colorful_lights_sound_static_max_brightness      ← 函数名沿用 static，实际是"有声换色"的跳变
        3 频闪 colorful_lights_sound_twinkle_max_brightness     ← 有声亮/无声灭，即频闪
        （实现在 ws2812fx_effect.c，本工程已自带，不用改）

    1 = 用本工程早期自研的四档（已不再维护，仅留作对照/回退）：
        0 星空 led_strip_rgb_anim_sound_control_star
        1 彩虹闪烁 led_strip_rgb_anim_sound_control_rainbow_flash
        2 频谱生长 led_strip_rgb_anim_sound_control_feq_rise
        3 彩虹滚动 led_strip_rgb_anim_sound_control_music_energy
        （连同 feq_rise 的 set 接口一起被 #if 屏蔽，见 led_strip_rgb_anim.c / .h）

    切换后必须确认 sound_handle() 里的触发标志对得上：
    置 0 时靠 flag_sound_triggered_in_colorful_lights（sound_handle 里已同时置位）。
*/
#define RGB_SOUND_LEGACY_ENABLE 0

#endif
