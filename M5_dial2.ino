#include <M5Dial.h>
#include <WiFi.h>
#include "lv_conf.h"
#include <lvgl.h>
#include <esp_heap_caps.h>
#include "ui.h" // SquareLine export

extern "C" bool boost_mode;

// --- Home screen ---
#define ui_LabelIP ui_DateLabel
#define ui_LabelDateTime ui_TimeLabel
#define ui_Arc1 ui_BatteryPercentageArc
#define ui_LabelBatt ui_BatteryPercentageLabel
#define ui_LabelCharge ui_ChargingStateLabel
#define ui_ChargingState ui_Charging_State

// --- ChargingState screen ---
#define ui_BtnChargeMode ui_ChargingStateBtn
#define ui_Arc2 ui_BatteryPercentageArc1
#define ui_LabelBatt2 ui_BatteryPercentageLabel2
#define ui_ChargingLabel ui_ChargingStateLabel1

// --- Alarm screen ---
#define ui_StatusLed ui_ACInputVoltIndicator
#define ui_RectifierFail ui_RectifierFailIndicator
#define ui_ChargerFail ui_ChargerFailIndicator
#define ui_DCOverVoltage ui_DCOverVoltageIndicator
#define ui_DCUnderVoltage ui_DCUnderVoltageIndicator
#define ui_Arc3 ui_BatteryPercentageArc2
#define ui_LabelBatt3 ui_BatteryPercentageLabel4

// --- Alarm2 screen ---
#define ui_Arc4 ui_BatteryPercentageArc3
#define ui_LabelBatt4 ui_BatteryPercentageLabel6
#define ui_BatteryDischarge ui_BatteryDischargeIndicator
#define ui_UPSTempHigh ui_UPSTempHighIndicator
#define ui_BatteryTempHigh ui_BatteryTempHighIndicator
#define ui_BatteryOpen ui_BatteryOpenIndicator
#define ui_LoadMCBTrip ui_LoadMCBTripIndicator

#define LCD_H_RES 240
#define LCD_V_RES 240

static int  g_prevPaintedIdx = -1;  // last index painted red, -1 = none
static bool g_prevPhaseRed   = false;

