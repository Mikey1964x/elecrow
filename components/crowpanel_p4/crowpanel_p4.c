#include "crowpanel_p4.h"

#include "driver/ledc.h"
#include "esp_check.h"
#include "esp_lcd_ek79007.h"
#include "esp_lcd_mipi_dsi.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch_gt911.h"
#include "esp_ldo_regulator.h"
#include "esp_log.h"

static const char *TAG = "crowpanel";

#define BACKLIGHT_TIMER    LEDC_TIMER_0
#define BACKLIGHT_CHANNEL  LEDC_CHANNEL_0
#define BACKLIGHT_FREQ_HZ  30000
#define BACKLIGHT_DUTY_MAX ((1 << 11) - 1)
#define BACKLIGHT_DUTY_MIN 200 /* offset used by Elecrow's driver for the dimmest level */

#define DRAW_BUFFER_LINES  100

static i2c_master_bus_handle_t s_i2c_bus;

static esp_err_t power_init(void)
{
    static esp_ldo_channel_handle_t dsi_phy, io_rail;

    const esp_ldo_channel_config_t dsi_phy_cfg = { .chan_id = 3, .voltage_mv = 2500 };
    ESP_RETURN_ON_ERROR(esp_ldo_acquire_channel(&dsi_phy_cfg, &dsi_phy), TAG, "LDO3 (DSI PHY)");

    /* Elecrow's examples enable LDO4 at 3.3 V before using I2C and touch. */
    const esp_ldo_channel_config_t io_cfg = { .chan_id = 4, .voltage_mv = 3300 };
    return esp_ldo_acquire_channel(&io_cfg, &io_rail);
}

static esp_err_t backlight_init(void)
{
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_11_BIT,
        .timer_num = BACKLIGHT_TIMER,
        .freq_hz = BACKLIGHT_FREQ_HZ,
        .clk_cfg = LEDC_USE_PLL_DIV_CLK,
    };
    ESP_RETURN_ON_ERROR(ledc_timer_config(&timer), TAG, "backlight timer");

    const ledc_channel_config_t channel = {
        .gpio_num = CROWPANEL_PIN_LCD_BACKLIGHT,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = BACKLIGHT_CHANNEL,
        .timer_sel = BACKLIGHT_TIMER,
        .duty = 0,
    };
    return ledc_channel_config(&channel);
}

esp_err_t crowpanel_backlight_set(uint32_t percent)
{
    if (percent > 100) {
        percent = 100;
    }
    uint32_t duty = 0;
    if (percent > 0) {
        duty = BACKLIGHT_DUTY_MIN + percent * (BACKLIGHT_DUTY_MAX - BACKLIGHT_DUTY_MIN) / 100;
    }
    ESP_RETURN_ON_ERROR(ledc_set_duty(LEDC_LOW_SPEED_MODE, BACKLIGHT_CHANNEL, duty), TAG, "backlight duty");
    return ledc_update_duty(LEDC_LOW_SPEED_MODE, BACKLIGHT_CHANNEL);
}

static esp_err_t i2c_init(void)
{
    const i2c_master_bus_config_t cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = CROWPANEL_PIN_I2C_SDA,
        .scl_io_num = CROWPANEL_PIN_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    return i2c_new_master_bus(&cfg, &s_i2c_bus);
}

i2c_master_bus_handle_t crowpanel_i2c_bus(void)
{
    return s_i2c_bus;
}

static esp_err_t display_init(esp_lcd_panel_io_handle_t *io, esp_lcd_panel_handle_t *panel)
{
    const esp_lcd_dsi_bus_config_t bus_cfg = {
        .bus_id = 0,
        .num_data_lanes = 2,
        .lane_bit_rate_mbps = 900,
    };
    esp_lcd_dsi_bus_handle_t dsi_bus;
    ESP_RETURN_ON_ERROR(esp_lcd_new_dsi_bus(&bus_cfg, &dsi_bus), TAG, "DSI bus");

    const esp_lcd_dbi_io_config_t io_cfg = {
        .virtual_channel = 0,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_dbi(dsi_bus, &io_cfg, io), TAG, "DSI command IO");

    /* 51 MHz pixel clock with these porches gives roughly 56 Hz. */
    const esp_lcd_dpi_panel_config_t dpi_cfg = {
        .virtual_channel = 0,
        .dpi_clk_src = MIPI_DSI_DPI_CLK_SRC_DEFAULT,
        .dpi_clock_freq_mhz = 51,
        .in_color_format = LCD_COLOR_FMT_RGB565,
        .num_fbs = 1,
        .video_timing = {
            .h_size = CROWPANEL_LCD_H_RES,
            .v_size = CROWPANEL_LCD_V_RES,
            .hsync_back_porch = 160,
            .hsync_pulse_width = 70,
            .hsync_front_porch = 160,
            .vsync_back_porch = 23,
            .vsync_pulse_width = 10,
            .vsync_front_porch = 12,
        },
    };
    ek79007_vendor_config_t vendor_cfg = {
        .mipi_config = {
            .dsi_bus = dsi_bus,
            .dpi_config = &dpi_cfg,
        },
    };
    const esp_lcd_panel_dev_config_t panel_cfg = {
        .reset_gpio_num = GPIO_NUM_NC, /* reset by command, as in Elecrow's driver */
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
        .vendor_config = &vendor_cfg,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_ek79007(*io, &panel_cfg, panel), TAG, "EK79007");
    ESP_RETURN_ON_ERROR(esp_lcd_dpi_panel_enable_dma2d(*panel), TAG, "DMA2D");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(*panel), TAG, "panel reset");
    return esp_lcd_panel_init(*panel);
}

