/* lv_conf.h — LVGL v8.x config for SquareLine Studio export
 * Place next to your project (Arduino sketch/.ino) or in your include path.
 */
#ifndef LV_CONF_H
#define LV_CONF_H

/* Let LVGL include this file with: #include "lv_conf.h" */
#define LV_CONF_INCLUDE_SIMPLE 1

/*====================
   HAL SETTINGS
 *====================*/

/* Color settings */
#define LV_COLOR_DEPTH      16          
#define LV_COLOR_16_SWAP    0           

/* Display resolution (not strictly required, but helps some widgets) */
#define LV_HOR_RES_MAX      240         /* change to your panel width  */
#define LV_VER_RES_MAX      240         /* change to your panel height */

/* Default DPI (affects some layout calcs) */
#define LV_DPI_DEF          130

/*====================
   MEMORY SETTINGS
 *====================*/

/* Use LVGL’s internal heap */
#define LV_MEM_CUSTOM       0
/* Size of the LVGL heap (tune for your project) */
#define LV_MEM_SIZE         (96U * 1024U)

/*====================
   OS / TIMING
 *====================*/

/* We usually drive ticks with lv_tick_inc() in a hw timer/task.
   No custom tick function from LVGL side is needed. */
#define LV_TICK_CUSTOM      0

/*====================
   LOGGING
 *====================*/
#define LV_USE_LOG          1
#define LV_LOG_LEVEL        LV_LOG_LEVEL_WARN
#define LV_LOG_PRINTF       1

/*====================
   DRAW / GPU
 *====================*/
#define LV_USE_GPU          0           /* SW render only (safe default) */

/*====================
   STDLIB OPTS
 *====================*/
#define LV_SPRINTF_CUSTOM   0
#define LV_USE_PERF_MONITOR 0           /* Set 1 to show FPS/mem overlay */

/*====================
   TEXT / FONTS
 *====================*/
#define LV_TXT_ENC          LV_TXT_ENC_UTF8
#define LV_TXT_BREAK_CHARS  " ,.;:-_()[]{}<>/\\"
#define LV_TXT_LINE_BREAK_LONG_LEN  32

/* Built-in Montserrat fonts */
#define LV_FONT_MONTSERRAT_12   1
#define LV_FONT_MONTSERRAT_14   1
#define LV_FONT_MONTSERRAT_16   1
#define LV_FONT_MONTSERRAT_18   1     // <-- add
#define LV_FONT_MONTSERRAT_20   1
#define LV_FONT_MONTSERRAT_26   1     // <-- add
#define LV_FONT_DEFAULT         &lv_font_montserrat_16

/* Symbol font (for icons) */
#define LV_FONT_MONTSERRAT_10   0
#define LV_FONT_MONTSERRAT_18   1
#define LV_FONT_MONTSERRAT_24   0
#define LV_FONT_MONTSERRAT_30   0
#define LV_FONT_MONTSERRAT_36   0
#define LV_FONT_MONTSERRAT_48   1

/*====================
   IMAGE DECODERS
 *====================*/
#define LV_USE_IMG          1
#define LV_USE_PNG          1
#define LV_USE_BMP          1
#define LV_USE_JPG          1
#define LV_USE_GIF          0
#define LV_USE_SJPG         0

/*====================
   FILE SYSTEM (optional)
 *====================*/
#define LV_USE_FS_STDIO     0   /* Set to 1 if you use stdio files on desktop */
#define LV_USE_FS_POSIX     0
#define LV_USE_FS_FATFS     0

/*====================
   WIDGETS
 *====================*/
/* Enable core widgets SquareLine commonly uses */
#define LV_USE_ARC          1
#define LV_USE_BAR          1
#define LV_USE_BTN          1
#define LV_USE_LABEL        1
#define LV_USE_IMG_WIDGET   1
#define LV_USE_LINE         1
#define LV_USE_ROLLER       1
#define LV_USE_SLIDER       1
#define LV_USE_SWITCH       1
#define LV_USE_DROPDOWN     1
#define LV_USE_CANVAS       1
#define LV_USE_OBJ_REALIGN  1

/*====================
   THEMES
 *====================*/
#define LV_USE_THEME_DEFAULT        1
#define LV_THEME_DEFAULT_DARK       1      /* Start in dark mode */
#define LV_THEME_DEFAULT_GROW       1
#define LV_THEME_DEFAULT_TRANSITION_TIME 150

/*====================
   OTHERS
 *====================*/
#define LV_USE_ANIMATION    1
#define LV_USE_FLEX         1
#define LV_USE_GRID         1
#define LV_USE_MSGBOX       1
#define LV_USE_IMG_CACHE    1
#define LV_IMG_CACHE_DEF_SIZE 4

/* Debug asserts (disable for release) */
#define LV_USE_ASSERT_NULL          0
#define LV_USE_ASSERT_MALLOC        0
#define LV_USE_ASSERT_STYLE         0
#define LV_USE_ASSERT_MEM_INTEGRITY 0
#define LV_USE_ASSERT_OBJ           0

/* No tests in build */
#define LV_BUILD_TEST       0

#endif /* LV_CONF_H */
