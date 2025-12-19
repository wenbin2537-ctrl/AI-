#ifndef BS_CONFIG_H
#define BS_CONFIG_H

#include <lvgl.h>
#include <cstdint>
#include <string>

#define BS_CONFIG_KEY_DESKTOP_STYLE "ds"      /** 桌面样式 */
#define BS_CONFIG_KEY_ROTATE_AUTO "ru"        /** 轮播是否自动 */
#define BS_CONFIG_KEY_ROTATE_AUTO_DELAY "rad" /** 轮播自动延时时间 */
#define BS_CONFIG_KEY_XIAOZHI_UI_AUTO "xua"   /** 小智AI自动切换 */
#define BS_CONFIG_KEY_ADCODE "adcode"         /** 区域编码 */

#define BS_CONFIG_INT_UNKNOWN -1
#define BS_CONFIG_STRING_UNKNOWN ""

typedef struct {
    int val;
    std::string key;
} config_map_int_t;

/**
 * @brief 桌面样式类型映射
 */
extern const config_map_int_t desktop_style_type_map[2];
/**
 * @brief 星期中文映射
 */
extern const char* wday_cn[7];

class BsConfig {
   public:
    // 设置不可复制
    BsConfig(const BsConfig&) = delete;
    BsConfig& operator=(const BsConfig&) = delete;

    static BsConfig& GetInstance() {
        static BsConfig instance;
        return instance;
    }

    /**
     * @brief 获取配置值（int）
     */
    int GetIntValue(const std::string& key);

    /**
     * @brief 获取配置值（string）
     */
    std::string GetStringValue(const std::string& key);

    /**
     * @brief 设置配置值（int）
     */
    void SetIntValue(const std::string& key, int val);

    /**
     * @brief 设置配置值（string）
     */
    void SetStringValue(const std::string& key, const std::string& val);

    /**
     * @brief 通知电源关闭
     */
    void NotifyPowerOff();

    /**
     * @brief 获取音量
     */
    int8_t GetVolume();

    /**
     * @brief 设置音量
     */
    void SetVolume(int8_t volume);

    BsConfig();
    ~BsConfig();
};

#endif