// -------- Alarm indicator helpers --------
static inline void set_indicator(lv_obj_t* obj, bool available) {
    if (!obj) return;
    lv_color_t col = available
        ? lv_palette_main(LV_PALETTE_GREEN)
        : lv_palette_main(LV_PALETTE_RED);

    // Write to MAIN
    lv_obj_set_style_bg_color(obj, col, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_MAIN);

    // Also write to INDICATOR (covers widgets that render on this part)
    lv_obj_set_style_bg_color(obj, col, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_INDICATOR);

    // If the widget is an image, recolor path (harmless otherwise)
    lv_obj_set_style_img_recolor(obj, col, LV_PART_MAIN);
    lv_obj_set_style_img_recolor_opa(obj, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_img_recolor(obj, col, LV_PART_INDICATOR);
    lv_obj_set_style_img_recolor_opa(obj, LV_OPA_COVER, LV_PART_INDICATOR);
}

// ✅ file-scope declarations (no pointers captured yet)
static lv_obj_t* kAlarmIndicators[10];
static int       kAlarmCount = 0;


// Timing (ms)
static const uint32_t kDisableMs = 10 * 1000;   // 10s disabled
static const uint32_t kMinuteMs  = 60 * 1000;   // 60s per minute

// Sound
static const uint16_t kBeepHz    = 3200;  // pick a tone you like
static const uint16_t kBeepMs    = 500;   // beep length

// State for the minute-based rotation
static uint32_t  g_minuteStartMs = 0;     // start of current 60s window
static int       g_alarmIndex     = 0;    // which alarm (round-robin)
static bool      g_beep1_done     = false;
static bool      g_beep2_done     = false;
static bool      g_mute_this_cycle= false; // set true by BtnA to stop current beeps

static void attention_beep() { M5Dial.Speaker.tone(3200, 220); }



static void update_minute_alarm_rotation() {
    uint32_t now = millis();
    if (kAlarmCount <= 0) return;

    // Init on first call
    if (g_minuteStartMs == 0) {
        g_minuteStartMs = now;
        for (int i = 0; i < kAlarmCount; ++i) set_indicator(kAlarmIndicators[i], true); // all green
        g_prevPaintedIdx = -1;
        g_prevPhaseRed   = false;
        g_beep1_done = g_beep2_done = false;
        g_mute_this_cycle = false;
    }

    // Advance minute window (handles drift/pauses too)
    if ((now - g_minuteStartMs) >= kMinuteMs) {
        uint32_t steps = (now - g_minuteStartMs) / kMinuteMs;
        g_minuteStartMs += steps * kMinuteMs;
        g_alarmIndex = (g_alarmIndex + steps) % kAlarmCount;
        g_beep1_done = g_beep2_done = false;
        g_mute_this_cycle = false;

        // clear any previous red
        if (g_prevPaintedIdx >= 0) {
            set_indicator(kAlarmIndicators[g_prevPaintedIdx], true);
            g_prevPaintedIdx = -1;
            g_prevPhaseRed   = false;
        }
    }

    uint32_t elapsed = now - g_minuteStartMs;
    bool disabled_phase = (elapsed < kDisableMs); // first 10s of each minute

    // Edge-triggered painting: only touch LEDs when state/index changes
    int desiredIdx = disabled_phase ? g_alarmIndex : -1;
    if (disabled_phase != g_prevPhaseRed || desiredIdx != g_prevPaintedIdx) {
        if (g_prevPaintedIdx >= 0) set_indicator(kAlarmIndicators[g_prevPaintedIdx], true); // restore green
        if (disabled_phase)        set_indicator(kAlarmIndicators[g_alarmIndex], false);    // paint red

        g_prevPaintedIdx = desiredIdx;
        g_prevPhaseRed   = disabled_phase;
    }

    // Beep twice during the 10s window (0s and ~5s), unless muted
    if (disabled_phase && !g_mute_this_cycle) {
        if (!g_beep1_done) { attention_beep(); g_beep1_done = true; }
        if (elapsed >= 5000 && !g_beep2_done) { attention_beep(); g_beep2_done = true; }
    }

    // Btn A mutes current 10s window
    if (M5Dial.BtnA.wasPressed()) {
        g_mute_this_cycle = true;
        M5Dial.Speaker.stop();
    }
}



/******** Wi-Fi ********/
const char *WIFI_SSID = "15-06-TIME";
const char *WIFI_PASS = "nasimakcik69";

/******** App state ********/
enum ChargeUIMode { FLOAT_MODE = 0, BOOST_MODE = 1 };
static ChargeUIMode chargeMode = FLOAT_MODE;

/******** LVGL buffers/drivers ********/
static lv_disp_draw_buf_t draw_buf;
static lv_disp_drv_t disp_drv;
static lv_indev_drv_t indev_drv;
static lv_color_t *buf1 = nullptr;
static lv_color_t *buf2 = nullptr;

/******** Rotary Encoder Screen Navigation ********/
// An array to hold all screen objects.
// IMPORTANT: We declare the array here, but we will populate it in setup()
// AFTER ui_init() has created the screen objects.
static lv_obj_t *screens[4];
static const int NUM_SCREENS = 4;
static int currentScreenIndex = 0;


/* ----------- Helpers you asked for ----------- */
/* Simulated digital input for the LED. Replace with your real source. */
static inline uint8_t read_status_bit()
{
    // e.g. read GPIO / Modbus / CAN / etc.
    // return 0 or 1; here we just mirror charging state for demo
    return M5.Power.isCharging() ? 1 : 0;
}

/* ---------- LVGL display flush ---------- */
static void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p)
{
    uint32_t w = (area->x2 - area->x1 + 1);
    uint32_t h = (area->y2 - area->y1 + 1);
    auto *tft = &M5Dial.Display;

    tft->startWrite();
    tft->setAddrWindow(area->x1, area->y1, w, h);
    tft->pushPixels((uint16_t *)&color_p->full, w * h);
    tft->endWrite();

    lv_disp_flush_ready(disp);
}

