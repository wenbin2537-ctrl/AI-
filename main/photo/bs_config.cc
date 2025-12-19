#include "bs_config.h"
#include <memory>
#include "application.h"
#include "board.h"
#include "settings.h"
#include "bis_hw.h"

namespace {
static std::unique_ptr<Settings> nvs_set = nullptr;
};

BsConfig::BsConfig() {
    nvs_set = std::make_unique<Settings>("bs_config", true);
}

BsConfig::~BsConfig() {
    nvs_set = nullptr;
}

int BsConfig::GetIntValue(const std::string& key) {
    return static_cast<int>(nvs_set->GetInt(key, BS_CONFIG_INT_UNKNOWN));
}

std::string BsConfig::GetStringValue(const std::string& key) {
    return nvs_set->GetString(key, BS_CONFIG_STRING_UNKNOWN);
}

void BsConfig::SetIntValue(const std::string& key, int val) {
    nvs_set->SetInt(key, static_cast<int32_t>(val));
}

void BsConfig::SetStringValue(const std::string& key, const std::string& val) {
    nvs_set->SetString(key, val);
}

void BsConfig::NotifyPowerOff() {
    BisHw::GetInstance().PowerOff();
}

int8_t BsConfig::GetVolume() {
    auto audio_codec = Board::GetInstance().GetAudioCodec();
    if (audio_codec) {
        return static_cast<int8_t>(audio_codec->output_volume());
    }
    return 0;
}

void BsConfig::SetVolume(int8_t volume) {
    auto audio_codec = Board::GetInstance().GetAudioCodec();
    if (audio_codec) {
        audio_codec->SetOutputVolume(volume);
    }
}