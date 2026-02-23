// ui_sources.c — compile all SquareLine sources from subfolders in one TU
#warning "Compiling ui_sources.c"
// --- Components (every .c you have in components/) ---
#include "components/ui_comp.c"
#include "components/ui_comp_hook.c"
#include "components/ui_comp_batterygroup.c"
#include "components/ui_comp_buttondown.c"
#include "components/ui_comp_buttonround.c"
#include "components/ui_comp_buttontop.c"
#include "components/ui_comp_dailymissiongroup.c"
#include "components/ui_comp_dategroup.c"
#include "components/ui_comp_forecastgroup.c"
#include "components/ui_comp_pulsegroup.c"
#include "components/ui_comp_stepgroup.c"
#include "components/ui_comp_titlegroup.c"
#include "components/ui_comp_todayweathergroup.c"
#include "components/ui_comp_weathergroup1.c"

// --- Screens ---
#include "screens/ui_Home.c"
#include "screens/ui_Charging_State.c"
#include "screens/ui_Alarm.c"
#include "screens/ui_Alarm2.c"     // if your second alarm file is named ui_Alarm2.c

// --- Images (all the .c files under images/) ---
/*#include "images/ui_img_bg1_png.c"
#include "images/ui_img_flash_png.c"
#include "images/ui_img_1740983001.c"
#include "images/ui_img_chargingbig_png.c"
#include "images/ui_img_btn_bg_1_png.c"
#include "images/ui_img_btn_bg_3_png.c"
#include "images/ui_img_call1_png.c" */

// --- Fonts (all the .c files under fonts/) ---
