#include "sd_store.h"

#include "lv_flashfs.h"
#include "lv_localfs.h"

#define TAG "SdStore"


extern const uint8_t merge_start[] asm("_binary_merge_bin_start");
extern const uint8_t merge_end[] asm("_binary_merge_bin_end");

SdStore::SdStore() {

};

SdStore::~SdStore() {
    if (mounted_) {
        Unmount();
        sdmmc_host_deinit();
    }
}


void SdStore::Intialize(gpio_num_t cmd, gpio_num_t clk, gpio_num_t d0, gpio_num_t d1, gpio_num_t d2, gpio_num_t d3, uint8_t width) {
    if (mounted_) {
        ESP_LOGW(TAG, "SD card already initialized and mounted");
        return;
    }
    host_ = SDMMC_HOST_DEFAULT();
    slot_config_ = SDMMC_SLOT_CONFIG_DEFAULT();
    slot_config_.width = width;
    slot_config_.d0 = d0;
    slot_config_.d1 = d1;
    slot_config_.d2 = d2;
    slot_config_.d3 = d3;
    slot_config_.cmd = cmd;
    slot_config_.clk = clk;
    mount_config_ = {
        .format_if_mount_failed = true,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024
    };
    card_ = nullptr;
    mounted_ = false;
}


void SdStore::Mount() {
    if (mounted_) {
        return;
    }
    esp_err_t ret = esp_vfs_fat_sdmmc_mount(SD_MOUNT_POINT, &host_, &slot_config_, &mount_config_, &card_);
    if (ret != ESP_OK) {
        if (ret == ESP_FAIL) {
            ESP_LOGE(TAG, "Failed to mount filesystem. "
                "If you want the card to be formatted, set format_if_mount_failed = true.");
        }
        else {
            ESP_LOGE(TAG, "Failed to initialize the card (%s). "
                "Make sure SD card lines have pull-up resistors in place.", esp_err_to_name(ret));
        }
        mounted_ = false;
        return;
    }
    mounted_ = true;

    sdmmc_card_print_info(stdout, card_);
    ESP_LOGI(TAG, "SD card mounted at %s", SD_MOUNT_POINT);
}


void SdStore::Unmount() {
    if (!mounted_) {
        return;
    }
    esp_vfs_fat_sdcard_unmount(SD_MOUNT_POINT, card_);
    mounted_ = false;
    ESP_LOGI(TAG, "SD card unmounted");
}





namespace {
    static std::string join_root(const char* rel) {
        std::string root = SD_MOUNT_POINT;
        if (!root.empty() && root.back() != '/' && root.back() != '\\')
            root.push_back('/');
        return root + rel;
    }

    static void* localfs_open(lv_fs_drv_t* drv,
        const char* path,
        lv_fs_mode_t mode) {
        (void) drv;
        const char* fmode = "rb";
        if (mode == LV_FS_MODE_WR)
            fmode = "wb";
        else if (mode == (LV_FS_MODE_WR | LV_FS_MODE_RD))
            fmode = "r+b";
        else if (mode == LV_FS_MODE_RD)
            fmode = "rb";

        //如果path开头是/则去除
        if (path[0] == '/' || path[0] == '\\')
            path++;
        std::string full = join_root(path);
        LV_LOG_INFO("LocalFS: open %s, mode %s", full.c_str(), fmode);

        FILE* fp = fopen(full.c_str(), fmode);
        return fp;  // LVGL treats nullptr as error
    }

    static lv_fs_res_t localfs_close(lv_fs_drv_t* drv, void* file_p) {
        (void) drv;
        FILE* fp = static_cast<FILE*>(file_p);
        if (!fp)
            return LV_FS_RES_INV_PARAM;
        fclose(fp);
        LV_LOG_INFO("LocalFS: close");
        return LV_FS_RES_OK;
    }

    static lv_fs_res_t localfs_read(lv_fs_drv_t* drv,
        void* file_p,
        void* buf,
        uint32_t btr,
        uint32_t* br) {
        (void) drv;
        FILE* fp = static_cast<FILE*>(file_p);
        if (!fp)
            return LV_FS_RES_INV_PARAM;
        size_t r = fread(buf, 1, btr, fp);
        if (br)
            *br = (uint32_t) r;
        if (r == 0 && ferror(fp))
            return LV_FS_RES_FS_ERR;
        //  LV_LOG_INFO("LocalFS: expect read %d, real read %d", btr, r);
        return LV_FS_RES_OK;
    }