/* ---------- LVGL touch read ---------- */
static void my_touch_read(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    (void)drv;
    // M5Dial.update() is called in the main loop, so we don't need it here.
    if (M5.Touch.getCount() > 0)
    {
        auto t = M5.Touch.getDetail();
        data->state = LV_INDEV_STATE_PRESSED;
        data->point.x = t.x;
        data->point.y = t.y;
    }
    else
    {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

/* ---------- Buffers ---------- */
static void init_lvgl_buffer()
{
    const int BUF_LINES = 16;
    const size_t buf_pixels = LCD_H_RES * BUF_LINES;

    buf1 = (lv_color_t *)heap_caps_malloc(buf_pixels * sizeof(lv_color_t),
                                          MALLOC_CAP_DMA | MALLOC_CAP_8BIT);
    buf2 = (lv_color_t *)heap_caps_malloc(buf_pixels * sizeof(lv_color_t),
                                          MALLOC_CAP_DMA | MALLOC_CAP_8BIT);

    if (!buf1)
        buf1 = (lv_color_t *)heap_caps_malloc(buf_pixels * sizeof(lv_color_t),
                                              MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!buf2)
        buf2 = (lv_color_t *)heap_caps_malloc(buf_pixels * sizeof(lv_color_t),
                                              MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

    lv_disp_draw_buf_init(&draw_buf, buf1, buf2, buf_pixels);
}

/* ---------- Wi-Fi + IP label ---------- */
static void wifi_connect_and_show_ip()
{
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);

    uint32_t start = millis();
    if (ui_LabelIP)
        lv_label_set_text(ui_LabelIP, "Connecting...");

    while (WiFi.status() != WL_CONNECTED && millis() - start < 20000)
    {
        delay(200);
    }
    if (WiFi.status() == WL_CONNECTED)
    {
        String ip = WiFi.localIP().toString();
        if (ui_LabelIP)
            lv_label_set_text(ui_LabelIP, ip.c_str());
    }
    else
    {
        if (ui_LabelIP)
            lv_label_set_text(ui_LabelIP, "WiFi FAIL");
    }
}

/* ---------- NTP time (UTC+8 default) ---------- */
static bool time_inited = false;
static void time_sync_once()
{
    if (time_inited)
        return;
    if (WiFi.status() != WL_CONNECTED)
        return;
    configTime(8 * 3600, 0, "pool.ntp.org", "time.google.com");
    time_inited = true;
}

static void update_datetime_label()
{
    if (!ui_LabelDateTime)
        return;
    time_t now = time(nullptr);
    if (now < 1700000000)
    { // not synced yet
        lv_label_set_text(ui_LabelDateTime, "--:--:--");
        return;
    }
    struct tm t;
    localtime_r(&now, &t);
    static char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &t);
    lv_label_set_text(ui_LabelDateTime, buf);
}

/* ---------- Battery helpers ---------- */
static void batt_arc_init_range()
{
    if (ui_Arc1)
        lv_arc_set_range(ui_Arc1, 0, 100);
    // You might want to initialize other arcs here as well if they need it
    if (ui_Arc2) lv_arc_set_range(ui_Arc2, 0, 100);
    if (ui_Arc3) lv_arc_set_range(ui_Arc3, 0, 100);
    if (ui_Arc4) lv_arc_set_range(ui_Arc4, 0, 100);
}
static int read_battery_percent()
{
    int pct = M5.Power.getBatteryLevel();
    if (pct >= 0 && pct <= 100)
        return pct;

    float v = M5.Power.getBatteryVoltage();
    v = constrain(v, 3.40f, 4.20f);
    return (int)((v - 3.40f) * (100.0f / 0.80f));
}
static void style_arc_by_level(lv_obj_t* arc, int pct)
{
    if (!arc) return;
    lv_color_t col =
        (pct >= 60) ? lv_color_hex(0x12C943) : (pct >= 25) ? lv_color_hex(0xF5A623) : lv_color_hex(0xD0021B);
    lv_obj_set_style_arc_color(arc, col, LV_PART_INDICATOR);
}
static void set_arc_value_animated(lv_obj_t *arc, int to, uint32_t dur_ms = 250)
{
    if (!arc)
        return;
    int from = lv_arc_get_value(arc);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, arc);
    lv_anim_set_values(&a, from, to);
    lv_anim_set_time(&a, dur_ms);
    lv_anim_set_exec_cb(&a, [](void *obj, int32_t v) { lv_arc_set_value((lv_obj_t *)obj, (int)v); });
    lv_anim_start(&a);
}

