#ifndef EVENT_BUS_H
#define EVENT_BUS_H

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

// 与 LVGL 主线程异步调度对接的回调类型与参数封装
typedef std::function<void(void*)> AsynCallback;

struct AsyncCallbackParams {
    AsynCallback callback;
    void* user_data;
};

void lv_async_custom(AsynCallback callback, void* user_data);

// 指定回调在哪个线程执行
enum class ThreadAffinity {
    AnyThread,  // 回调在当前线程立即执行
    MainThread  // 回调通过 lv_async_custom 切换到主线程执行
};

class EventBus {
   private:
    using TypeKey = std::uintptr_t;
    using RwMutex = std::mutex;

    struct Subscriber {
        uint8_t id;
        ThreadAffinity affinity;
        std::function<void(const void*)> invoker;  // 注册者的回调函数
    };

    struct TypeBucket {
        std::vector<Subscriber> subs;
    };

    struct KV {
        TypeKey key;
        TypeBucket bucket;
    };

    struct Inner {
        RwMutex mtx;
        std::vector<KV> buckets;
        uint8_t next_id = 0;
    };

    struct Observer {
        TypeKey type_key;
        uint8_t id;
    };

   public:
    using Subscription = Observer;

    EventBus();
    ~EventBus();

    // 订阅：按事件类型 T 注册回调
    template <typename T>
    Subscription subscribe(
        std::function<void(const T&)> cb,
        ThreadAffinity affinity = ThreadAffinity::AnyThread) {
        Inner* sp = inner_.get();
        std::unique_lock<RwMutex> lock(sp->mtx);
        auto& bucket = get_or_create_bucket_unlocked(sp, type_key<T>());
        const uint8_t id = ++sp->next_id;
        bucket.subs.push_back(Subscriber{id, affinity, [cb](const void* p) {
                                             cb(*static_cast<const T*>(p));
                                         }});
        return Subscription{type_key<T>(), id};
    }

    void unsubscribe(const Subscription& observer);

    bool checkSubscription(Subscription observer);

    // 发布事件：根据订阅时的线程亲和性决定是否切主线程
    template <typename T>
    void publish(const T& e) {
        Inner* sp = inner_.get();
        std::lock_guard<RwMutex> lock(sp->mtx);
        auto* bucket = find_bucket_unlocked(sp, type_key<T>());
        if (!bucket || bucket->subs.empty())
            return;

        for (const auto& sub : bucket->subs) {
            if (sub.affinity == ThreadAffinity::AnyThread) {
                sub.invoker(&e);
            } else {  // MainThread
                T* copy = new T(e);
                AsynCallback cb = [invoker = sub.invoker, id = sub.id,
                                   key = type_key<T>(), bus = this](void* ptr) {
                    if (bus->checkSubscription(Subscription{key, id})) {
                        invoker(ptr);
                    }
                    delete static_cast<T*>(ptr);
                };
                lv_async_custom(cb, copy);
            }
        }
    }

    // 强制本次派发在主线程执行
    template <typename T>
    void publish_on_main(const T& e) {
        Inner* sp = inner_.get();
        std::lock_guard<RwMutex> lock(sp->mtx);
        auto* bucket = find_bucket_unlocked(sp, type_key<T>());
        if (!bucket || bucket->subs.empty())
            return;

        for (const auto& sub : bucket->subs) {
            T* copy = new T(e);
            AsynCallback cb = [invoker = sub.invoker, id = sub.id,
                               key = type_key<T>(), bus = this](void* ptr) {
                if (bus->checkSubscription(Subscription{key, id})) {
                    invoker(ptr);
                }
                delete static_cast<T*>(ptr);
            };
            lv_async_custom(cb, copy);
        }
    }

    // 清空所有订阅
    void clear();

   private:
    // 在持锁情况下查找或创建桶（适配 vector<KV> 存储）
    static TypeBucket* find_bucket_unlocked(Inner* sp, TypeKey key);
    static TypeBucket& get_or_create_bucket_unlocked(Inner* sp, TypeKey key);

    static bool remove_subscriber_locked(TypeBucket& bucket, uint8_t id);

    std::shared_ptr<Inner> inner_;

    template <typename T>
    struct TypeKeyHolder {
        static inline char tag = 0;  // C++17 inline变量，跨TU唯一地址
    };

    template <typename T>
    static TypeKey type_key() {
        using U = std::decay_t<T>;
        return reinterpret_cast<TypeKey>(&TypeKeyHolder<U>::tag);
    }
};

#endif