/*
 * Copyright (C) 2026 The Android Open Source Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "android.hardware.light-service.sanders"

#include "Lights.h"

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/parseint.h>
#include <android-base/strings.h>

#include <algorithm>
#include <chrono>
#include <string>
#include <thread>
#include <unistd.h>

namespace aidl {
namespace android {
namespace hardware {
namespace light {

namespace {

constexpr const char* kBacklightBrightnessPath = "/sys/class/leds/lcd-backlight/brightness";
constexpr const char* kBacklightMaxBrightnessPath = "/sys/class/leds/lcd-backlight/max_brightness";
constexpr const char* kChargingLedBasePath = "/sys/class/leds/charging/";
constexpr const char* kRedLedBasePath = "/sys/class/leds/red/";

constexpr uint32_t kDefaultMaxBrightness = 255;

const std::vector<LightType> kSupportedLights = {
    LightType::BACKLIGHT,
    LightType::BATTERY,
    LightType::NOTIFICATIONS,
    LightType::ATTENTION,
};

void extractRgb(uint32_t color, uint32_t* r, uint32_t* g, uint32_t* b) {
    uint32_t alpha = (color >> 24) & 0xFF;
    uint32_t red = (color >> 16) & 0xFF;
    uint32_t green = (color >> 8) & 0xFF;
    uint32_t blue = color & 0xFF;

    if (alpha > 0 && alpha < 0xFF) {
        red = red * alpha / 0xFF;
        green = green * alpha / 0xFF;
        blue = blue * alpha / 0xFF;
    }

    *r = red;
    *g = green;
    *b = blue;
}

uint32_t readMaxBrightness(const std::string& path) {
    std::string maxStr;
    if (::android::base::ReadFileToString(path, &maxStr)) {
        uint32_t parsed = 0;
        if (::android::base::ParseUint(::android::base::Trim(maxStr), &parsed) && parsed > 0) {
            return parsed;
        }
    }
    return kDefaultMaxBrightness;
}

bool writeIntToFile(const std::string& path, uint32_t value) {
    return ::android::base::WriteStringToFile(std::to_string(value), path);
}

}  // namespace

Lights::Lights() {
    mMaxBacklight = readMaxBrightness(kBacklightMaxBrightnessPath);
    initNotificationLed();

    for (LightType type : kSupportedLights) {
        HwLight light{};
        light.id = static_cast<int32_t>(type);
        light.ordinal = 0;
        light.type = type;
        mLights.push_back(light);
    }
}

void Lights::initNotificationLed() {
    if (access((std::string(kChargingLedBasePath) + "brightness").c_str(), F_OK) == 0) {
        mLedBasePath = kChargingLedBasePath;
    } else if (access((std::string(kRedLedBasePath) + "brightness").c_str(), F_OK) == 0) {
        mLedBasePath = kRedLedBasePath;
    } else {
        return;
    }

    mLedMaxBrightness = readMaxBrightness(mLedBasePath + "max_brightness");

    if (access((mLedBasePath + "breath").c_str(), F_OK) == 0) {
        mLedBreathPath = mLedBasePath + "breath";
    } else if (access((mLedBasePath + "blink").c_str(), F_OK) == 0) {
        mLedBreathPath = mLedBasePath + "blink";
    }

    // Clear any kernel-default trigger (e.g. battery-charging) on startup.
    ::android::base::WriteStringToFile("none", mLedBasePath + "trigger");
    if (!mLedBreathPath.empty()) {
        writeIntToFile(mLedBreathPath, 0);
    }
    writeIntToFile(mLedBasePath + "brightness", 0);
}

uint32_t Lights::rgbToBrightness(uint32_t color) {
    uint32_t r = 0;
    uint32_t g = 0;
    uint32_t b = 0;
    extractRgb(color, &r, &g, &b);
    return ((77 * r) + (150 * g) + (29 * b)) >> 8;
}

bool Lights::isLit(uint32_t color) {
    uint32_t r = 0;
    uint32_t g = 0;
    uint32_t b = 0;
    extractRgb(color, &r, &g, &b);
    return r != 0 || g != 0 || b != 0;
}

uint32_t Lights::scaleBrightness(uint32_t brightness, uint32_t maxBrightness) {
    return brightness * maxBrightness / kDefaultMaxBrightness;
}

ndk::ScopedAStatus Lights::setBacklight(const HwLightState& state) {
    uint32_t brightness = rgbToBrightness(static_cast<uint32_t>(state.color));
    uint32_t scaled = brightness;

    if (mMaxBacklight != kDefaultMaxBrightness) {
        scaled = (brightness * mMaxBacklight + (kDefaultMaxBrightness / 2)) / kDefaultMaxBrightness;
        if (brightness > 0 && scaled == 0) {
            scaled = 1;
        }
        scaled = std::min(scaled, mMaxBacklight);
    }

    if (!writeIntToFile(kBacklightBrightnessPath, scaled)) {
        PLOG(ERROR) << "Failed to write backlight brightness to " << kBacklightBrightnessPath;
        return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
    }

    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Lights::updateNotificationLedLocked() {
    if (mLedBasePath.empty()) {
        return ndk::ScopedAStatus::ok();
    }

    // Follow LineageOS priority: NOTIFICATIONS > ATTENTION > BATTERY > off.
    const HwLightState activeState =
            isLit(static_cast<uint32_t>(mNotificationState.color)) ? mNotificationState
            : isLit(static_cast<uint32_t>(mAttentionState.color))  ? mAttentionState
            : isLit(static_cast<uint32_t>(mBatteryState.color))    ? mBatteryState
                                                                   : HwLightState{};

    const uint32_t color = static_cast<uint32_t>(activeState.color);
    const bool lit = isLit(color);
    uint32_t brightness = lit ? rgbToBrightness(color) : 0;
    if (lit && brightness == 0) {
        brightness = 1;
    }

    // Disable any active trigger/breath before applying the new mode.
    ::android::base::WriteStringToFile("none", mLedBasePath + "trigger");
    if (!mLedBreathPath.empty()) {
        writeIntToFile(mLedBreathPath, 0);
    }

    if (!lit) {
        if (!writeIntToFile(mLedBasePath + "brightness", 0)) {
            PLOG(ERROR) << "Failed to turn off LED at " << mLedBasePath;
            return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
        }
        return ndk::ScopedAStatus::ok();
    }

    switch (activeState.flashMode) {
        case FlashMode::TIMED:
            if (activeState.flashOnMs > 0 && activeState.flashOffMs > 0 &&
                ::android::base::WriteStringToFile("timer", mLedBasePath + "trigger")) {
                using namespace std::chrono_literals;
                bool ok = false;
                for (int retries = 20; retries > 0; --retries) {
                    std::this_thread::sleep_for(2ms);
                    if (!writeIntToFile(mLedBasePath + "delay_off",
                                        static_cast<uint32_t>(activeState.flashOffMs))) {
                        continue;
                    }
                    if (writeIntToFile(mLedBasePath + "delay_on",
                                       static_cast<uint32_t>(activeState.flashOnMs))) {
                        ok = true;
                        break;
                    }
                }
                if (ok) {
                    return ndk::ScopedAStatus::ok();
                }
                ::android::base::WriteStringToFile("none", mLedBasePath + "trigger");
            }
            [[fallthrough]];
        case FlashMode::HARDWARE:
            if (!mLedBreathPath.empty()) {
                if (!writeIntToFile(mLedBreathPath, 1)) {
                    PLOG(ERROR) << "Failed to write breath LED at " << mLedBreathPath;
                    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
                }
                return ndk::ScopedAStatus::ok();
            }
            [[fallthrough]];
        case FlashMode::NONE:
        default: {
            uint32_t scaled = scaleBrightness(brightness, mLedMaxBrightness);
            if (scaled == 0) {
                scaled = 1;
            }
            if (!writeIntToFile(mLedBasePath + "brightness", scaled)) {
                PLOG(ERROR) << "Failed to write LED brightness to " << mLedBasePath;
                return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
            }
            return ndk::ScopedAStatus::ok();
        }
    }
}

ndk::ScopedAStatus Lights::setLightState(int32_t id, const HwLightState& state) {
    LightType type = static_cast<LightType>(id);

    if (type == LightType::BACKLIGHT) {
        std::lock_guard<std::mutex> lock(mLock);
        return setBacklight(state);
    }

    std::lock_guard<std::mutex> lock(mLock);
    switch (type) {
        case LightType::ATTENTION:
            mAttentionState = state;
            break;
        case LightType::NOTIFICATIONS:
            mNotificationState = state;
            break;
        case LightType::BATTERY:
            mBatteryState = state;
            break;
        default:
            return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
    }

    return updateNotificationLedLocked();
}

ndk::ScopedAStatus Lights::getLights(std::vector<HwLight>* lights) {
    if (lights == nullptr) {
        return ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
    }

    *lights = mLights;
    return ndk::ScopedAStatus::ok();
}

}  // namespace light
}  // namespace hardware
}  // namespace android
}  // namespace aidl
