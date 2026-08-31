#include "config_menu.h"
#include "CH58x_common.h"
#include "CH58x_sys.h"
#include "CH58xBLE_LIB.h"
#if HW_KEY_COUNT == 4
#include "auxbtn.h"
#endif
#include "button.h"
#include "config.h"
#include "util/write.h"
#include "leddrv.h"

extern volatile uint16_t fb[LED_COLS];

static void (*return_to_main_menu)(void);
void return_to_config_menu(void);

static int config_menu_cursor=0;
#define CONFIG_MENU_ITEMS_COUNT 5
static const char *config_menu_labels[] = {
	"SECURITY",
	"BRIGHTNESS",
	"SCAN-FREQ.",
	"SPLASH",
	"BACK"
};
#define CONFIG_MENU_IDX_SECURITY  0
#define CONFIG_MENU_IDX_BRIGHTNESS 1
#define CONFIG_MENU_IDX_SCAN_FREQ 2
#define CONFIG_MENU_IDX_SPLASH 3
#define CONFIG_MENU_IDX_BACK 4

static void config_menu_select();
static void disp_security_submenu();
static void disp_brightness_submenu();
static void disp_scanfreq_submenu();
static void disp_splash_submenu();

static void disp_config_menu()
{
    memset(fb, 0, sizeof(fb));

    int page = config_menu_cursor / 2;
    int item0 = page * 2;
    int item1 = page * 2 + 1;

    // top item
    if (config_menu_cursor == item0)
        fb_putchar_small('>', 0, 0);
    fb_puts_small((char *)config_menu_labels[item0],
                  strlen(config_menu_labels[item0]), 4, 0);

    // bottom item
    if (item1 < CONFIG_MENU_ITEMS_COUNT) {
        if (config_menu_cursor == item1)
            fb_putchar_small('>', 0, 6);
        fb_puts_small((char *)config_menu_labels[item1],
                      strlen(config_menu_labels[item1]), 4, 6);
    }
}

void return_to_config_menu()
{
    config_menu(return_to_main_menu);
}

static void config_menu_up(){
	config_menu_cursor--;
    if (config_menu_cursor < 0) config_menu_cursor = CONFIG_MENU_ITEMS_COUNT - 1;
    disp_config_menu();
}

static void config_menu_down(){
	config_menu_cursor++;
	if(config_menu_cursor > CONFIG_MENU_ITEMS_COUNT - 1) config_menu_cursor = 0;
	disp_config_menu();
}

void config_menu(void (*return_to_menu)(void))
{
    config_menu_cursor = 0;
    return_to_main_menu = return_to_menu;

    btn_onOnePress(KEY1, config_menu_up);
    btn_onOnePress(KEY2, config_menu_down);
#if HW_KEY_COUNT == 4
    btn_onLongPress(KEY1, NULL);
    btn_onLongPress(KEY2, NULL);
    auxbtn_onOnePress(KEY3, config_menu_select);
    auxbtn_onOnePress(KEY4, return_to_main_menu);
#else
    btn_onLongPress(KEY1, config_menu_select);
    btn_onLongPress(KEY2, return_to_main_menu);
#endif
    disp_config_menu();
}

static int security_submenu_sel = 0;  // 0 = ENABLE, 1 = DISABLE 

static void disp_security_submenu()
{
    memset(fb, 0, sizeof(fb));
    if (security_submenu_sel == 0)
        fb_putchar_small('>', 0, 0);
    else
        fb_putchar_small('>', 0, 6);

    fb_puts_small("ENABLE", 6, 4, 0);
    fb_puts_small("DISABLE", 7, 4, 6);
}

static void security_submenu_nav()
{
    security_submenu_sel ^= 1;
    disp_security_submenu();
}

static void security_submenu_select()
{
    badge_cfg.ble_security = (security_submenu_sel == 0) ? 1 : 0;
    cfg_writeflash_def(&badge_cfg);
    return_to_config_menu();
}

static void disp_brightness_submenu()
{
    memset(fb, 0, sizeof(fb));
	char buf[13];
    sprintf(buf, "LEVEL:%d", badge_cfg.led_brightness+1);

    fb_puts_small(buf, 13, 2, 3);
	fb_putchar_small('+', 40, 0);
	fb_putchar_small('-', 40, 6);
}

static void brightness_submenu_inc()
{
	badge_cfg.led_brightness = (badge_cfg.led_brightness + 1) > 3 ? 3 : (badge_cfg.led_brightness + 1);
	disp_brightness_submenu();
}

static void brightness_submenu_dec()
{
	badge_cfg.led_brightness = (badge_cfg.led_brightness - 1) < 0 ? 0 : (badge_cfg.led_brightness - 1);
	disp_brightness_submenu();
}

static void brightness_submenu_confirm()
{
	cfg_writeflash_def(&badge_cfg);
	return_to_config_menu();
}

static void disp_scanfreq_submenu()
{
    memset(fb, 0, sizeof(fb));
	char buf[13];
    sprintf(buf, "FREQ.:%d", badge_cfg.led_scan_freq/100);

    fb_puts_small(buf, 13, 2, 3);
	fb_putchar_small('+', 40, 0);
	fb_putchar_small('-', 40, 6);
}

