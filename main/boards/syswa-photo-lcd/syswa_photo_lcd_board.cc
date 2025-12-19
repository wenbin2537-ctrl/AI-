#include <driver/i2c_master.h>
#include <esp_lcd_touch_gt911.h>
#include <esp_log.h>
#include <esp_lvgl_port.h>
#include <lvgl.h>
#include <wifi_station.h>
#include "adc_battery_monitor.h"
#include "application.h"
#include "button.h"
#include "codecs/box_audio_codec.h"
#include "config.h"
#include "display/lcd_display.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_st7796.h"
#include "knob.h"
#include "sd_store.h"
#include "wifi_board.h"

#include "bis_app.h"
#include "bis_hw.h"

#define TAG "SyswaLCDBoard"

static const st7796_lcd_init_cmd_t custom_cmd[] = {
    //  {cmd, { data }, data_size, delay_ms}
    {0xf0, (uint8_t[]){0xc3}, 1, 0},
    {0xf0, (uint8_t[]){0x96}, 1, 0},
    {0x36, (uint8_t[]){0x48}, 1, 0},
    {0x3a, (uint8_t[]){0x55}, 1, 0},
    {0xb4, (uint8_t[]){0x01}, 1, 0},
    {0xb1, (uint8_t[]){0x80, 0x10}, 2, 0},
    {0xb5, (uint8_t[]){0x1f, 0x50, 0x00, 0x20}, 4, 0},
    {0xb6, (uint8_t[]){0x8a, 0x07, 0x3b}, 3, 0},
    {0xc0, (uint8_t[]){0x80, 0x64}, 2, 0},
    {0xc1, (uint8_t[]){0x13}, 1, 0},
    {0xc2, (uint8_t[]){0xa7}, 1, 0},
    {0xc5, (uint8_t[]){0x09}, 1, 0},
    {0xe8, (uint8_t[]){0x40, 0x8a, 0x00, 0x00, 0x29, 0x19, 0xa5, 0x33}, 8, 0},
    {0xe0,
     (uint8_t[]){0xf0, 0x06, 0x0b, 0x07, 0x06, 0x05, 0x2e, 0x33, 0x47, 0x3a,
                 0x17, 0x16, 0x2e, 0x31},
     14, 0},
    {0xe1,
     (uint8_t[]){0xf0, 0x09, 0x0d, 0x09, 0x08, 0x23, 0x2e, 0x33, 0x46, 0x38,
                 0x13, 0x13, 0x2c, 0x32},
     14, 0},
    {0xf0, (uint8_t[]){0x3c}, 1, 0},
    {0xf0, (uint8_t[]){0x69}, 1, 0},
    {0x35, (uint8_t[]){0x00}, 1, 0},
    {0x11, (uint8_t[]){}, 0, 120},
    {0x29, (uint8_t[]){}, 0, 50},
    {0x21, (uint8_t[]){}, 0, 0},
};

class CustomAudioCodec : public BoxAudioCodec {
   public:
    CustomAudioCodec(i2c_master_bus_handle_t i2c_bus)
        : BoxAudioCodec(i2c_bus,
                        AUDIO_INPUT_SAMPLE_RATE,
                        AUDIO_OUTPUT_SAMPLE_RATE,
                        AUDIO_I2S_GPIO_MCLK,
                        AUDIO_I2S_GPIO_BCLK,
                        AUDIO_I2S_GPIO_WS,
                        AUDIO_I2S_GPIO_DOUT,
                        AUDIO_I2S_GPIO_DIN,
                        GPIO_NUM_NC,
                        AUDIO_CODEC_ES8311_ADDR,
                        AUDIO_CODEC_ES7210_ADDR,
                        AUDIO_INPUT_REFERENCE) {
        gpio_config_t gpio = {.pin_bit_mask = 1ULL << SPK_OUT_EN_GPIO,
                              .mode = GPIO_MODE_OUTPUT,
                              .pull_up_en = GPIO_PULLUP_DISABLE,
                              .pull_down_en = GPIO_PULLDOWN_DISABLE,
                              .intr_type = GPIO_INTR_DISABLE};
        gpio_config(&gpio);
        gpio_set_level(SPK_OUT_EN_GPIO, 0);
    }

