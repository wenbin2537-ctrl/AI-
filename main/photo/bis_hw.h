#ifndef BIS_HW_H_
#define BIS_HW_H_

#include <driver/i2c_master.h>
#include <string>
#include "adc_battery_monitor.h"

class Sht40Sensor;
class Max17048Sensor;

typedef struct {
    float voltage; //电压
    float percent; //电池电量百分比
    bool  is_charging; //是否在充电
    bool is_discharging; //是否在放电
} battery_info_t;


typedef struct {
    float temperature; //温度，单位摄氏度
    float humidity;    //湿度，单位百分比
} env_info_t;

typedef std::function<void(void)> PoserOffCallback;

class BisHw {
public:
    static BisHw& GetInstance() {
        static BisHw instance;
        return instance;
    }

    void Init(i2c_master_bus_handle_t i2c_bus, AdcBatteryMonitor* battery_monitor);

    void GetBatteryInfo(battery_info_t* info);
    void GetBatteryInfoCache(battery_info_t* info);

    void OnBatterPowerChange(bool state);

    void GetEnvInfo(env_info_t* info);
    void GetEnvInfoCache(env_info_t* info);

    void OnPowerOff(PoserOffCallback callback) {
        //注册关机回调
        power_off_callback_ = std::move(callback);
    };

    void PowerOff() {
        //执行关机回调
        if (power_off_callback_) {
            power_off_callback_();
        }
    }

private:
    BisHw() = default;
    ~BisHw();
    i2c_master_bus_handle_t i2c_bus_ = nullptr;
    AdcBatteryMonitor* battery_monitor_ = nullptr;
    Sht40Sensor* sht40_ = nullptr;
    bool batter_power_state_ = false; //是否插入外部电源
    PoserOffCallback power_off_callback_ = nullptr;
    env_info_t cache_env_info_ = {0.0f, 0.0f};
    battery_info_t cache_battery_info_ = {0.0f, 0.0f, false, false};
};



class Sht40Sensor {
public:
    Sht40Sensor(i2c_master_bus_handle_t i2c_bus);
    ~Sht40Sensor();

    bool ReadData(float* temperature, float* humidity);

private:
    static constexpr uint8_t SHT40_I2C_ADDR = 0x44;
    i2c_master_bus_handle_t i2c_bus_ = nullptr;
    i2c_master_dev_handle_t device_ = nullptr;
};

#endif