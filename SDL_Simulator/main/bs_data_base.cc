#include <algorithm>
#include <map>
#include <sstream>
#include <string>
#include "bs_config.h"
#include "bs_data.h"
#include "lv_localfs.h"
#include "widget_util.h"

#define FILE_PICTURE_PATH "S:config"

/**
 * @brief 桌面样式类型映射
 */
const config_map_int_t desktop_style_type_map[2] = {
    {0, "简约"},
    {1, "丰富"},
};

/**
 * @brief 星期中文映射
 */
const char* wday_cn[7] = {"周日", "周一", "周二", "周三",
                          "周四", "周五", "周六"};

EventBus& AppBus() {
    // 使用泄露单例，避免进程退出阶段静态析构导致跨线程竞争/崩溃
    static EventBus* bus = new EventBus();
    return *bus;
}

namespace {

// Weather description to icon filename mapping
static const std::map<std::string, std::string> kWeatherIconMap = {
    {"晴", "icon_wether_qingtian.bin"},
    {"少云", "icon_wether_duoyun.bin"},
    {"晴间多云", "icon_wether_duoyun.bin"},
    {"多云", "icon_wether_duoyun.bin"},
    {"阴", "icon_wether_yintian.bin"},
    {"有风", "icon_wether_duoyun.bin"},
    {"平静", "icon_wether_qingtian.bin"},
    {"微风", "icon_wether_duoyun.bin"},
    {"和风", "icon_wether_duoyun.bin"},
    {"清风", "icon_wether_duoyun.bin"},
    {"强风/劲风", "icon_wether_yintian.bin"},
    {"疾风", "icon_wether_yintian.bin"},
    {"大风", "icon_wether_yintian.bin"},
    {"烈风", "icon_wether_yintian.bin"},
    {"风暴", "icon_wether_baoyu.bin"},
    {"狂爆风", "icon_wether_baoyu.bin"},
    {"飓风", "icon_wether_baoyu.bin"},
    {"热带风暴", "icon_wether_baoyu.bin"},
    {"霾", "icon_wether_wu.bin"},
    {"中度霾", "icon_wether_wu.bin"},
    {"重度霾", "icon_wether_wu.bin"},
    {"严重霾", "icon_wether_wu.bin"},
    {"阵雨", "icon_wether_zhenyu.bin"},
    {"雷阵雨", "icon_wether_leizhenyu.bin"},
    {"雷阵雨并伴有冰雹", "icon_wether_leizhenyu.bin"},
    {"小雨", "icon_wether_xiaoyu.bin"},
    {"中雨", "icon_wether_zhongyu.bin"},
    {"大雨", "icon_wether_dayu.bin"},
    {"暴雨", "icon_wether_baoyu.bin"},
    {"大暴雨", "icon_wether_baoyu.bin"},
    {"特大暴雨", "icon_wether_baoyu.bin"},
    {"强阵雨", "icon_wether_zhenyu.bin"},
    {"强雷阵雨", "icon_wether_leizhenyu.bin"},
    {"极端降雨", "icon_wether_baoyu.bin"},
    {"毛毛雨/细雨", "icon_wether_xiaoyu.bin"},
    {"雨", "icon_wether_zhongyu.bin"},
    {"小雨-中雨", "icon_wether_zhongyu.bin"},
    {"中雨-大雨", "icon_wether_dayu.bin"},
    {"大雨-暴雨", "icon_wether_baoyu.bin"},
    {"暴雨-大暴雨", "icon_wether_baoyu.bin"},
    {"大暴雨-特大暴雨", "icon_wether_baoyu.bin"},
    {"雨雪天气", "icon_wether_zhenxue.bin"},
    {"雨夹雪", "icon_wether_zhenxue.bin"},
    {"阵雨夹雪", "icon_wether_zhenxue.bin"},
    {"冻雨", "icon_wether_zhongyu.bin"},
    {"雪", "icon_wether_zhongxue.bin"},
    {"阵雪", "icon_wether_zhenxue.bin"},
    {"小雪", "icon_wether_xiaoxue.bin"},
    {"中雪", "icon_wether_zhongxue.bin"},
    {"大雪", "icon_wether_daxue.bin"},
    {"暴雪", "icon_wether_baoxue.bin"},
    {"小雪-中雪", "icon_wether_zhongxue.bin"},
    {"中雪-大雪", "icon_wether_daxue.bin"},
    {"大雪-暴雪", "icon_wether_baoxue.bin"},
    {"浮尘", "icon_wether_fuchen.bin"},
    {"扬沙", "icon_wether_yangsha.bin"},
    {"沙尘暴", "icon_wether_shachenbao.bin"},
    {"强沙尘暴", "icon_wether_shachenbao.bin"},
    {"龙卷风", "icon_wether_shachenbao.bin"},
    {"雾", "icon_wether_wu.bin"},
    {"浓雾", "icon_wether_wu.bin"},
    {"强浓雾", "icon_wether_wu.bin"},
    {"轻雾", "icon_wether_wu.bin"},
    {"大雾", "icon_wether_wu.bin"},
    {"特强浓雾", "icon_wether_wu.bin"},
    {"热", "icon_wether_qingtian.bin"},
    {"冷", "icon_wether_yintian.bin"},
    {"未知", "icon_wether_null.bin"}};

/**
 * @brief 判断字符串是否以指定后缀结尾
 *
 * @param str 待判断字符串
 * @param suffix 后缀字符串
 * @return true 若字符串以后缀结尾
 * @return false 否则
 */
bool str_end_with(const std::string& str, const std::string& suffix) {
    if (str.size() < suffix.size())
        return false;
    return str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
}
};  // namespace

