#ifndef LV_ALLOCATOR_H
#define LV_ALLOCATOR_H

#include <lvgl.h>
#include <memory>

// LVGL内存分配器
template <typename T>
class LvAllocator {
public:
    using value_type = T;
    
    LvAllocator() = default;
    template <typename U> LvAllocator(const LvAllocator<U>&) {}
    
    T* allocate(std::size_t n) {
        if (n == 0) {
            return nullptr;
        }
        
        // 计算要分配的字节数
        size_t bytes = n * sizeof(T);
        
        void* ptr = lv_malloc(bytes);
        if (!ptr) {
            LV_LOG_ERROR("LVGL内存分配失败:大小: %zu 字节", bytes);
            return nullptr;
        }
        
        // 返回分配的内存指针
        return static_cast<T*>(ptr);
    }
    
    void deallocate(T* p, std::size_t n) {
        if (p != nullptr) {
            lv_free(p);
        }
    }
    
    template <typename U>
    bool operator==(const LvAllocator<U>&) const { return true; }
    
    template <typename U>
    bool operator!=(const LvAllocator<U>&) const { return false; }
};

#endif