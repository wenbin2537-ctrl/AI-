/**
 * @file main.c
 *
 */

/*********************
 *      INCLUDES
 *********************/

#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE /* needed for usleep() */
#endif

#include <stdio.h>
#include <stdlib.h>
#ifdef _MSC_VER
#include <Windows.h>
#else
#include <pthread.h>
#include <unistd.h>
#endif
#include <SDL.h>
#include <lvgl.h>
#include <functional>

#include <lv_flashfs.h>
#include <lv_localfs.h>
#include <time.h>
#include "bs_config.h"
#include "bs_data.h"
#include "hal/hal.h"
#include "pthread.h"
#include "widget_util.h"

#include "bs_data.h"
#include "event_bus.h"
#include "screen_main_style1.h"
#include "screen_main_style2.h"
#include "screen_setting.h"

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

/**********************
 *  STATIC VARIABLES
 **********************/

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

#if LV_USE_OS != LV_OS_FREERTOS

void desktop_key_event_cb(lv_event_t* e);

extern void start_mqtt();

int main(int argc, char** argv) {
    (void)argc; /*Unused*/
    (void)argv; /*Unused*/
    setlocale(LC_ALL, ".UTF-8");

    /*Initialize LVGL*/
    lv_init();

    // lv_image_cache_resize(3 * (300 * 1024), true);

    /*Initialize the HAL (display, input devices, tick) for LVGL*/
    sdl_hal_init(480, 320);

    LvLocalFs lv_localfs;
    std::string fs_letter = "S";
    lv_localfs.GetInstance().InitLVFS(fs_letter);

    LvFlashFs lv_flashfs;
    fs_letter = "F";
    lv_flashfs.GetInstance().InitLVFS(fs_letter);

    AppBus().subscribe<BusNotice>(
        [](const BusNotice& notice) {
            auto event = notice.type;
            auto& gm = DataManager::GetInstance();
            if (event == BS_EVENT_TYPE_NOTICE_MAXIM_UPDATE) {
                auto wordDay = gm.GetWordEveryDay();
                printf("Event: Word of the day:\n");
                printf("  word: %s\n", wordDay.word.c_str());
                printf("  form: %s\n", wordDay.form.c_str());
                printf("  tag: %s\n", wordDay.tag.c_str());
            } else if (event == BS_EVENT_TYPE_NOTICE_WEATHER_UPDATE) {
                auto weather = gm.GetWeatherData(false);
                printf("Event: Weather data:\n");
                printf("  adcode: %s\n", weather.adcode.c_str());
                printf("  province: %s\n", weather.province.c_str());
                printf("  city: %s\n", weather.city.c_str());
                printf("  weather: %s\n", weather.weather.c_str());
                printf("  winddirection: %s\n", weather.winddirection.c_str());
                printf("  windpower: %s\n", weather.windpower.c_str());
                printf("  temperature: %s°C\n", weather.temperature.c_str());
                printf("  humidity: %s%%\n", weather.humidity.c_str());
                printf("  reporttime: %s\n", weather.reporttime.c_str());
                printf("  icon: %s\n",
                       gm.WeatherIconFor(weather.weather).c_str());
            } else if (event == BS_EVENT_TYPE_NOTICE_PICTURE_UPDATE_START) {
                printf("Event: 照片更新开始\n");
            } else if (event == BS_EVENT_TYPE_NOTICE_PICTURE_UPDATE_END) {
                printf("Event: 照片更新结束\n");
            }
        },
        ThreadAffinity::AnyThread);

    start_mqtt();

    auto& gm = DataManager::GetInstance();
    // 首次请求天气数据
    auto weather = gm.GetWeatherData(true);

    // 加载图片
    gm.InitLoadPicture();
    if (gm.GetPictures().empty()) {
        printf("没有图片可以加载\n");
    } else {
        printf("加载图片成功，共 %d 张\n", gm.GetPictures().size());
    }
    // 加载完成后最后在绑定GalleryManager和配置
    GalleryManager::GetInstance().AttachSource(&gm.GetPictures());
    GalleryManager::GetInstance().ConfigureCache(1, 1, 1, true);

    // 开启视图事件处理监听
    ViewEventHandling::GetInstance().StartListener();

    auto& ssm = ScreenStackManage::GetInstance();
    ssm.RegisterScreenFactory(
        ScreenDef::DESKTOP_1_NAME, []() -> std::shared_ptr<ScreenMainStyle1> {
            lv_obj_t* root = lv_obj_create(nullptr);
            lv_obj_add_event_cb(root, desktop_key_event_cb, LV_EVENT_KEY,
                                nullptr);
            return std::move(std::make_shared<ScreenMainStyle1>(root));
        });
    ssm.RegisterScreenFactory(
        ScreenDef::DESKTOP_2_NAME, []() -> std::shared_ptr<ScreenMainStyle2> {
            lv_obj_t* root = lv_obj_create(nullptr);
            lv_obj_add_event_cb(root, desktop_key_event_cb, LV_EVENT_KEY,
                                nullptr);
            return std::move(std::make_shared<ScreenMainStyle2>(root));
        });
    ssm.RegisterScreenFactory(
        ScreenDef::SETTING_NAME, []() -> std::shared_ptr<ScreenSetting> {
            lv_obj_t* root = lv_obj_create(nullptr);
            return std::move(std::make_shared<ScreenSetting>(root));
        });
    ssm.LoadDesktopScreen(LV_SCR_LOAD_ANIM_NONE, 0, 0, false);

    // 延迟更新照片，避免在加载完成后立即更新
    lv_timer_create(
        [](lv_timer_t* t) {
            (void)t;
            DataManager::GetInstance().updatePicture();
            lv_timer_delete(t);
        },
        1000, nullptr);

    // 测试音量控制
    //  lv_timer_create(
    //      [](lv_timer_t* t) {
    //          (void)t;
    //          static int volume_step_ = 1;
    //          VolumeControl::GetInstance().SetVolume(volume_step_);
    //          volume_step_ += 1;
    //          if (volume_step_ > 100) {
    //              lv_timer_del(t);
    //          }
    //      },
    //      50, nullptr);
    //  VolumeControl::GetInstance().Show();


    // ReminderDialog dialog(
    //     nullptr,{0, "这是一条提醒消息", "这是一条提醒消息的详细内容"});

    while (1) {
        /* Periodically call the lv_task handler.
         * It could be done in a timer interrupt or an OS task too.*/
        uint32_t sleep_time_ms = lv_timer_handler();
        if (sleep_time_ms == LV_NO_TIMER_READY) {
            sleep_time_ms = LV_DEF_REFR_PERIOD;
        }
#ifdef _MSC_VER
        Sleep(sleep_time_ms);
#else
        usleep(sleep_time_ms * 1000);
#endif
    }

    return 0;
}

void desktop_key_event_cb(lv_event_t* e) {
    uint32_t key = lv_event_get_key(e);
    if (key == LV_KEY_ENTER) {
        // 异步切屏，避免在当前事件回调里删除旧屏
        lv_async_call(
            [](void* /*ud*/) {
                ScreenStackManage::GetInstance().StartScreen(
                    ScreenDef::SETTING_NAME);
            },
            nullptr);
    }
}

#endif

/**********************
 *   STATIC FUNCTIONS
 **********************/
