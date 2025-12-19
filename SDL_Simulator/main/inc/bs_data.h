#ifndef BS_DATA_H
#define BS_DATA_H

#include <lvgl.h>
#include <time.h>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include "cJSON.h"
#include "event_bus.h"
#include "image_bin_manage.h"
#include "widget_base.h"

extern EventBus& AppBus();

/**
 * @brief 事件类型
 */
#define BS_EVENT_TYPE_NOTICE_WEATHER_UPDATE 0x02         /** 天气更新 */
#define BS_EVENT_TYPE_NOTICE_OFFLINE_MESSAGE_UPDATE 0x03 /** 留言消息更新 */
#define BS_EVENT_TYPE_NOTICE_MAXIM_UPDATE 0x05           /** 每日一言更新 */
#define BS_EVENT_TYPE_NOTICE_REMINDER_UPDATE 0x06        /** 提醒更新 */
#define BS_EVENT_TYPE_NOTICE_PICTURE_UPDATE_START 0x10   /** 照片更新开始 */
#define BS_EVENT_TYPE_POINTER_PICTURE_UPDATE_ING 0x11    /** 照片更新中 */
#define BS_EVENT_TYPE_NOTICE_PICTURE_UPDATE_END 0x12     /** 照片更新结束 */

/*  定义BUS数据事件 */

struct BusNotice {
    uint8_t type;
};

struct BusNoticeValueInt {
    uint8_t type;
    int value;
};

/*  定义BUS数据事件END */

typedef struct {
    std::int8_t type;
    float val_float;
    std::string val_string;
    void* other;
} event_msg_t;

/**
 * @brief 网络状态数据
 */
struct network_info_t {
    std::string wifiName;
    bool isWifiConnect;
    bool isMqttConnect;
    std::string systemId;
};

/**
 * @brief 电池状态数据
 */
typedef struct {
    std::int8_t percent;    /**电池电量百分比 */
    std::int8_t status : 1; /**电池状态,0:放电,1:充电 */
} msg_battery_t;

/**
 * @brief 温湿度环境监测数据
 */
typedef struct {
    float temperature; /**实时气温，单位：摄氏度 */
    float humidity;    /**空气湿度，单位：% */
} msg_environment_t;

/**
 * @brief 天气数据
 */
typedef struct {
    std::string adcode;        /**区域编码 */
    std::string province;      /**省份 */
    std::string city;          /**城市 */
    std::string weather;       /**天气现象（汉字描述） */
    std::string winddirection; /**风向 */
    std::string windpower;     /**风力等级 */
    std::string temperature;   /**实时气温，单位：摄氏度 */
    std::string humidity;      /**空气湿度 */
    std::string reporttime;    /**数据发布时间格式：2025-10-28 09:31:53 */
} msg_wather_t;

/**
 * @brief 每日一言数据
 */
typedef struct {
    std::string word; /**每日一言 */
    std::string form; /**来源 */
    std::string tag;  /**标签 */
} msg_word_day_t;

/**
 * @brief 图片数据-同步消息
 */
typedef struct {
    std::string url;      /**图片url */
    std::string filename; /**文件名 */
    std::string filesize; /**文件大小 */
    std::string alias;    /**文件别名 */
} msg_picture_sync_t;

/**
 * @brief 图片数据（实体）
 */
typedef struct {
    msg_picture_sync_t picture_base_info;
    std::string filepath; /**图片路径 */
} entity_picture_t;

/**
 * @brief 提醒数据
 * {"id": 10, "title": "用药提醒1", "content": "大朗该吃药了22222", "iot_id":
 * "ESP", "type": 0, "month": -1, "day": -1, "hour": -1, "minute": 45, "week":
 * null}
 */
typedef struct {
    int type;            /**提醒类型(0.提醒，1闹钟，2生日，3其他) */
    std::string title;   /**提醒标题 */
    std::string content; /**提醒内容 */
    std::int8_t month;   /**提醒月份,可为0表示不指定月份 */
    std::int8_t day;     /**提醒日期,可为0表示不指定日期 */
    std::int8_t hour;    /**提醒小时 */
    std::int8_t minute;  /**提醒分钟 */
    std::string week;    /**提醒星期,格式："1,2,3"表示周一、周二、周三 */
} msg_remind_t;

class DataManager {
   public:
    static DataManager& GetInstance() {
        static DataManager instance;
        return instance;
    }

    DataManager();
    ~DataManager() = default;

    // 禁止复制构造函数和赋值运算符
    DataManager(const DataManager&) = delete;
    DataManager& operator=(const DataManager&) = delete;

    /**
     * @brief 获取当前时间
     *
     * @return tm 当前时间的 tm 结构体副本
     */
    tm GetCurrentDatetime();

    /**
     * @brief 根据天气描述获取天气图标文件名
     *
     * @param desc 天气描述（汉字）
     * @return std::string 天气图标文件名
     */
    std::string WeatherIconFor(const std::string& desc);

    /**
     * @brief 获取天气数据
     * @#param forced 是否强制刷新天气数据
     * @return msg_wather_t* 当前天气数据指针
     */
    msg_wather_t& GetWeatherData(bool forced = false);

    /**
     * @brief 获取每日一言数据
     * @return msg_word_day_t* 当前每日一言数据指针
     */
    msg_word_day_t& GetWordEveryDay();

    /**
     * @brief 获取留言消息
     * @return std::string 当前留言消息
     */
    std::string& GetOfflineMessage();

    /**
     * @brief 初始化加载照片数据
     */
    void InitLoadPicture();

