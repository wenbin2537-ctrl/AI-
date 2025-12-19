#include "lv_flashfs.h"
#include <cstring>
#include <stdio.h>

namespace {

#ifndef LV_LOCALFS_ROOT_PATH
#define LV_LOCALFS_ROOT_PATH "SDL_Simulator/access"
#endif

#define BIN_DIR LV_LOCALFS_ROOT_PATH "/merge.bin"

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
    struct mergin_fs_t* fs = (struct mergin_fs_t*)lv_malloc(sizeof(struct mergin_fs_t));
    if (fs == NULL) {
        return NULL;
    }
    fs->mode = mode;
    fs->path = path;
    fs->mergin_bin = find_bin_by_name(strrchr(path, '/') + 1);
    if (fs->mergin_bin == NULL) {
        LV_LOG_ERROR("找不到%s文件", fs->path);
        lv_free(fs);
        return NULL;
    }
    fs->user_data = (void*)fopen(BIN_DIR, "rb");
    if (fs->user_data == NULL) {
        LV_LOG_ERROR("找不到%s文件打开失败", BIN_DIR);
        lv_free(fs);
        return NULL;
    }
    fseek((FILE*)fs->user_data, fs->mergin_bin->start_address, SEEK_SET);
    return fs;
}

lv_fs_res_t bin_close_cb(lv_fs_drv_t* drv, void* file_p) {
    struct mergin_fs_t* fs = (struct mergin_fs_t*)file_p;
    if (fs->user_data != NULL) {
        fclose((FILE*)fs->user_data);
    }
    lv_free(fs);
    return LV_FS_RES_OK;
}

lv_fs_res_t bin_read_cb(lv_fs_drv_t* drv,
                        void* file_p,
                        void* buf,
                        uint32_t btr,
                        uint32_t* br) {
    struct mergin_fs_t* fs = (struct mergin_fs_t*)file_p;
    *br = (uint32_t)fread(buf, 1, btr, (FILE*)fs->user_data);
    return (*br > 0) ? LV_FS_RES_OK : LV_FS_RES_UNKNOWN;  // 返回结果
}

lv_fs_res_t bin_seek_cb(lv_fs_drv_t* drv,
                        void* file_p,
                        uint32_t pos,
                        lv_fs_whence_t whence) {
    struct mergin_fs_t* fs = (struct mergin_fs_t*)file_p;
    if (whence == LV_FS_SEEK_SET) {
        return fseek((FILE*)fs->user_data, fs->mergin_bin->start_address + pos,
                     SEEK_SET) != 0
                   ? LV_FS_RES_UNKNOWN
                   : LV_FS_RES_OK;
    } else if (whence == LV_FS_SEEK_END) {
        return fseek((FILE*)fs->user_data, fs->mergin_bin->end_address - pos,
                     SEEK_SET) != 0
                   ? LV_FS_RES_UNKNOWN
                   : LV_FS_RES_OK;
    } else if (whence == LV_FS_SEEK_CUR) {
        return fseek((FILE*)fs->user_data, pos, SEEK_CUR) != 0 ? LV_FS_RES_UNKNOWN
                                                        : LV_FS_RES_OK;
    }
    return LV_FS_RES_UNKNOWN;
}

lv_fs_res_t bin_tell_cb(lv_fs_drv_t* drv, void* file_p, uint32_t* pos_p) {
    struct mergin_fs_t* fs = (struct mergin_fs_t*)file_p;
    long pos = ftell((FILE*)fs->user_data);
    *pos_p = (uint32_t)(pos - (long)fs->mergin_bin->start_address);
    return *pos_p < fs->mergin_bin->end_address ? LV_FS_RES_OK
                                                : LV_FS_RES_UNKNOWN;
}
};  // namespace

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
    LV_LOG_USER("FlashFS: registered driver letter=%c, root=%s", s_drv.letter,
                BIN_DIR);
}