static esp_err_t touch_try_address(uint8_t address, esp_lcd_touch_handle_t *touch)
{
    esp_lcd_panel_io_i2c_config_t io_cfg = ESP_LCD_TOUCH_IO_I2C_GT911_CONFIG();
    io_cfg.dev_addr = address;
    io_cfg.scl_speed_hz = 400000;
    esp_lcd_panel_io_handle_t io;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i2c(s_i2c_bus, &io_cfg, &io), TAG, "touch IO");

    /* The driver uses this to select the address via INT during reset. */
    esp_lcd_touch_io_gt911_config_t gt911_cfg = { .dev_addr = address };
    const esp_lcd_touch_config_t cfg = {
        .x_max = CROWPANEL_LCD_H_RES,
        .y_max = CROWPANEL_LCD_V_RES,
        .rst_gpio_num = CROWPANEL_PIN_TOUCH_RST,
        .int_gpio_num = CROWPANEL_PIN_TOUCH_INT,
        .driver_data = &gt911_cfg,
    };
    esp_err_t err = esp_lcd_touch_new_i2c_gt911(io, &cfg, touch);
    if (err != ESP_OK) {
        esp_lcd_panel_io_del(io);
    }
    return err;
}

static esp_err_t touch_init(esp_lcd_touch_handle_t *touch)
{
    if (touch_try_address(ESP_LCD_TOUCH_IO_I2C_GT911_ADDRESS, touch) == ESP_OK) {
        return ESP_OK;
    }
    return touch_try_address(ESP_LCD_TOUCH_IO_I2C_GT911_ADDRESS_BACKUP, touch);
}

static esp_err_t lvgl_init(esp_lcd_panel_io_handle_t io, esp_lcd_panel_handle_t panel,
                           esp_lcd_touch_handle_t touch)
{
    lvgl_port_cfg_t port_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    port_cfg.task_stack = 16 * 1024;
    ESP_RETURN_ON_ERROR(lvgl_port_init(&port_cfg), TAG, "LVGL port");

    const lvgl_port_display_cfg_t disp_cfg = {
        .io_handle = io,
        .panel_handle = panel,
        .buffer_size = CROWPANEL_LCD_H_RES * DRAW_BUFFER_LINES, /* in pixels */
        .double_buffer = true,
        .hres = CROWPANEL_LCD_H_RES,
        .vres = CROWPANEL_LCD_V_RES,
        .color_format = LV_COLOR_FORMAT_RGB565,
        .flags.buff_spiram = true,
    };
    const lvgl_port_display_dsi_cfg_t dsi_cfg = { 0 };
    lv_display_t *display = lvgl_port_add_disp_dsi(&disp_cfg, &dsi_cfg);
    ESP_RETURN_ON_FALSE(display, ESP_FAIL, TAG, "LVGL display");

    if (touch) {
        const lvgl_port_touch_cfg_t touch_cfg = { .disp = display, .handle = touch };
        ESP_RETURN_ON_FALSE(lvgl_port_add_touch(&touch_cfg), ESP_FAIL, TAG, "LVGL touch");
    }
    return ESP_OK;
}

esp_err_t crowpanel_init(void)
{
    esp_lcd_panel_io_handle_t io = NULL;
    esp_lcd_panel_handle_t panel = NULL;
    esp_lcd_touch_handle_t touch = NULL;

    ESP_RETURN_ON_ERROR(power_init(), TAG, "power rails");
    ESP_RETURN_ON_ERROR(backlight_init(), TAG, "backlight");
    ESP_RETURN_ON_ERROR(i2c_init(), TAG, "I2C");
    ESP_RETURN_ON_ERROR(display_init(&io, &panel), TAG, "display");
    if (touch_init(&touch) != ESP_OK) {
        ESP_LOGW(TAG, "GT911 not responding, continuing without touch");
        touch = NULL;
    }
    return lvgl_init(io, panel, touch);
}