/* ---------- LED indicator (green=1, red=0) ---------- */
static void UI_SetLed(uint8_t state)
{
    if (!ui_StatusLed)
        return;
    lv_color_t c = (state == 1) ? lv_palette_main(LV_PALETTE_GREEN) : lv_palette_main(LV_PALETTE_RED);
    lv_obj_set_style_bg_color(ui_StatusLed, c, LV_PART_MAIN);
}

/* ---------- Charge label + button toggle ---------- */
static void update_charge_label() {
    if (!ui_LabelCharge) return;
    const char *modeTxt = boost_mode ? "BOOST" : "FLOAT";
    bool chg = M5.Power.isCharging();
    lv_label_set_text_fmt(ui_LabelCharge, chg ? "CHG | %s" : "IDLE | %s", modeTxt);
}

static void apply_charge_mode()
{
    // Hook your real charge-mode control here if needed
    update_charge_label();
}
/* Button event: toggle Boost/Float + update button’s inner label text */
static void on_btn_charge_clicked(lv_event_t *e)
{
    (void)e;
    chargeMode = (chargeMode == FLOAT_MODE) ? BOOST_MODE : FLOAT_MODE;

    // If your SquareLine button has an inner label item:
    if (ui_BtnChargeMode)
    {
        // Assumes first child is the label; or keep your own ui_Label if you have one
        lv_obj_t *lbl = lv_obj_get_child(ui_BtnChargeMode, 0);
        if (lbl)
            lv_label_set_text(lbl, (chargeMode == BOOST_MODE) ? "Boost" : "Float");
    }
    apply_charge_mode();
}

/* ---------- Periodic UI refresh ---------- */
static void ui_timer_cb(lv_timer_t *)
{
    // battery arc + % label
    int pct = read_battery_percent();
    
    // Update all battery indicators on all screens
    //set_arc_value_animated(ui_Arc1, pct, 180); style_arc_by_level(ui_Arc1, pct);
    //set_arc_value_animated(ui_Arc2, pct, 180);
    //set_arc_value_animated(ui_Arc3, pct, 180);
    //set_arc_value_animated(ui_Arc4, pct, 180);
    
    //if (ui_LabelBatt)  lv_label_set_text_fmt(ui_LabelBatt, "%d%%", pct);
    //if (ui_LabelBatt2) lv_label_set_text_fmt(ui_LabelBatt2, "%d%%", pct);
    //if (ui_LabelBatt3) lv_label_set_text_fmt(ui_LabelBatt3, "%d%%", pct);
    //if (ui_LabelBatt4) lv_label_set_text_fmt(ui_LabelBatt4, "%d%%", pct);

    // Wi-Fi time
    time_sync_once();
    update_datetime_label();

    // charge label (CHG/IDLE | FLOAT/BOOST)
    update_charge_label();
}


