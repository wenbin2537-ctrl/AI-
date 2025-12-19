#ifndef LV_LOCALFS_H
#define LV_LOCALFS_H

#include <lvgl.h>
#include <string>

class LvLocalFs {
   public:
    static LvLocalFs& GetInstance() {
        static LvLocalFs instance;
        return instance;
    }

    LvLocalFs(const LvLocalFs&) = delete;
    LvLocalFs& operator=(const LvLocalFs&) = delete;

    LvLocalFs() {}

    /**
     * 删除文件
     */
    bool deleteFile(const std::string& filepath);

    const std::string& GetLetter() const { return _letter; }

    void InitLVFS(std::string& letter);

   private:
    std::string _letter;
    lv_fs_drv_t s_drv;
};

#endif