DataManager::DataManager() {}

tm DataManager::GetCurrentDatetime() {
    time_t now = time(nullptr);
    tm tm_info{};
    tm* p = localtime(&now);
    if (p) {
        tm_info = *p;
    }
    return tm_info;
}

std::string DataManager::WeatherIconFor(const std::string& desc) {
    auto it = kWeatherIconMap.find(desc);
    if (it != kWeatherIconMap.end())
        return it->second;
    return "icon_wether_null.bin";
}

msg_word_day_t& DataManager::GetWordEveryDay() {
    return wordDay;
}

std::string& DataManager::GetOfflineMessage() {
    return offlineMessage;
}

/**
 * @brief 从cJSON对象中获取字符串类型的字段值
 *
 * @param root cJSON对象指针
 * @param key 字段名
 * @return std::string 字段值，若字段不存在或不是字符串类型则返回空字符串
 */
std::string DataManager::getJsonKeyToStr(cJSON* root, const std::string& key) {
    cJSON* item = cJSON_GetObjectItem(root, key.c_str());
    if (item) {
        if (cJSON_IsString(item) && item->valuestring) {
            return item->valuestring;
        }
    }
    return std::string();
}

int DataManager::getJsonKeyToInt(cJSON* root, const std::string& key) {
    cJSON* item = cJSON_GetObjectItem(root, key.c_str());
    if (item) {
        if (cJSON_IsNumber(item)) {
            return item->valueint;
        }
    }
    return -1;
}

