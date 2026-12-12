/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include <aidl/vendor/lineage/accessories/Accessory.h>

#define LOG_TAG "Accessory"

#include <android-base/logging.h>

namespace aidl {
namespace vendor {
namespace lineage {
namespace accessories {

::ndk::ScopedAStatus Accessory::getAccessoryInfo(AccessoryInfo* _aidl_return) {
    std::lock_guard<std::mutex> lock(mMutex);
    *_aidl_return = mAccessoryInfo;
    return ::ndk::ScopedAStatus::ok();
}

::ndk::ScopedAStatus Accessory::setCallback(const std::shared_ptr<IAccessoryCallback>& callback) {
    AccessoryInfo accessoryInfo;
    bool sendPendingDataLinkConnectionRequest = false;
    {
        std::lock_guard<std::mutex> lock(mMutex);

        mCallback = callback;

        if (mCallback != nullptr) {
            accessoryInfo = mAccessoryInfo;
            sendPendingDataLinkConnectionRequest = mPendingDataLinkConnectionRequest;
            mPendingDataLinkConnectionRequest = false;
        }
    }

    // Invoke Binder IPC outside the lock
    if (callback != nullptr) {
        // Notify the callback of all the accessory info
        callback->onAccessoryInfoUpdated(accessoryInfo);

        // Honor the pending requests
        if (sendPendingDataLinkConnectionRequest) {
            callback->onRequestDataLinkConnection();
        }
    }

    return ::ndk::ScopedAStatus::ok();
}

::ndk::ScopedAStatus Accessory::setDataLinkStatus(
        const std::optional<DataLinkStatus>& dataLinkStatus) {
    {
        std::lock_guard<std::mutex> lock(mMutex);
        mDataLinkStatus = dataLinkStatus;
    }

    // Invoke subclass hook outside the lock
    onDataLinkStatusUpdated(dataLinkStatus);

    return ::ndk::ScopedAStatus::ok();
}

binder_status_t Accessory::dump(int fd, const char** /*args*/, uint32_t /*numArgs*/) {
    ::ndk::ScopedAStatus ret;

    AccessoryInfo accessoryInfo;
    std::optional<DataLinkStatus> dataLinkStatus;
    {
        std::lock_guard<std::mutex> lock(mMutex);
        accessoryInfo = mAccessoryInfo;
        dataLinkStatus = mDataLinkStatus;
    }

    // Accessory info
    dprintf(fd, "Accessory:\n");
    dprintf(fd, "  id: %s\n", accessoryInfo.id.c_str());
    dprintf(fd, "  type: %d\n", static_cast<int>(accessoryInfo.type));
    dprintf(fd, "  supports toggling: %d\n", accessoryInfo.supportsToggling);
    dprintf(fd, "  status: %d\n", static_cast<int>(accessoryInfo.status));
    if (accessoryInfo.dataLinkInfo.has_value()) {
        dprintf(fd, "  data link type: %d\n", static_cast<int>(accessoryInfo.dataLinkInfo->type));
        dprintf(fd, "  data link ID: %s\n", accessoryInfo.dataLinkInfo->id.c_str());
    }
    dprintf(fd, "  display name: %s\n", accessoryInfo.displayName.c_str());
    if (accessoryInfo.batteryInfo.has_value()) {
        dprintf(fd, "  battery status: %d\n", static_cast<int>(accessoryInfo.batteryInfo->status));
        dprintf(fd, "  battery level: %d\n", accessoryInfo.batteryInfo->levelPercentage);
    }
    dprintf(fd, "  firmware version: %s\n", accessoryInfo.firmwareVersion.value_or("").c_str());

    // Data link status
    dprintf(fd, "  data link connected: %s\n", dataLinkStatus ? "true" : "false");
    if (dataLinkStatus.has_value()) {
        if (dataLinkStatus->displayName.has_value()) {
            dprintf(fd, "  data link display name: %s\n", dataLinkStatus->displayName->c_str());
        }
        if (dataLinkStatus->batteryInfo.has_value()) {
            dprintf(fd, "  data link battery status: %d\n",
                    static_cast<int>(dataLinkStatus->batteryInfo->status));
            dprintf(fd, "  data link battery level: %d\n",
                    dataLinkStatus->batteryInfo->levelPercentage);
        }
        if (dataLinkStatus->firmwareVersion.has_value()) {
            dprintf(fd, "  data link firmware version: %s\n",
                    dataLinkStatus->firmwareVersion->c_str());
        }
    }

    return STATUS_OK;
}

std::optional<DataLinkStatus> Accessory::getDataLinkStatus() const {
    std::lock_guard<std::mutex> lock(mMutex);
    return mDataLinkStatus;
}

void Accessory::onRequestDataLinkConnection() {
    std::shared_ptr<IAccessoryCallback> callback;
    {
        std::lock_guard<std::mutex> lock(mMutex);
        callback = mCallback;
        mPendingDataLinkConnectionRequest = (callback == nullptr);
    }

    if (callback != nullptr) {
        callback->onRequestDataLinkConnection();
    }
}

}  // namespace accessories
}  // namespace lineage
}  // namespace vendor
}  // namespace aidl