    static lv_fs_res_t localfs_write(lv_fs_drv_t* drv,
        void* file_p,
        const void* buf,
        uint32_t btw,
        uint32_t* bw) {
        (void) drv;
        FILE* fp = static_cast<FILE*>(file_p);
        if (!fp)
            return LV_FS_RES_INV_PARAM;
        size_t w = fwrite(buf, 1, btw, fp);
        if (bw)
            *bw = (uint32_t) w;
        if (w == 0 && ferror(fp))
            return LV_FS_RES_FS_ERR;
        return LV_FS_RES_OK;
    }

    static lv_fs_res_t localfs_seek(lv_fs_drv_t* drv,
        void* file_p,
        uint32_t pos,
        lv_fs_whence_t whence) {
        (void) drv;
        FILE* fp = static_cast<FILE*>(file_p);
        if (!fp)
            return LV_FS_RES_INV_PARAM;
        int origin = SEEK_SET;
        switch (whence) {
        case LV_FS_SEEK_SET:
            origin = SEEK_SET;
            break;
        case LV_FS_SEEK_CUR:
            origin = SEEK_CUR;
            break;
        case LV_FS_SEEK_END:
            origin = SEEK_END;
            break;
        default:
            break;
        }
        if (fseek(fp, (long) pos, origin) != 0)
            return LV_FS_RES_FS_ERR;
        // LV_LOG_INFO("LocalFS: expect seek %d, real seek %d", pos, ftell(fp));
        return LV_FS_RES_OK;
    }

    static lv_fs_res_t localfs_tell(lv_fs_drv_t* drv, void* file_p, uint32_t* pos) {
        (void) drv;
        FILE* fp = static_cast<FILE*>(file_p);
        if (!fp || !pos)
            return LV_FS_RES_INV_PARAM;
        long p = ftell(fp);
        if (p < 0)
            return LV_FS_RES_FS_ERR;
        *pos = (uint32_t) p;
        return LV_FS_RES_OK;
    }


    struct mergin_bin_t* find_bin_by_name(char* name) {
        if (name == NULL || strlen(name) == 0) {
            return NULL;
        }
        // Iterate through the array to find the matching name
        for (size_t i = 0; i < bin_infos_len; i++) {
            if (strcmp(bin_infos[i].item_name, name) == 0) {
                return &bin_infos[i];
            }
        }
        return NULL;
    }


    void* bin_open_cb(lv_fs_drv_t* drv, const char* path, lv_fs_mode_t mode) {
        struct mergin_fs_t* fs = (mergin_fs_t*) lv_malloc(sizeof(struct mergin_fs_t));
        if (fs == NULL) {
            return NULL;
        }
        fs->mode = mode;
        fs->path = path;
        fs->mergin_bin = find_bin_by_name(strrchr(path, '/') + 1);
        if (fs->mergin_bin == NULL) {
            LV_LOG_ERROR("ERROR: 错误没有找到BIN文件资源");
            return NULL;
        }
        uint32_t* pos = (uint32_t*) lv_malloc_zeroed(sizeof(uint32_t));
        *pos = 0;
        fs->user_data = pos;
        return fs;
    }

    lv_fs_res_t bin_close_cb(lv_fs_drv_t* drv, void* file_p) {
        struct mergin_fs_t* fs = (struct mergin_fs_t*) file_p;
        if (fs->user_data != NULL) {
            lv_free(fs->user_data);
        }
        lv_free(fs);
        return LV_FS_RES_OK;
    }

    lv_fs_res_t bin_read_cb(lv_fs_drv_t* drv,
        void* file_p,
        void* buf,
        uint32_t btr,
        uint32_t* br) {
        struct mergin_fs_t* fs = (struct mergin_fs_t*) file_p;
        // 计算数据的起始和结束地址
        const uint8_t* data_start = merge_start + fs->mergin_bin->start_address +
            *((uint32_t*) fs->user_data);
        const uint8_t* data_end = data_start + btr;
        // 计算要读取的数据长度
        size_t length = data_end - data_start;
        if (length >
            (fs->mergin_bin->end_address - fs->mergin_bin->start_address)) {
            return LV_FS_RES_UNKNOWN;
        }
        // 复制数据
        memcpy(buf, data_start, length);
        *br = btr;
        return (*br > 0) ? LV_FS_RES_OK : LV_FS_RES_UNKNOWN;  // 返回结果
    }

