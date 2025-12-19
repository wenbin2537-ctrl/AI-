#ifndef BIS_MQATT_H
#define BIS_MQATT_H

#include <memory>
#include <string>
#include "mqtt.h"

class BisNetworkMqtt {
   public:
    BisNetworkMqtt();
    ~BisNetworkMqtt();

    void Connection(std::string server, int broker_port, std::string client_id);
    void Disconnect();

    /**
     * 通用的发布函数
     */
    void PublishGenerator(const std::string& topic, const std::string& payload);

    void Publish(const std::string& prefix, const std::string& payload);

    const std::string GetLocalMacAddress();

    bool IsConnected();

   private:
    std::unique_ptr<Mqtt> mqtt_ = nullptr;
};

#endif