static void scanfreq_submenu_inc()
{
	badge_cfg.led_scan_freq = (badge_cfg.led_scan_freq + 100) > 6000 ? 6000 : (badge_cfg.led_scan_freq + 100);
	TMR0_TimerInit((FREQ_SYS / badge_cfg.led_scan_freq) / 2);
	disp_scanfreq_submenu();
}

static void scanfreq_submenu_dec()
{
	badge_cfg.led_scan_freq = (badge_cfg.led_scan_freq - 100) < 1000 ? 1000 : (badge_cfg.led_scan_freq - 100);
	TMR0_TimerInit((FREQ_SYS / badge_cfg.led_scan_freq) / 2);
	disp_scanfreq_submenu();
}

static void scanfreq_submenu_confirm()
{
	cfg_writeflash_def(&badge_cfg);
	return_to_config_menu();
}

static void disp_splash_submenu()
{
    memset(fb, 0, sizeof(fb));
	char buf[13];
    sprintf(buf, "%dms", badge_cfg.splash_speedT);

    fb_puts_small("DURATION:", 9, 2, 0);
    fb_puts_small(buf, strlen(buf), 2, 6);
	fb_putchar_small('+', 40, 0);
	fb_putchar_small('-', 40, 6);
}

static void splash_submenu_inc()
{
	badge_cfg.splash_speedT = (badge_cfg.splash_speedT + 5) > 1000 ? 1000 : (badge_cfg.splash_speedT + 5);
	disp_splash_submenu();
}

static void splash_submenu_dec()
{
	badge_cfg.splash_speedT = (badge_cfg.splash_speedT - 5) < 0 ? 0 : (badge_cfg.splash_speedT - 5);
	disp_splash_submenu();
}

static void splash_submenu_confirm()
{
	cfg_writeflash_def(&badge_cfg);
	return_to_config_menu();
}

static void enter_security_submenu()
{
    // cursor starts on current state
    security_submenu_sel = badge_cfg.ble_security ? 0 : 1;
    btn_onOnePress(KEY1, security_submenu_nav);   // navigate up/down
    btn_onOnePress(KEY2, security_submenu_nav);   // navigate up/down
#if HW_KEY_COUNT == 4
    auxbtn_onOnePress(KEY3, security_submenu_select);  // confirm
    auxbtn_onOnePress(KEY4, return_to_config_menu);           // cancel
#else
    btn_onLongPress(KEY1, security_submenu_select);    // confirm
    btn_onLongPress(KEY2, return_to_config_menu);              // cancel
#endif
    disp_security_submenu();
}

static void enter_brightness_submenu()
{
	// cursor starts on current brightness level
	btn_onOnePress(KEY1, brightness_submenu_inc);   // increase brightness
	btn_onOnePress(KEY2, brightness_submenu_dec);   // decrease brightness

	// All Buttons confirm brightness level and return to menu
#if HW_KEY_COUNT == 4
    auxbtn_onOnePress(KEY3, brightness_submenu_confirm);
    auxbtn_onOnePress(KEY4, brightness_submenu_confirm);
#else
    btn_onLongPress(KEY1, brightness_submenu_confirm);
    btn_onLongPress(KEY2, brightness_submenu_confirm);
#endif

	disp_brightness_submenu();
}

static void enter_scanfreq_submenu()
{
	// cursor starts on current scan frequency
	btn_onOnePress(KEY1, scanfreq_submenu_inc);   // increase scan frequency
	btn_onOnePress(KEY2, scanfreq_submenu_dec);   // decrease scan frequency


	// All Buttons confirm scan frequency and return to menu
#if HW_KEY_COUNT == 4
    auxbtn_onOnePress(KEY3, scanfreq_submenu_confirm);
    auxbtn_onOnePress(KEY4, scanfreq_submenu_confirm);
#else
    btn_onLongPress(KEY1, scanfreq_submenu_confirm);
    btn_onLongPress(KEY2, scanfreq_submenu_confirm);
#endif

	disp_scanfreq_submenu();
}

static void enter_splash_submenu()
{
	// cursor starts on current splash speed
	btn_onOnePress(KEY1, splash_submenu_inc);   // increase splash speed
	btn_onOnePress(KEY2, splash_submenu_dec);   // decrease splash speed

	// All Buttons confirm splash speed and return to menu
#if HW_KEY_COUNT == 4
    auxbtn_onOnePress(KEY3, splash_submenu_confirm);
    auxbtn_onOnePress(KEY4, splash_submenu_confirm);
#else
    btn_onLongPress(KEY1, splash_submenu_confirm);
    btn_onLongPress(KEY2, splash_submenu_confirm);
#endif

	disp_splash_submenu();
}

static void config_menu_select(){
    switch (config_menu_cursor) {
        case CONFIG_MENU_IDX_SECURITY:
            enter_security_submenu();
            break;
		case CONFIG_MENU_IDX_BRIGHTNESS:
            enter_brightness_submenu();
            break;
		case CONFIG_MENU_IDX_SCAN_FREQ:
			enter_scanfreq_submenu();
			break;
		case CONFIG_MENU_IDX_SPLASH:
			enter_splash_submenu();
			break;
        case CONFIG_MENU_IDX_BACK:
            return_to_main_menu();
            break;
    }
}