#include "image_bin_manage.h"
#include "string.h"

#if defined(ESP_PLATFORM)
#include "psram_allocator.h"
#else
#include "lv_allocator.h"
#endif


template <typename AllocatorU8>
ImageBinManage<AllocatorU8>::ImageBinManage(const char* path) {
    // 安全初始化，避免后续使用未初始化数据
    if(strlen(path) == 0) {
        LV_LOG_ERROR("[ImageBinManage] ERROR =====>>> path is empty");
        return;
    }
    image_desc = {};
    lv_image_header_t img_header;
    lv_image_decoder_get_info(path, &img_header);

    lv_fs_file_t file;
    lv_fs_res_t res;
    res = lv_fs_open(&file, path, LV_FS_MODE_RD);
    if (res != LV_FS_RES_OK) {
        LV_LOG_ERROR("lv_fs_open failed for path: %s", path);
        return;
    }

    res = lv_fs_seek(&file, 0, LV_FS_SEEK_END);
    if (res != LV_FS_RES_OK) {
        LV_LOG_ERROR("lv_fs_seek(LV_FS_SEEK_END) failed for path: %s", path);
        lv_fs_close(&file);
        return;
    }

    uint32_t file_size = 0;
    res = lv_fs_tell(&file, &file_size);
    if (res != LV_FS_RES_OK) {
        LV_LOG_ERROR("lv_fs_tell failed for path: %s", path);
        lv_fs_close(&file);
        return;
    }

    if (file_size <= 12) {
        LV_LOG_ERROR("invalid bin file size (%d) for path: %s", (int)file_size, path);
        lv_fs_close(&file);
        return;
    }

    file_data.resize(file_size - 12);

    res = lv_fs_seek(&file, 12, LV_FS_SEEK_SET);
    if (res != LV_FS_RES_OK) {
        LV_LOG_ERROR("lv_fs_seek(set to 12) failed for path: %s", path);
        lv_fs_close(&file);
        return;
    }

    uint32_t read_br = 0;
    // 修正读取长度为实际数据区长度
    res = lv_fs_read(&file, file_data.data(), file_size - 12, &read_br);
    if (res != LV_FS_RES_OK || read_br == 0) {
        LV_LOG_ERROR("lv_fs_read failed or read size 0 for path: %s", path);
        lv_fs_close(&file);
        return;
    }

    lv_fs_close(&file);
    image_desc.header = img_header;
    image_desc.data = file_data.data();
    image_desc.data_size = read_br;
    image_desc.reserved = NULL;
    image_desc.reserved_2 = NULL;
}

template <typename AllocatorU8>
ImageBinManage<AllocatorU8>::~ImageBinManage() {
    LV_LOG_INFO("-----ImageBinManage::~ImageBinManage");
    Release();
}

template <typename AllocatorU8>
lv_obj_t* ImageBinManage<AllocatorU8>::CreateImageObj(lv_obj_t* parent) {
    lv_obj_t* image_obj = lv_img_create(parent);
    lv_img_set_src(image_obj, &image_desc);
    // 显式指定模板参数以确保正确实例化
    // lv_obj_add_event_cb(image_obj, EventDeleteCallback<AllocatorU8>,
    // LV_EVENT_DELETE, this);
    return image_obj;
}

template <typename AllocatorU8>
void ImageBinManage<AllocatorU8>::Release() {
    file_data.clear();
    file_data.shrink_to_fit();
    LV_LOG_INFO("[The image bin cache has been released]");
}

// 显式模板实例化，确保链接阶段可见
template class ImageBinManage<std::allocator<unsigned char>>;


// 工厂实现：按平台或编译选项选择具体 Allocator
std::unique_ptr<IImageBinManage> MakeImageBinForPlatfromFactory(
    const char* path) {
// 默认使用标准分配器；如需按平台替换，在此定义别名
#if defined(ESP_PLATFORM)
    using PlatformAllocatorU8 = PsramAllocator<uint8_t>;
#else
    // using PlatformAllocatorU8 = LvAllocator<uint8_t>;
    using PlatformAllocatorU8 = std::allocator<uint8_t>;
#endif
    return std::unique_ptr<IImageBinManage>(
        new ImageBinManage<PlatformAllocatorU8>(path));
}