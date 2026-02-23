SET(SOURCES components/ui_comp_batterygroup.c
    components/ui_comp_buttondown.c
    components/ui_comp_buttonround.c
    components/ui_comp_buttontop.c
    components/ui_comp_dailymissiongroup.c
    components/ui_comp_dategroup.c
    components/ui_comp_forecastgroup.c
    components/ui_comp_pulsegroup.c
    components/ui_comp_stepgroup.c
    components/ui_comp_titlegroup.c
    components/ui_comp_todayweathergroup.c
    components/ui_comp_weathergroup1.c
    components/ui_comp.c
    screens/ui_Home.c
    screens/ui_Charging_State.c
    screens/ui_Alarm.c
    screens/ui_Alarm2.c
    ui.c
    components/ui_comp_hook.c
    ui_helpers.c
    ui_events.c
    images/ui_img_bg1_png.c
    images/ui_img_flash_png.c
    images/ui_img_1740983001.c
    images/ui_img_chargingbig_png.c
    images/ui_img_btn_bg_1_png.c
    images/ui_img_btn_bg_3_png.c
    images/ui_img_call1_png.c
    fonts/ui_font_H1.c
    fonts/ui_font_Number_big.c
    fonts/ui_font_Number_extra.c
    fonts/ui_font_Subtitle.c
    fonts/ui_font_Title.c)

add_library(ui ${SOURCES})