void DataManager::handleSyncPictureBin(
    const std::vector<entity_picture_t>& picArray) {
    std::vector<entity_picture_t> add_arr;
    std::vector<entity_picture_t> new_all_arr;
    std::vector<entity_picture_t> del_arr;
    std::vector<uint16_t> save_idx_arr;
    for (auto& pic : picArray) {
        auto it = std::find_if(pictures.begin(), pictures.end(),
                               [pic](const entity_picture_t& p) {
                                   return p.picture_base_info.filename ==
                                          pic.picture_base_info.filename;
                               });
        if (it == pictures.end()) {
            // 不存在于旧数组中，添加
            add_arr.push_back(std::move(pic));
        } else {
            // 存在
            save_idx_arr.push_back(it - pictures.begin());
        }
    }
    uint16_t del_tool = pictures.size() - save_idx_arr.size();
    uint16_t task_size = add_arr.size();
    uint16_t progress = 0, download_count = 0;

    LV_LOG_INFO("[DataManager] PreDownload: %d, PreDelete: %d\n", task_size,
                del_tool);
    if (task_size == 0 && del_tool == 0) {
        return;
    }
    if (task_size > 0) {
        AppBus().publish(BusNotice{BS_EVENT_TYPE_NOTICE_PICTURE_UPDATE_START});
    }
    // 下载图片
    if (!add_arr.empty()) {
        for (auto& pic : add_arr) {
            if (downloadPicture(pic)) {
                download_count++;
                new_all_arr.push_back(std::move(pic));
            } else {
                LV_LOG_INFO(
                    "[DataManager] handleSyncPictureBin downloadPicture "
                    "failed, filename: %s\n",
                    pic.picture_base_info.filename.c_str());
            }
            progress++;
            // 发送进度事件
            AppBus().publish(BusNoticeValueInt{
                BS_EVENT_TYPE_POINTER_PICTURE_UPDATE_ING, progress});
        }
    }
    // 已存在的添加进去
    for (uint16_t i = 0; i < save_idx_arr.size(); i++) {
        new_all_arr.push_back(std::move(pictures[save_idx_arr[i]]));
    }
    // 不存在的图片初始化
    for (auto& it : pictures) {
        if (!it.filepath.empty()) {
            del_arr.push_back(std::move(it));
        }
    }
    pictures = std::move(new_all_arr);
    AppBus().publish(BusNotice{BS_EVENT_TYPE_NOTICE_PICTURE_UPDATE_END});
    for (auto& d : del_arr) {
        LV_LOG_INFO("delete file: %s", d.filepath.c_str());
        LvLocalFs::GetInstance().deleteFile(d.filepath);
    }
    // 打印统计信息
    LV_LOG_INFO(
        "[DataManager] handleSyncPictureBin download: %d, delete: %d, "
        "new_all: %d\n",
        download_count, del_arr.size(), pictures.size());
    // 更新json内容
    lv_fs_file_t fs;
    lv_fs_res_t ret = lv_fs_open(&fs, FILE_PICTURE_PATH, LV_FS_MODE_WR);
    if (ret != LV_FS_RES_OK) {
        LV_LOG_INFO(
            "[DataManager] handleSyncPictureBin open file failed, "
            "filepath: " FILE_PICTURE_PATH ", ret: %d\n",
            ret);
        return;
    }
    // 写入json内容
    cJSON* root = cJSON_CreateArray();
    for (auto& pic : pictures) {
        cJSON* item = cJSON_CreateObject();
        cJSON_AddStringToObject(item, "filepath", pic.filepath.c_str());
        cJSON_AddStringToObject(item, "alias",
                                pic.picture_base_info.alias.c_str());
        cJSON_AddStringToObject(item, "filesize",
                                pic.picture_base_info.filesize.c_str());
        cJSON_AddStringToObject(item, "filename",
                                pic.picture_base_info.filename.c_str());
        cJSON_AddStringToObject(item, "url", pic.picture_base_info.url.c_str());
        cJSON_AddItemToArray(root, item);
    }
    char* json = cJSON_Print(root);
    uint32_t bw;
    ret = lv_fs_write(&fs, json, lv_strlen(json), &bw);
    if (ret != LV_FS_RES_OK) {
        LV_LOG_INFO(
            "[DataManager] handleSyncPictureBin write file failed, "
            "filepath: " FILE_PICTURE_PATH ", ret: %d\n",
            ret);
        cJSON_Delete(root);
        lv_fs_close(&fs);
        return;
    }
    // 关闭文件
    lv_fs_close(&fs);
    cJSON_Delete(root);
}