/* ---------- [REVISED] Rotary Encoder Screen Navigation (Per-Click) ---------- */
static void check_encoder()
{
    // A static variable to remember the encoder's position from the last check.
    static int lastEncoderValue = 0;
    
    // Read the current absolute position of the encoder.
    int encoderValue = M5Dial.Encoder.read();

    // A single physical "click" on the M5 Dial encoder typically changes the value by 4.
    const int CLICK_STEP = 4;

    // Process all clockwise "clicks" that have occurred since the last check.
    // This loop ensures that fast turns are handled correctly, one click at a time.
    while (encoderValue - lastEncoderValue >= CLICK_STEP)
    {
        // Move to the next screen index
        currentScreenIndex++;
        if (currentScreenIndex >= NUM_SCREENS)
        {
            currentScreenIndex = 0; // Wrap around to the first screen
        }

        // Load the new screen with a left-moving animation
        lv_scr_load_anim(screens[currentScreenIndex], LV_SCR_LOAD_ANIM_MOVE_LEFT, 300, 0, false);
        
        // Increment our last known position by one click step.
        lastEncoderValue += CLICK_STEP;
    }

    // Process all counter-clockwise "clicks" that have occurred since the last check.
    while (encoderValue - lastEncoderValue <= -CLICK_STEP)
    {
        // Move to the previous screen index
        currentScreenIndex--;
        if (currentScreenIndex < 0)
        {
            currentScreenIndex = NUM_SCREENS - 1; // Wrap around to the last screen
        }

        // Load the new screen with a right-moving animation
        lv_scr_load_anim(screens[currentScreenIndex], LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 0, false);
        
        // Decrement our last known position by one click step.
        lastEncoderValue -= CLICK_STEP;
    }
}


// One value animates 0→100→0; we mirror it to all arcs & labels
// One value animates 0→100→0; we mirror it to all arcs & labels.
// We only recolor when the "bucket" changes (0..24, 25..59, 60..100).
static int16_t g_arcDemoVal = 0;
static uint8_t g_arcColorBucket = 255; // invalid to force first set

static inline uint8_t bucket_from_val(int v) {
    return (v >= 60) ? 2 : (v >= 25) ? 1 : 0;
}
static inline lv_color_t color_for_bucket(uint8_t b) {
    switch (b) {
        case 2: return lv_color_hex(0x12C943); // green
        case 1: return lv_color_hex(0xF5A623); // amber
        default: return lv_color_hex(0xD0021B); // red
    }
}

static void arc_demo_start_sync(uint32_t full_period_ms = 4000) {
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, &g_arcDemoVal);
    lv_anim_set_values(&a, 0, 100);
    lv_anim_set_time(&a, full_period_ms / 2);          // up
    lv_anim_set_playback_time(&a, full_period_ms / 2); // down
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_exec_cb(&a, [](void * /*var*/, int32_t v) {
        g_arcDemoVal = (int16_t)v;

        // set values (cheap)
        if (ui_Arc1) lv_arc_set_value(ui_Arc1, v);
        if (ui_Arc2) lv_arc_set_value(ui_Arc2, v);
        if (ui_Arc3) lv_arc_set_value(ui_Arc3, v);
        if (ui_Arc4) lv_arc_set_value(ui_Arc4, v);

        // labels
        if (ui_LabelBatt)  lv_label_set_text_fmt(ui_LabelBatt,  "%d%%", v);
        if (ui_LabelBatt2) lv_label_set_text_fmt(ui_LabelBatt2, "%d%%", v);
        if (ui_LabelBatt3) lv_label_set_text_fmt(ui_LabelBatt3, "%d%%", v);
        if (ui_LabelBatt4) lv_label_set_text_fmt(ui_LabelBatt4, "%d%%", v);

        // recolor only when bucket changes (expensive)
        uint8_t b = bucket_from_val(v);
        if (b != g_arcColorBucket) {
            g_arcColorBucket = b;
            lv_color_t col = color_for_bucket(b);
            // Arc color lives on INDICATOR
            if (ui_Arc1) lv_obj_set_style_arc_color(ui_Arc1, col, LV_PART_INDICATOR);
            if (ui_Arc2) lv_obj_set_style_arc_color(ui_Arc2, col, LV_PART_INDICATOR);
            if (ui_Arc3) lv_obj_set_style_arc_color(ui_Arc3, col, LV_PART_INDICATOR);
            if (ui_Arc4) lv_obj_set_style_arc_color(ui_Arc4, col, LV_PART_INDICATOR);
        }
    });
    lv_anim_start(&a);
}

