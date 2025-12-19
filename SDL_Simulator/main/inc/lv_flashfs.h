#ifndef LV_FLASHFS_H
#define LV_FLASHFS_H

#include <lvgl.h>
#include <string>

struct mergin_bin_t {
    char item_name[30];
    unsigned long start_address;
    unsigned long end_address;
};

struct mergin_fs_t {
    struct mergin_bin_t* mergin_bin;
    lv_fs_mode_t mode;
    const char* path;
    void* user_data;
};

extern struct mergin_bin_t bin_infos[];
extern size_t bin_infos_len;

class LvFlashFs {
   public:
    static LvFlashFs& GetInstance() {
        static LvFlashFs instance;
        return instance;
    }

    LvFlashFs(const LvFlashFs&) = delete;
    LvFlashFs& operator=(const LvFlashFs&) = delete;

    LvFlashFs() {}

    const std::string& GetLetter() const { return _letter; }

    void InitLVFS(std::string& letter);

   private:
    std::string _letter;
    lv_fs_drv_t s_drv;
};

#endif