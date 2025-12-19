#include "event_bus.h"
#include <algorithm>
#include <functional>
#include "lvgl.h"

void lv_async_custom(AsynCallback callback, void* user_data) {
    AsyncCallbackParams* params = new AsyncCallbackParams{callback, user_data};
    lv_async_call(
        [](void* p) {
            auto params = static_cast<AsyncCallbackParams*>(p);
            params->callback(params->user_data);
            delete params;
        },
        params);
}


// === EventBus ===
void EventBus::unsubscribe(const Subscription& observer) {
    Inner* sp = inner_.get();
    std::unique_lock<RwMutex> lock(sp->mtx);
    if (auto* bucket = find_bucket_unlocked(sp, observer.type_key)) {
        remove_subscriber_locked(*bucket, observer.id);
    }
}



bool EventBus::checkSubscription(Subscription observer) {
    Inner* sp = inner_.get();
    std::unique_lock<RwMutex> lock(sp->mtx);
    if (auto* bucket = find_bucket_unlocked(sp, observer.type_key)) {
        for (const auto& sub : bucket->subs) {
            if (sub.id == observer.id) {
                return true;
            }
        }
    }
    return false;
}


// === vector<KV> 适配辅助函数（需在持锁状态下调用） ===
EventBus::TypeBucket* EventBus::find_bucket_unlocked(Inner* sp, TypeKey key) {
    for (auto& kv : sp->buckets) {
        if (kv.key == key) return &kv.bucket;
    }
    return nullptr;
}

EventBus::TypeBucket& EventBus::get_or_create_bucket_unlocked(Inner* sp, TypeKey key) {
    if (auto* b = find_bucket_unlocked(sp, key)) {
        return *b;
    }
    sp->buckets.push_back(KV{key, TypeBucket{}});
    return sp->buckets.back().bucket;
}


// EventBus implementations
EventBus::EventBus() : inner_(std::make_shared<Inner>()) {}

EventBus::~EventBus() = default;

void EventBus::clear() {
    Inner* sp = inner_.get();
    std::unique_lock<EventBus::RwMutex> lock(sp->mtx);
    sp->buckets.clear();
    sp->next_id = 0;
}

bool EventBus::remove_subscriber_locked(TypeBucket& bucket, uint8_t id) {
    auto& v = bucket.subs;
    for (size_t i = 0; i < v.size(); ++i) {
        if (v[i].id == id) {
            if (i + 1 < v.size()) v[i] = std::move(v.back());
            v.pop_back();
            return true;
        }
    }
    return false;
}