/* ------------------ Setup ------------------ */
void setup()
{
    auto cfg = M5.config();
    M5Dial.begin(cfg, true, false);

    M5Dial.Display.setColorDepth(16);
    M5Dial.Display.setSwapBytes(true);
    M5Dial.Display.setRotation(0);
    M5Dial.Display.setBrightness(120);
    M5Dial.Display.fillScreen(TFT_BLACK);

    Serial.begin(115200);

    lv_init();
    init_lvgl_buffer();

    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = LCD_H_RES;
    disp_drv.ver_res = LCD_V_RES;
    disp_drv.flush_cb = my_disp_flush;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);

    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = my_touch_read;
    lv_indev_drv_register(&indev_drv);

    ui_init(); // build SquareLine UI
    M5Dial.Speaker.setVolume(200);
    // After ui_init() and after you set up screens[]
    kAlarmCount = 0;
    kAlarmIndicators[kAlarmCount++] = ui_StatusLed;
    kAlarmIndicators[kAlarmCount++] = ui_RectifierFail;
    kAlarmIndicators[kAlarmCount++] = ui_ChargerFail;
    kAlarmIndicators[kAlarmCount++] = ui_DCOverVoltage;
    kAlarmIndicators[kAlarmCount++] = ui_DCUnderVoltage;
    kAlarmIndicators[kAlarmCount++] = ui_BatteryDischarge;
    kAlarmIndicators[kAlarmCount++] = ui_UPSTempHigh;
    kAlarmIndicators[kAlarmCount++] = ui_BatteryTempHigh;
    kAlarmIndicators[kAlarmCount++] = ui_BatteryOpen;
    kAlarmIndicators[kAlarmCount++] = ui_LoadMCBTrip;


    if (ui_ChargingLabel) lv_label_set_text(ui_ChargingLabel, boost_mode ? "BOOST" : "FLOAT");
    // If the button has a label child, set it too:
    if (ui_BtnChargeMode) {
        // find first label child safely
        uint32_t n = lv_obj_get_child_cnt(ui_BtnChargeMode);
        for (uint32_t i = 0; i < n; ++i) {
            lv_obj_t *ch = lv_obj_get_child(ui_BtnChargeMode, i);
            if (lv_obj_check_type(ch, &lv_label_class)) {
                lv_label_set_text(ch, boost_mode ? "Boost" : "Float");
                break;
            }
        }
    }


    // --- [FIX] Populate the screens array AFTER ui_init() has created the objects ---
    screens[0] = ui_Home;
    screens[1] = ui_ChargingState;
    screens[2] = ui_Alarm;
    screens[3] = ui_Alarm2;

    lv_obj_t *scr = lv_scr_act(); // optional scaling if your UI was larger
    lv_obj_set_style_transform_zoom(scr, 256, 0); // 256 = 100%

    // Button event for Boost/Float toggle


    batt_arc_init_range();

    arc_demo_start_sync(4000);  // all arcs move together in sync

    apply_charge_mode();

    wifi_connect_and_show_ip();

    // Single timer to refresh everything once per second
    lv_timer_create(ui_timer_cb, 1000, nullptr);
}

/* ------------------ Loop ------------------ */
void loop()
{
    static uint32_t last = millis();

    // Advance LVGL tick
    uint32_t now = millis();
    lv_tick_inc(now - last);
    last = now;

    // Update M5Dial (encoder/button/touch)
    M5Dial.update();

    update_minute_alarm_rotation();

    check_encoder(); // your rotary-driven page switch
    lv_timer_handler(); // let LVGL run tasks/animations
    delay(5);
}

