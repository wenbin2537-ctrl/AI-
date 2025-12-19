#ifndef SD_STORE_H
#define SD_STORE_H

#include <stdio.h>
#include <string.h>
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/sdmmc_host.h"

#define SD_MOUNT_POINT              "/sdcard"


class SdStore {
public:

    SdStore(const SdStore&) = delete;
    SdStore& operator=(const SdStore&) = delete;

    static SdStore& GetInstance() {
        static SdStore instance;
        return instance;
    }

    void Intialize(gpio_num_t cmd, gpio_num_t clk, gpio_num_t d0, gpio_num_t d1, gpio_num_t d2, gpio_num_t d3, uint8_t width);
    void Mount();
    void Unmount();
    bool IsMounted() const { return mounted_; }

private:
    SdStore();
    ~SdStore();
    bool mounted_;
    sdmmc_card_t* card_;
    sdmmc_host_t host_;
    sdmmc_slot_config_t slot_config_;
    esp_vfs_fat_sdmmc_mount_config_t mount_config_;

};

#endif //SD_STORE_