    /**
     * @brief 更新照片数据
     */
    void updatePicture();

    /**
     * @brief 下载照片
     * @param pic 照片实体引用
     * @return true 下载成功
     * @return false 下载失败
     */
    bool downloadPicture(entity_picture_t& pic);

    /**
     * @brief 处理MQTT回调
     * @param topic 主题名称
     * @param payload 消息负载
    ` */
    void OnMqttCallback(const std::string& topic, const std::string& payload);

    /**
     * @brief 获取全部照片数据
     * @return std::vector<entity_picture_t>& 照片数据引用
     */
    std::vector<entity_picture_t>& GetPictures();

    /**
     * @brief 获取网络信息
     */
    network_info_t& GetNetworkInfo();

    /**
     * @brief 重置网络
     */
    void ResetNetwork();

    /**
     * @brief 获取电池状态数据
     */
    msg_battery_t& GetBatteryInfo();

    /**
     * @brief 获取环境状态数据
     */
    msg_environment_t& GetEnvironmentInfo();

    /**
     * @brief 获取提醒数据
     */
    msg_remind_t& GetRemindInfo();

    /**
     * @brief 语音合成文本
     * @param text 要合成的文本
     */
    void SpeechText(const std::string& text);

   private:
    std::mutex mtx;
    msg_wather_t weatherData;               /**当前天气数据 */
    msg_word_day_t wordDay;                 /**当前每日一言数据 */
    std::string offlineMessage;             /**当前留言消息 */
    msg_remind_t currentRemind;             /**当前提醒数据 */
    std::vector<entity_picture_t> pictures; /**照片数据 */
    network_info_t networkInfo;             /**网络状态数据 */
    msg_battery_t batteryInfo;              /**电池状态数据 */
    msg_environment_t environmentInfo;      /**环境状态数据 */

    std::string getJsonKeyToStr(cJSON* root, const std::string& key);
    int getJsonKeyToInt(cJSON* root, const std::string& key);

    /**
     * @brief 处理同步照片二进制数据
     * @param picArray 照片实体数组引用
     */
    void handleSyncPictureBin(const std::vector<entity_picture_t>& picArray);
};

class GalleryManager {
   public:
    GalleryManager() = default;
    ~GalleryManager() = default;

    // 禁止复制构造函数和赋值运算符
    GalleryManager(const GalleryManager&) = delete;
    GalleryManager& operator=(const GalleryManager&) = delete;

    static GalleryManager& GetInstance() {
        static GalleryManager instance;
        return instance;
    }
    /**
     * @brief 绑定图片数据源
     * @param source 图片实体数组引用指针（通常为 DataManager::GetPictures()）
     */
    void AttachSource(const std::vector<entity_picture_t>* source);
    /**
     * @brief 配置缓存窗口
     * @param visible 可见图片数量（例如画廊中并排显示的数量）
     * @param preload_left 左侧预取数量
     * @param preload_right 右侧预取数量
     * @param annular 是否环形游标（true 则首尾循环）
     */
    void ConfigureCache(int visible,
                        int preload_left,
                        int preload_right,
                        bool annular = true);
    /**
     * @brief 绝对跳转到指定索引作为中心
     * @param index 全局图片索引
     */
    void SetCursor(int index);

    /**
     * @brief 获取相对中心偏移的图片缓存对象
     * @param offset 相对中心偏移（例如 -1、0、+1）
     * @return IImageBinManage* 若越界或未加载返回 nullptr
     */
    IImageBinManage* GetImageAtRelative(int offset);
    /**
     * @brief 获取相对中心偏移的图片实体
     * @param offset 相对中心偏移（例如 -1、0、+1）
     * @return const entity_picture_t* 若越界返回 nullptr
     */
    entity_picture_t* GetPictureAtRelative(int offset);

    /**
     * @brief 增加游标位置
     */
    void IncrementCursor();

    /**
     * @brief 减少游标位置
     */
    void DecrementCursor();

    void RefreshConfigCache();

    int totalCount() const;

    bool isAannular() const { return annular_; }

   private:
    struct ImageCache {
        std::unique_ptr<IImageBinManage> imageBin = nullptr;
        entity_picture_t* picture = nullptr;
    };

    std::vector<ImageCache> imageCaches;
    const std::vector<entity_picture_t>* source_ = nullptr;
    int visible_ = 0;
    int pre_left_ = 0;
    int pre_right_ = 0;
    int window_size_ = 0;
    bool annular_ = true;
    int cursor_ = 0;
    int base_index_ = 0;

    int wrapIndex(int idx, int total) const;
    int clampIndex(int idx, int total) const;
    int clampBaseNonAnnular(int base, int total) const;
    int mapSlotToGlobal(int slot, int base, int total) const;
    void updateWindowByBase(int new_base);
};

class ViewEventHandling {
   public:
    ViewEventHandling() = default;
    ~ViewEventHandling();

    // 禁止复制构造函数和赋值运算符
    ViewEventHandling(const ViewEventHandling&) = delete;
    ViewEventHandling& operator=(const ViewEventHandling&) = delete;

    static ViewEventHandling& GetInstance() {
        static ViewEventHandling instance;
        return instance;
    }

    void StartListener();
    void StopListener();

   private:
    std::unique_ptr<WidgetBase> widget_msg_caption_ = nullptr;
    EventBus::Subscription sub;
    lv_timer_t* timer_caption_ = nullptr;

    void _ObserverCallback(const BusNotice& notice);
};

#endif