void DataManager::InitLoadPicture() {
    pictures.clear();
    // 读取json内容
    lv_fs_file_t fs;
    lv_fs_res_t ret = lv_fs_open(&fs, FILE_PICTURE_PATH, LV_FS_MODE_RD);
    if (ret != LV_FS_RES_OK) {
        LV_LOG_INFO(
            "[DataManager] InitLoadPicture open file failed, "
            "filepath: " FILE_PICTURE_PATH ", ret: %d\n",
            ret);
        return;
    }
    // 读取json内容
    char* json = nullptr;
    uint32_t size;
    lv_fs_seek(&fs, 0, LV_FS_SEEK_END);
    ret = lv_fs_tell(&fs, &size);
    lv_fs_seek(&fs, 0, LV_FS_SEEK_SET);
    if (ret != LV_FS_RES_OK) {
        LV_LOG_INFO(
            "[DataManager] InitLoadPicture tell file failed, "
            "filepath: " FILE_PICTURE_PATH ", ret: %d\n",
            ret);
        lv_fs_close(&fs);
        return;
    }
    if (size > 0) {
        json = (char*)lv_malloc(size + 1);
        if (json) {
            uint32_t br;
            ret = lv_fs_read(&fs, json, size, &br);
            lv_fs_close(&fs);
            if (ret == LV_FS_RES_OK) {
                json[br] = '\0';
            } else {
                LV_LOG_INFO(
                    "[DataManager] InitLoadPicture read file failed, "
                    "filepath: " FILE_PICTURE_PATH ", ret: %d, \n",
                    ret);
                lv_free(json);
                return;
            }
        } else {
            lv_fs_close(&fs);
            LV_LOG_INFO(
                "[DataManager] InitLoadPicture malloc file failed, "
                "filepath: " FILE_PICTURE_PATH "\n");
            return;
        }
    } else {
        lv_fs_close(&fs);
    }
    // 解析json内容
    cJSON* root = cJSON_Parse(json);
    if (root) {
        if (cJSON_IsArray(root)) {
            int count = cJSON_GetArraySize(root);
            for (int i = 0; i < count; i++) {
                cJSON* item = cJSON_GetArrayItem(root, i);
                if (item) {
                    entity_picture_t pic;
                    pic.filepath = getJsonKeyToStr(item, "filepath");
                    pic.picture_base_info.alias =
                        getJsonKeyToStr(item, "alias");
                    pic.picture_base_info.filesize =
                        getJsonKeyToStr(item, "filesize");
                    pic.picture_base_info.filename =
                        getJsonKeyToStr(item, "filename");
                    pictures.push_back(std::move(pic));
                }
            }
        }
        cJSON_Delete(root);
    }
}

msg_remind_t& DataManager::GetRemindInfo() {
    return currentRemind;
}

void DataManager::OnMqttCallback(const std::string& topic,
                                 const std::string& payload) {
    if (topic == "photo/tool/word_every_day") {
        cJSON* root = cJSON_Parse(payload.c_str());
        if (root) {
            wordDay.word = getJsonKeyToStr(root, "word");
            wordDay.form = getJsonKeyToStr(root, "form");
            wordDay.tag = getJsonKeyToStr(root, "tag");
            cJSON_Delete(root);
            AppBus().publish(BusNotice{BS_EVENT_TYPE_NOTICE_MAXIM_UPDATE});
        }
    } else if (topic == "photo/tool/refresh_time") {
        // 收到刷新时间数据
        // todo
    } else if (str_end_with(topic, "msg")) {
        // 收到了文字留言消息  photo/${iotId}/msg
        offlineMessage = std::move(payload);
        AppBus().publish(
            BusNotice{BS_EVENT_TYPE_NOTICE_OFFLINE_MESSAGE_UPDATE});
    } else if (str_end_with(topic, "adcode")) {
        // 收到地理位置数据 photo/${iotId}/adcode
        BsConfig::GetInstance().SetStringValue(BS_CONFIG_KEY_ADCODE, payload);
        // 通知刷新天气
        GetWeatherData(true);
    } else if (str_end_with(topic, "refresh_file")) {
        // 收到刷新文件 photo/{iot_id}/refresh_file
        updatePicture();
    } else if (str_end_with(topic, "fire_remid")) {
        // 收到刷新提醒 photo/{iot_id}/fire_remid
        cJSON* root = cJSON_Parse(payload.c_str());
        if (root) {
            currentRemind.title = getJsonKeyToStr(root, "title");
            currentRemind.content = getJsonKeyToStr(root, "content");
            currentRemind.type = getJsonKeyToInt(root, "type");
            currentRemind.month = getJsonKeyToInt(root, "month");
            currentRemind.day = getJsonKeyToInt(root, "day");
            currentRemind.hour = getJsonKeyToInt(root, "hour");
            currentRemind.minute = getJsonKeyToInt(root, "minute");
            currentRemind.week = getJsonKeyToStr(root, "week");
            cJSON_Delete(root);
            AppBus().publish(BusNotice{BS_EVENT_TYPE_NOTICE_REMINDER_UPDATE});
        }
    }
}

// ====================== 画廊缓存工具 ======================

std::vector<entity_picture_t>& DataManager::GetPictures() {
    return pictures;
}

// ====================== 画廊缓存工具 ======================

int GalleryManager::totalCount() const {
    return source_ ? static_cast<int>(source_->size()) : 0;
}

