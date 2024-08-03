/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include "DummyAccessory.h"

#define LOG_TAG "DummyAccessory"

#include <android-base/logging.h>

namespace aidl {
namespace vendor {
namespace lineage {
namespace accessories {

DummyAccessory::DummyAccessory(const AccessoryInfo& accessoryInfo) {
    updateAccessoryInfo([&](AccessoryInfo& info) { info = accessoryInfo; });
}

::ndk::ScopedAStatus DummyAccessory::setEnabled(bool enabled) {
    updateAccessoryInfo([&](AccessoryInfo& accessoryInfo) {
        accessoryInfo.status = enabled ? AccessoryStatus::ENABLED : AccessoryStatus::DISABLED;
    });

    return ::ndk::ScopedAStatus::ok();
}

}  // namespace accessories
}  // namespace lineage
}  // namespace vendor
}  // namespace aidl
