// NEXUSWAVE-HMI-LOCAL screen simulator - the LVGL 9 configuration of the host build. Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
// Same colour depth as the firmware (sdkconfig.defaults: 16 bits); everything else is the default of LVGL.
#if 1
#ifndef LV_CONF_H
#define LV_CONF_H
#define LV_COLOR_DEPTH 16
#define LV_USE_STDLIB_MALLOC LV_STDLIB_BUILTIN
#define LV_USE_STDLIB_STRING LV_STDLIB_BUILTIN
#define LV_USE_STDLIB_SPRINTF LV_STDLIB_BUILTIN
#define LV_MEM_SIZE (32U * 1024U * 1024U)
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_24 1
#define LV_FONT_MONTSERRAT_48 1
#define LV_USE_LODEPNG 1
#define LV_USE_LOG 0
#define LV_USE_OS LV_OS_NONE
#endif
#endif