    lv_fs_res_t bin_seek_cb(lv_fs_drv_t* drv,
        void* file_p,
        uint32_t pos,
        lv_fs_whence_t whence) {
        struct mergin_fs_t* fs = (struct mergin_fs_t*) file_p;
        if (pos > (fs->mergin_bin->end_address - fs->mergin_bin->start_address)) {
            return LV_FS_RES_UNKNOWN;
        }
        if (whence == LV_FS_SEEK_SET) {
            *((uint32_t*) fs->user_data) = pos;
            return LV_FS_RES_OK;
        }
        else if (whence == LV_FS_SEEK_END) {
            uint32_t diff = fs->mergin_bin->end_address - pos;
            if (diff < fs->mergin_bin->start_address) {
                return LV_FS_RES_UNKNOWN;
            }
            *((uint32_t*) fs->user_data) = diff;
            return LV_FS_RES_OK;
        }
        else if (whence == LV_FS_SEEK_CUR) {
            if (*((uint32_t*) fs->user_data) + pos > fs->mergin_bin->end_address) {
                return LV_FS_RES_UNKNOWN;
            }
            *((uint32_t*) fs->user_data) += pos;
            return LV_FS_RES_OK;
        }
        return LV_FS_RES_UNKNOWN;
    }

    lv_fs_res_t bin_tell_cb(lv_fs_drv_t* drv, void* file_p, uint32_t* pos_p) {
        struct mergin_fs_t* fs = (struct mergin_fs_t*) file_p;
        uint32_t pos = *((uint32_t*) fs->user_data);
        *pos_p = pos;
        return *pos_p < fs->mergin_bin->end_address ? LV_FS_RES_OK
            : LV_FS_RES_UNKNOWN;
    }
}  // namespace

static bool localfs_ready(lv_fs_drv_t* drv) {
    (void) drv;
    return true;
}

void LvLocalFs::InitLVFS(std::string& letter) {
    static bool s_registered = false;
    if (s_registered)
        return;

    _letter = letter.empty() ? "S" : letter;

    lv_fs_drv_init(&s_drv);
    s_drv.letter = _letter[0];
    s_drv.open_cb = localfs_open;
    s_drv.close_cb = localfs_close;
    s_drv.read_cb = localfs_read;
    s_drv.write_cb = localfs_write;
    s_drv.seek_cb = localfs_seek;
    s_drv.tell_cb = localfs_tell;
    s_drv.ready_cb = localfs_ready;

    lv_fs_drv_register(&s_drv);
    s_registered = true;
    LV_LOG_USER("LocalFS: registered driver letter=%c, root=%s", s_drv.letter,
        SD_MOUNT_POINT);
}


void LvFlashFs::InitLVFS(std::string& letter) {
    static bool s_registered = false;
    if (s_registered)
        return;
    _letter = letter.empty() ? "F" : letter;

    lv_fs_drv_init(&s_drv);
    s_drv.letter = _letter[0];
    s_drv.open_cb = bin_open_cb;
    s_drv.close_cb = bin_close_cb;
    s_drv.read_cb = bin_read_cb;
    s_drv.seek_cb = bin_seek_cb;
    s_drv.tell_cb = bin_tell_cb;

    lv_fs_drv_register(&s_drv);
    s_registered = true;
    LV_LOG_USER("FlashFS: registered driver letter=%c", s_drv.letter);
}



bool LvLocalFs::deleteFile(const std::string& filepath){
     // 传入的路径具有前缀 S:，需要去掉“S:”前缀
    std::string remove_str = _letter + ":";
    size_t pos = filepath.find(remove_str);
    std::string rel_path =
        (pos == 0) ? filepath.substr(remove_str.length()) : filepath;

    std::string fullpath = join_root(rel_path.c_str());
    return remove(fullpath.c_str()) == 0;
}