int GalleryManager::wrapIndex(int idx, int total) const {
    if (total <= 0)
        return 0;
    int m = idx % total;
    if (m < 0)
        m += total;
    return m;
}

int GalleryManager::clampIndex(int idx, int total) const {
    if (total <= 0)
        return 0;
    if (idx < 0)
        return 0;
    if (idx >= total)
        return total - 1;
    return idx;
}

int GalleryManager::clampBaseNonAnnular(int base, int total) const {
    int maxBase = total - window_size_;
    if (maxBase < 0)
        maxBase = 0;
    if (base < 0)
        base = 0;
    if (base > maxBase)
        base = maxBase;
    return base;
}

int GalleryManager::mapSlotToGlobal(int slot, int base, int total) const {
    if (window_size_ <= 0 || total <= 0)
        return -1;
    if (annular_) {
        return wrapIndex(base + slot, total);
    } else {
        int g = base + slot;
        if (g < 0 || g >= total)
            return -1;
        return g;
    }
}

void GalleryManager::AttachSource(const std::vector<entity_picture_t>* source) {
    source_ = source;
}

void GalleryManager::ConfigureCache(int visible,
                                    int preload_left,
                                    int preload_right,
                                    bool annular) {
    visible_ = visible;
    pre_left_ = preload_left;
    pre_right_ = preload_right;
    annular_ = annular;
    window_size_ = visible_ + pre_left_ + pre_right_;
    imageCaches.resize(window_size_);

    // 初始化窗口围绕当前游标
    int total = totalCount();
    if (total <= 0 || window_size_ <= 0)
        return;
    base_index_ = annular_ ? wrapIndex(cursor_ - pre_left_, total)
                           : clampBaseNonAnnular(cursor_ - pre_left_, total);
    updateWindowByBase(base_index_);
}

void GalleryManager::RefreshConfigCache() {
    imageCaches.clear();
    cursor_ = 0;
    ConfigureCache(visible_, pre_left_, pre_right_, annular_);
}

void GalleryManager::SetCursor(int index) {
    int total = totalCount();
    if (total <= 0 || window_size_ <= 0)
        return;

    cursor_ = annular_ ? wrapIndex(index, total) : clampIndex(index, total);
    int desired_base = annular_
                           ? wrapIndex(cursor_ - pre_left_, total)
                           : clampBaseNonAnnular(cursor_ - pre_left_, total);
    updateWindowByBase(desired_base);
}

IImageBinManage* GalleryManager::GetImageAtRelative(int offset) {
    if (window_size_ <= 0)
        return nullptr;
    int slot = pre_left_ + offset;
    if (slot < 0 || slot >= window_size_)
        return nullptr;
    auto& cache = imageCaches[slot];
    return cache.imageBin.get();
}

entity_picture_t* GalleryManager::GetPictureAtRelative(int offset) {
    if (window_size_ <= 0)
        return nullptr;
    int slot = pre_left_ + offset;
    if (slot < 0 || slot >= window_size_)
        return nullptr;
    auto& cache = imageCaches[slot];
    return cache.picture;
}

void GalleryManager::IncrementCursor() {
    if (!source_) {
        source_ = &DataManager::GetInstance().GetPictures();
    }
    int total = totalCount();
    if (total <= 0 || window_size_ <= 0)
        return;
    if (!annular_ && cursor_ + 1 >= total)
        return;  // 边界
    cursor_ = annular_ ? wrapIndex(cursor_ + 1, total) : cursor_ + 1;
    int desired_base = annular_ ? wrapIndex(base_index_ + 1, total)
                                : clampBaseNonAnnular(base_index_ + 1, total);
    updateWindowByBase(desired_base);
}

void GalleryManager::DecrementCursor() {
    if (!source_) {
        source_ = &DataManager::GetInstance().GetPictures();
    }
    int total = totalCount();
    if (total <= 0 || window_size_ <= 0)
        return;
    if (!annular_ && cursor_ - 1 < 0)
        return;  // 边界
    cursor_ = annular_ ? wrapIndex(cursor_ - 1, total) : cursor_ - 1;
    int desired_base = annular_ ? wrapIndex(base_index_ - 1, total)
                                : clampBaseNonAnnular(base_index_ - 1, total);
    updateWindowByBase(desired_base);
}

