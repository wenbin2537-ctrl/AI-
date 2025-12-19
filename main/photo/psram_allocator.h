#pragma once

#include <vector>
#include "esp_heap_caps.h"
#include <memory>
#include "esp_err.h"
#include "esp_check.h"


// PSRAM分配器
template <typename T>
class PsramAllocator {
public:
    using value_type = T;
    
    PsramAllocator() = default;
    template <typename U> PsramAllocator(const PsramAllocator<U>&) {}
    
    T* allocate(std::size_t n) {
        if (n == 0) {
            return nullptr;
        }
        
        // 计算要分配的字节数
        size_t bytes = n * sizeof(T);
        
        // 首先尝试使用PSRAM
        void* ptr = heap_caps_malloc(bytes, MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM);
        
        // 如果PSRAM分配失败，尝试内部内存
        if (!ptr) {
            ESP_LOGW("PSRAM", "PSRAM分配失败，大小: %zu 字节，尝试使用内部内存", bytes);
            ptr = heap_caps_malloc(bytes, MALLOC_CAP_8BIT);
            
            // 检查内部内存分配是否成功
            if (!ptr) {
                ESP_LOGE("PSRAM", "内部内存分配也失败，大小: %zu 字节", bytes);
                return nullptr;  // 两次分配都失败，返回nullptr
            }
        }
        
        // 返回分配的内存指针
        return static_cast<T*>(ptr);
    }
    
    void deallocate(T* p, std::size_t n) {
        if (p != nullptr) {
            heap_caps_free(p);
        }
    }
    
    template <typename U>
    bool operator==(const PsramAllocator<U>&) const { return true; }
    
    template <typename U>
    bool operator!=(const PsramAllocator<U>&) const { return false; }
};


namespace esp{
    template <typename T>
    using vector = std::vector<T, PsramAllocator<T>>;
}

// 重定义std命名空间中的分配器
// namespace std {
//     template <typename T>
//     using default_allocator = PsramAllocator<T>;
// }

// 在某个全局头文件或编译选项中定义
// #define vector PsramVector