    virtual void EnableOutput(bool enable) override {
        BoxAudioCodec::EnableOutput(enable);
        if (enable) {
            gpio_set_level(SPK_OUT_EN_GPIO, 1);
        } else {
            gpio_set_level(SPK_OUT_EN_GPIO, 0);
        }
    }
};

static void IRAM_ATTR gpio_isr_pgood_handler(void* arg) {
    uint32_t gpio_num = (uint32_t)arg;
    int level = gpio_get_level((gpio_num_t)gpio_num);
    Application::GetInstance().Schedule(
        [level]() { BisHw::GetInstance().OnBatterPowerChange(level == 0); });
}

class SyswaLCDBoard : public WifiBoard {
   private:
    i2c_master_bus_handle_t i2c_bus_;
    Button boot_button_;
    Knob knob_;
    LcdDisplay* display_;
    AdcBatteryMonitor* battery_monitor_;

    void InitializeI2c() {
        // Initialize I2C peripheral
        i2c_master_bus_config_t i2c_bus_cfg = {
            .i2c_port = (i2c_port_t)1,
            .sda_io_num = AUDIO_CODEC_I2C_SDA_PIN,
            .scl_io_num = AUDIO_CODEC_I2C_SCL_PIN,
            .clk_source = I2C_CLK_SRC_DEFAULT,
            .glitch_ignore_cnt = 7,
            .intr_priority = 0,
            .trans_queue_depth = 0,
            .flags =
                {
                    .enable_internal_pullup = 1,
                },
        };
        ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_bus_cfg, &i2c_bus_));
    }

    void InitializeST7796UDisplay() {
        ESP_LOGI(TAG, "Initialize Intel 8080 bus");
        esp_lcd_i80_bus_handle_t i80_bus = NULL;
        esp_lcd_i80_bus_config_t bus_config = {
            .dc_gpio_num = GPIO_NUM_14,
            .wr_gpio_num = GPIO_NUM_21,
            .clk_src = LCD_CLK_SRC_DEFAULT,
            .data_gpio_nums =
                {
                    GPIO_NUM_48,
                    GPIO_NUM_45,
                    GPIO_NUM_38,
                    GPIO_NUM_39,
                    GPIO_NUM_40,
                    GPIO_NUM_41,
                    GPIO_NUM_42,
                    GPIO_NUM_2,
                },
            .bus_width = 8,
            .max_transfer_bytes =
                DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(uint16_t) /
                8,  // 单次最多可传输 100 行像素（假设像素格式为 RGB565）
            .psram_trans_align = 64,
            .sram_trans_align = 8,
        };
        ESP_ERROR_CHECK(esp_lcd_new_i80_bus(&bus_config, &i80_bus));

        ESP_LOGI(TAG, "LCD Install panel IO");
        esp_lcd_panel_io_handle_t io_handle = NULL;
        esp_lcd_panel_io_i80_config_t io_config = {
            .cs_gpio_num = GPIO_NUM_NC,
            .pclk_hz = 10 * 1000 * 1000,
            .trans_queue_depth = 10,
            .lcd_cmd_bits = 8,
            .lcd_param_bits = 8,
            .dc_levels =
                {
                    .dc_idle_level = 0,
                    .dc_cmd_level = 0,
                    .dc_dummy_level = 0,
                    .dc_data_level = 1,
                },
            .flags =
                {
                    .swap_color_bytes =
                        0,  // 设置位0表示不交换颜色字节顺序,实测1会导致黄色变蓝色
                },
        };
        ESP_ERROR_CHECK(
            esp_lcd_new_panel_io_i80(i80_bus, &io_config, &io_handle));

        ESP_LOGI(TAG, "Install ST7796 panel driver");
        esp_lcd_panel_handle_t panel_handle = NULL;
        st7796_vendor_config_t vendor_config = {
            .init_cmds = custom_cmd,
            .init_cmds_size =
                sizeof(custom_cmd) / sizeof(st7796_lcd_init_cmd_t),
            .flags =
                {
                    .use_mipi_interface = 0,
                },
        };
        esp_lcd_panel_dev_config_t panel_config = {
            .reset_gpio_num = GPIO_NUM_47,
            .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
            .bits_per_pixel = 16,
            .vendor_config = &vendor_config};
        ESP_ERROR_CHECK(
            esp_lcd_new_panel_st7796(io_handle, &panel_config, &panel_handle));

        esp_lcd_panel_reset(panel_handle);
        esp_lcd_panel_init(panel_handle);
        esp_lcd_panel_disp_on_off(panel_handle, true);
        esp_lcd_panel_invert_color(panel_handle, true);
        esp_lcd_panel_swap_xy(panel_handle, DISPLAY_SWAP_XY);
        esp_lcd_panel_mirror(panel_handle, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y);
        display_ = new SpiLcdDisplay(io_handle, panel_handle, DISPLAY_WIDTH,
                                     DISPLAY_HEIGHT, DISPLAY_OFFSET_X,
                                     DISPLAY_OFFSET_Y, DISPLAY_MIRROR_X,
                                     DISPLAY_MIRROR_Y, DISPLAY_SWAP_XY);
    }

    void InitializeButtons() {
        boot_button_.OnClick([this]() {
            // auto& app = Application::GetInstance();
            // if (app.GetDeviceState() == kDeviceStateStarting &&
            //     !WifiStation::GetInstance().IsConnected()) {
            //     ResetWifiConfiguration();
            // }
            // app.ToggleChatState();
            BisApp::GetInstance().OnButtonClick();
        });

#if CONFIG_USE_DEVICE_AEC
        boot_button_.OnDoubleClick([this]() {
            auto& app = Application::GetInstance();
            if (app.GetDeviceState() == kDeviceStateIdle) {
                app.SetAecMode(app.GetAecMode() == kAecOff ? kAecOnDeviceSide
                                                           : kAecOff);
            }
        });
#endif

        knob_.OnRotate([this](bool isRight) {
            // 处理旋钮旋转事件
            BisApp::GetInstance().OnVolumeChange(isRight);
        });
    }

    void InitializeTouch() {
        static esp_lcd_panel_io_i2c_config_t io_config =
            ESP_LCD_TOUCH_IO_I2C_GT911_CONFIG();
        io_config.scl_speed_hz = 400000;

        static esp_lcd_touch_io_gt911_config_t tp_gt911_config = {
            .dev_addr = (uint8_t)io_config.dev_addr,
        };

        static esp_lcd_touch_config_t tp_cfg = {
            .x_max = DISPLAY_HEIGHT,
            .y_max = DISPLAY_WIDTH,
            .rst_gpio_num = TP_RST_PIN,  // Shared with LCD reset
            .int_gpio_num = TP_INT_PIN,
            .levels =
                {
                    .reset = 0,
                    .interrupt = 0,
                },
            .flags =
                {
                    .swap_xy = 1,
                    .mirror_x = 1,
                    .mirror_y = 0,
                },
            .driver_data = &tp_gt911_config};
        static esp_lcd_touch_handle_t tp;
        static esp_lcd_panel_io_handle_t tp_io_handle = NULL;

        esp_lcd_new_panel_io_i2c(i2c_bus_, &io_config, &tp_io_handle);
        esp_lcd_touch_new_i2c_gt911(tp_io_handle, &tp_cfg, &tp);
        if (!!(tp)) {
            /* Add touch input (for selected screen) */
            const lvgl_port_touch_cfg_t touch_cfg = {
                .disp = lv_display_get_default(),
                .handle = tp,
            };

            lvgl_port_add_touch(&touch_cfg);
        }
    }

   public:
    SyswaLCDBoard()
        : boot_button_(ENCODER_BUTTON_GPIO),
          knob_(ENCODER_ECA_GPIO, ENCODER_ECB_GPIO) {
        InitializeI2c();
        InitializeST7796UDisplay();
        InitializeTouch();
        InitializeButtons();

        GetBacklight()->RestoreBrightness();

        // 设置BQ的PGOOD输入
        gpio_config_t gpio = {.pin_bit_mask = 1ULL << POWER_GOOD_PIN,
                              .mode = GPIO_MODE_INPUT,
                              .pull_up_en = GPIO_PULLUP_DISABLE,
                              .pull_down_en = GPIO_PULLDOWN_DISABLE,
                              .intr_type = GPIO_INTR_ANYEDGE};
        gpio_config(&gpio);
        // 添加中断服务
        gpio_install_isr_service(ESP_INTR_FLAG_IRAM);
        gpio_isr_handler_add(POWER_GOOD_PIN, gpio_isr_pgood_handler,
                             (void*)POWER_GOOD_PIN);
        BisHw::GetInstance().OnBatterPowerChange(
            gpio_get_level(POWER_GOOD_PIN) == 0);

        // 设置ADC电池监测服务
        battery_monitor_ = new AdcBatteryMonitor(
            ADC_UNIT, ADC_CHANNEL, 200000.0f, 100000.0f, POWER_GOOD_PIN);

        // 注册到外设管理区
        BisHw::GetInstance().Init(i2c_bus_, battery_monitor_);

        // 注册关机回调
        BisHw::GetInstance().OnPowerOff([]() {
            gpio_config_t gpio = {.pin_bit_mask = 1ULL << ENCODER_BUTTON_GPIO,
                                  .mode = GPIO_MODE_OUTPUT,
                                  .pull_up_en = GPIO_PULLUP_DISABLE,
                                  .pull_down_en = GPIO_PULLDOWN_DISABLE,
                                  .intr_type = GPIO_INTR_DISABLE};
            gpio_reset_pin(ENCODER_BUTTON_GPIO);
            gpio_config(&gpio);
            gpio_set_level(ENCODER_BUTTON_GPIO, 0);
            BisApp::GetInstance().AddAsyncTask([]() {
                // 短暂延迟如果没有关机则再次按下模拟关机
                vTaskDelay(pdMS_TO_TICKS(4000));
                gpio_set_level(ENCODER_BUTTON_GPIO, 1);
                vTaskDelay(pdMS_TO_TICKS(1000));
                gpio_set_level(ENCODER_BUTTON_GPIO, 0);
            });
        });

        // 初始化SD卡
        SdStore::GetInstance().Intialize(SD_CMD_PIN, SD_CLK_PIN, SD_D0_PIN,
                                         GPIO_NUM_NC, GPIO_NUM_NC, GPIO_NUM_NC,
                                         1);
        SdStore::GetInstance().Mount();
    }

    bool GetBatteryLevel(int& level,
                         bool& charging,
                         bool& discharging) override {
        static battery_info_t info;
        BisHw::GetInstance().GetBatteryInfo(&info);
        level = static_cast<int>(info.percent);
        charging = info.is_charging;
        discharging = info.is_discharging;
        return true;
    }

    virtual AudioCodec* GetAudioCodec() override {
        static CustomAudioCodec audio_codec(i2c_bus_);
        return &audio_codec;
    }

    virtual Display* GetDisplay() override { return display_; }

    virtual Backlight* GetBacklight() override {
        static PwmBacklight backlight(DISPLAY_BACKLIGHT_PIN,
                                      DISPLAY_BACKLIGHT_OUTPUT_INVERT);
        return &backlight;
    }
};

DECLARE_BOARD(SyswaLCDBoard);