void GalleryManager::updateWindowByBase(int new_base) {
    int total = totalCount();
    if (total <= 0 || window_size_ <= 0) {
        imageCaches.clear();
        return;
    }

    // 准备新窗口布局
    std::vector<ImageCache> newCaches;
    newCaches.resize(window_size_);
    std::vector<char> used_old(imageCaches.size(), 0);

    for (int i = 0; i < window_size_; ++i) {
        int g = mapSlotToGlobal(i, new_base, total);
        const entity_picture_t* p = (g >= 0) ? &((*source_)[g]) : nullptr;

        // 尝试重用旧槽位
        int reuse_idx = -1;
        if (p) {
            for (int j = 0; j < static_cast<int>(imageCaches.size()); ++j) {
                if (imageCaches[j].picture == p && !used_old[j]) {
                    reuse_idx = j;
                    break;
                }
            }
        }

        if (reuse_idx >= 0) {
            newCaches[i] = std::move(imageCaches[reuse_idx]);
            used_old[reuse_idx] = 1;
        } else {
            // 创建新缓存或留空
            if (p) {
                newCaches[i].picture = const_cast<entity_picture_t*>(p);
                newCaches[i].imageBin =
                    MakeImageBinForPlatfromFactory(p->filepath.c_str());
            } else {
                newCaches[i].picture = nullptr;
                newCaches[i].imageBin.reset();
            }
        }
    }

    // 释放未被重用的旧槽位
    for (int j = 0; j < static_cast<int>(imageCaches.size()); ++j) {
        if (!used_old[j] && imageCaches[j].imageBin) {
            imageCaches[j].imageBin.reset();
        }
    }

    imageCaches = std::move(newCaches);
    base_index_ = new_base;
    // 更新中心索引为窗口中偏移 pre_left_ 的全局索引
    int center_global = mapSlotToGlobal(pre_left_, base_index_, total);
    if (center_global >= 0) {
        cursor_ = center_global;
    }
}

ViewEventHandling::~ViewEventHandling() {
    widget_msg_caption_ = nullptr;
    AppBus().unsubscribe(sub);
}

void ViewEventHandling::StartListener() {
    sub = AppBus().subscribe<BusNotice>(
        [this](const BusNotice& notice) { _ObserverCallback(notice); },
        ThreadAffinity::MainThread);
}

void ViewEventHandling::_ObserverCallback(const BusNotice& notice) {
    auto event = notice.type;
    if (event == BS_EVENT_TYPE_NOTICE_OFFLINE_MESSAGE_UPDATE) {
        LV_LOG_INFO("===>> BS_EVENT_TYPE_NOTICE_OFFLINE_MESSAGE_UPDATE");
        if (timer_caption_) {
            lv_timer_del(timer_caption_);
            timer_caption_ = nullptr;
        }
        widget_msg_caption_ = std::make_unique<MessageCaption>(
            nullptr, DataManager::GetInstance().GetOfflineMessage(),
            &FontMiddle);
        timer_caption_ = lv_timer_create(
            [](lv_timer_t* timer) {
                lv_timer_delete(timer);
                auto self = static_cast<ViewEventHandling*>(
                    lv_timer_get_user_data(timer));
                if (!self)
                    return;
                self->widget_msg_caption_ = nullptr;
                self->timer_caption_ = nullptr;
            },
            8000, this);
        std::stringstream os;
        os << "收到文字留言内容为: "
           << DataManager::GetInstance().GetOfflineMessage();
        DataManager::GetInstance().SpeechText(os.str());
    } else if (event == BS_EVENT_TYPE_NOTICE_REMINDER_UPDATE) {
        LV_LOG_INFO("===>> BS_EVENT_TYPE_NOTICE_REMINDER_UPDATE");
        auto& remind = DataManager::GetInstance().GetRemindInfo();
        ReminderDialog dialog(nullptr, remind);
        std::stringstream os;
        std::string content = remind.content;
        std::replace(content.begin(), content.end(), '\n', ',');
        os << "收到提醒内容为： " << remind.title << content;
        DataManager::GetInstance().SpeechText(os.str());
    }
}

void ViewEventHandling::StopListener() {
    AppBus().unsubscribe(sub);
    if (timer_caption_) {
        lv_timer_del(timer_caption_);
        timer_caption_ = nullptr;
    }
}
