/*
 * Copyright (C) 2026 The Android Open Source Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <aidl/android/hardware/light/BnLights.h>

#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace aidl {
namespace android {
namespace hardware {
namespace light {

class Lights : public BnLights {
  public:
    Lights();

    ndk::ScopedAStatus setLightState(int32_t id, const HwLightState& state) override;
    ndk::ScopedAStatus getLights(std::vector<HwLight>* lights) override;

  private:
    static uint32_t rgbToBrightness(uint32_t color);
    static bool isLit(uint32_t color);
    static uint32_t scaleBrightness(uint32_t brightness, uint32_t maxBrightness);

    ndk::ScopedAStatus setBacklight(const HwLightState& state);
    ndk::ScopedAStatus updateNotificationLedLocked();
    void initNotificationLed();

    std::mutex mLock;
    std::vector<HwLight> mLights;
    uint32_t mMaxBacklight = 255;

    std::string mLedBasePath;
    std::string mLedBreathPath;
    uint32_t mLedMaxBrightness = 255;

    HwLightState mAttentionState{};
    HwLightState mNotificationState{};
    HwLightState mBatteryState{};
};

}  // namespace light
}  // namespace hardware
}  // namespace android
}  // namespace aidl
