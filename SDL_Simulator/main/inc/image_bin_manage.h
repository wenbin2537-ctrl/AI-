#ifndef __IMAGE_BIN_MANAGE_H__
#define __IMAGE_BIN_MANAGE_H__

#include <lvgl.h>
#include <string>
#include <vector>
#include <memory>

// 非模板接口，便于通过工厂隐藏具体 Allocator 类型
class IImageBinManage {
   public:
    virtual ~IImageBinManage() = default;
    virtual lv_obj_t* CreateImageObj(lv_obj_t* parent) = 0;
    virtual void Release() = 0;
    virtual lv_img_dsc_t* getGetImageDesc() = 0;
};

template <typename AllocatorU8 = std::allocator<uint8_t>>
class ImageBinManage : public IImageBinManage {
   public:
    ImageBinManage(const char *path);
    ~ImageBinManage();

    //不可拷贝
    ImageBinManage(const ImageBinManage &) = delete;
    ImageBinManage &operator=(const ImageBinManage &) = delete;

    lv_obj_t* CreateImageObj(lv_obj_t *parent) override;

    void Release() override;
    
    lv_img_dsc_t* getGetImageDesc() override { return &image_desc; }

    private:
        lv_img_dsc_t image_desc;
        // 修正类型为存储像素数据而不是分配器对象
        std::vector<uint8_t, AllocatorU8> file_data;
};

// 工厂：隐藏具体模板参数，按平台或配置选择 Allocator
std::unique_ptr<IImageBinManage> MakeImageBinForPlatfromFactory(const char* path);

#endif