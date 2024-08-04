/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include <aidl/vendor/lineage/accessories/Accessories.h>

#define LOG_TAG "Accessories"

#include <aidl/vendor/lineage/accessories/Accessory.h>
#include <android-base/logging.h>
#include <algorithm>

namespace aidl {
namespace vendor {
namespace lineage {
namespace accessories {

::ndk::ScopedAStatus Accessories::getAccessories(
        std::vector<std::shared_ptr<IAccessory>>* _aidl_return) {
    std::lock_guard lock(mMutex);

    for (const auto& accessory : mAccessories) {
        _aidl_return->push_back(accessory);
    }

    return ::ndk::ScopedAStatus::ok();
}

::ndk::ScopedAStatus Accessories::setCallback(
        const std::shared_ptr<IAccessoriesCallback>& callback) {
    std::vector<std::shared_ptr<Accessory>> accessories;
    {
        std::lock_guard lock(mMutex);
        mCallback = callback;
        if (mCallback != nullptr) {
            accessories = mAccessories;
        }
    }

    // Send all already-present accessories outside the lock
    if (callback != nullptr) {
        for (const auto& accessory : accessories) {
            callback->onAccessoryAdded(accessory);
        }
    }

    return ::ndk::ScopedAStatus::ok();
}

binder_status_t Accessories::dump(int fd, const char** args, uint32_t numArgs) {
    std::vector<std::shared_ptr<Accessory>> accessories;
    {
        std::lock_guard lock(mMutex);
        accessories = mAccessories;
    }

    dprintf(fd, "Accessories:\n");
    for (const auto& accessory : accessories) {
        accessory->dump(fd, args, numArgs);
    }

    return STATUS_OK;
}

void Accessories::addAccessory(const std::shared_ptr<Accessory>& accessory) {
    if (accessory == nullptr) {
        return;
    }

    std::shared_ptr<IAccessoriesCallback> callback;
    {
        std::lock_guard lock(mMutex);
        if (std::find(mAccessories.begin(), mAccessories.end(), accessory) != mAccessories.end()) {
            return;
        }
        mAccessories.push_back(accessory);
        callback = mCallback;
    }

    if (callback != nullptr) {
        callback->onAccessoryAdded(accessory);
    }
}

void Accessories::removeAccessory(const std::shared_ptr<Accessory>& accessory) {
    if (accessory == nullptr) {
        return;
    }

    std::shared_ptr<IAccessoriesCallback> callback;
    {
        std::lock_guard lock(mMutex);
        auto it = std::remove(mAccessories.begin(), mAccessories.end(), accessory);
        if (it == mAccessories.end()) {
            return;
        }
        mAccessories.erase(it, mAccessories.end());
        callback = mCallback;
    }

    if (callback != nullptr) {
        callback->onAccessoryRemoved(accessory);
    }
}

}  // namespace accessories
}  // namespace lineage
}  // namespace vendor
}  // namespace aidl
