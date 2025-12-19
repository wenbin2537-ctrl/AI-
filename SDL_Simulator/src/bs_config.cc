#include "bs_config.h"
#include <lvgl.h>
#include "lv_localfs.h"

#include <pthread.h>
#include <unistd.h>
#include <map>
#include <string>
#include <vector>

namespace {
#define BS_CONFIG_KEY_WIFI_NAME "wifi_name"
#define BS_CONFIG_KEY_WIFI_STATE "wifi_state"
#define BS_CONFIG_KEY_MQTT_STATE "mqtt_state"
#define BS_CONFIG_KEY_SYSTEM_ID "system_id"

static std::string BuildConfigPath() {
    const std::string letter = LvLocalFs::GetInstance().GetLetter();
    // 将配置保存在 access 目录，文件名为 bs_config.txt
    return letter + ":/bs_config.txt";
}

static bool LoadAll(std::map<std::string, std::string>& out_kv) {
    out_kv.clear();

    lv_fs_file_t f;
    const std::string path = BuildConfigPath();
    lv_fs_res_t res = lv_fs_open(&f, path.c_str(), LV_FS_MODE_RD);
    if (res != LV_FS_RES_OK) {
        // 文件不存在或无法读取，返回空；调用方根据 key 决定默认值
        return false;
    }

    uint32_t size = 0;
    lv_fs_seek(&f, 0, LV_FS_SEEK_END);
    lv_fs_tell(&f, &size);
    lv_fs_seek(&f, 0, LV_FS_SEEK_SET);

    std::vector<char> buf;
    buf.resize(size + 1, 0);
    uint32_t br = 0;
    res = lv_fs_read(&f, buf.data(), size, &br);
    lv_fs_close(&f);
    if (res != LV_FS_RES_OK)
        return false;

    std::string content(buf.data(), br);

    // 解析简单的 key=value 每行一条，忽略空行和注释行（以#开头）
    size_t pos = 0;
    while (pos < content.size()) {
        size_t end = content.find('\n', pos);
        if (end == std::string::npos)
            end = content.size();
        std::string line = content.substr(pos, end - pos);
        // 去除\r
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        // 跳过注释/空
        if (!line.empty() && line[0] != '#') {
            size_t eq = line.find('=');
            if (eq != std::string::npos) {
                std::string key = line.substr(0, eq);
                std::string val = line.substr(eq + 1);
                // 去除 key/val 两端空白
                auto trim = [](std::string& s) {
                    size_t b = s.find_first_not_of(" \t");
                    size_t e = s.find_last_not_of(" \t");
                    if (b == std::string::npos) {
                        s.clear();
                        return;
                    }
                    s = s.substr(b, e - b + 1);
                };
                trim(key);
                trim(val);
                if (!key.empty())
                    out_kv[key] = val;
            }
        }
        pos = end + 1;
    }
    return true;
}

static bool SaveAll(const std::map<std::string, std::string>& kv) {
    lv_fs_file_t f;
    const std::string path = BuildConfigPath();
    // 以写入模式打开；不同驱动可能需要 RD|WR，这里尝试 WR 即覆盖写入
    lv_fs_res_t res = lv_fs_open(&f, path.c_str(), LV_FS_MODE_WR);
    if (res != LV_FS_RES_OK) {
        return false;
    }

    // 简单写入：每行 key=value\n
    for (const auto& it : kv) {
        std::string line = it.first + "=" + it.second + "\n";
        uint32_t bw = 0;
        res = lv_fs_write(&f, line.c_str(), (uint32_t)line.size(), &bw);
        if (res != LV_FS_RES_OK || bw != line.size()) {
            lv_fs_close(&f);
            return false;
        }
    }
    lv_fs_close(&f);
    return true;
}

static int to_int_safe(const std::string& s, int def) {
    try {
        int v = std::stoi(s);
        if (v < -128)
            v = -128;
        if (v > 127)
            v = 127;
        return v;
    } catch (...) {
        return def;
    }
}

}  // namespace

BsConfig::BsConfig() {
}

BsConfig::~BsConfig() {
}

int BsConfig::GetIntValue(const std::string& key) {
    std::map<std::string, std::string> kv;
    LoadAll(kv);

    auto it = kv.find(key);
    if (it != kv.end()) {
        return to_int_safe(it->second, BS_CONFIG_INT_UNKNOWN);
    }

    // 未找到时，返回当前项目使用的默认值（兼容原行为）
    if (key == BS_CONFIG_KEY_DESKTOP_STYLE) {
        return 1;
    } else if (key == BS_CONFIG_KEY_ROTATE_AUTO) {
        return 1;
    } else if (key == BS_CONFIG_KEY_ROTATE_AUTO_DELAY) {
        return 3;
    } else if (key == BS_CONFIG_KEY_XIAOZHI_UI_AUTO) {
        return 0;
    } else if (key == BS_CONFIG_KEY_WIFI_STATE) {
        return 1;
    } else if (key == BS_CONFIG_KEY_MQTT_STATE) {
        return 0;
    }
    return BS_CONFIG_INT_UNKNOWN;
}

std::string BsConfig::GetStringValue(const std::string& key) {
    std::map<std::string, std::string> kv;
    LoadAll(kv);

    auto it = kv.find(key);
    if (it != kv.end()) {
        return it->second;
    }

    // 未找到时，返回当前项目使用的默认值（兼容原行为）
    if (key == BS_CONFIG_KEY_WIFI_NAME) {
        return "SYSWA-2.4G";
    } else if (key == BS_CONFIG_KEY_SYSTEM_ID) {
        return "2N3A1";
    }
    return BS_CONFIG_STRING_UNKNOWN;
}

void BsConfig::SetIntValue(const std::string& key, int val) {
    std::map<std::string, std::string> kv;
    LoadAll(kv);
    kv[key] = std::to_string(val);
    SaveAll(kv);
}

void BsConfig::SetStringValue(const std::string& key, const std::string& val) {
    std::map<std::string, std::string> kv;
    LoadAll(kv);
    kv[key] = val;
    SaveAll(kv);
}

void BsConfig::NotifyPowerOff() {
    LV_LOG_INFO("====>>>NotifyPowerOff");
    // 延迟3秒后退出程序
    pthread_create(
        NULL, NULL,
        [](void* arg) -> void* {
            sleep(3);
            exit(0);
        },
        NULL);
}


