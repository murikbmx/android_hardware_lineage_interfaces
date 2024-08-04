/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <aidl/vendor/lineage/accessories/BnAccessory.h>
#include <mutex>

namespace aidl {
namespace vendor {
namespace lineage {
namespace accessories {

/**
 * Base accessory class with helper methods.
 */
class Accessory : public BnAccessory {
  public:
    Accessory() = default;
    Accessory(const Accessory&) = delete;

    ::ndk::ScopedAStatus getAccessoryInfo(AccessoryInfo* _aidl_return) override;
    ::ndk::ScopedAStatus setCallback(
            const ::std::shared_ptr<IAccessoryCallback>& callback) override;
    ::ndk::ScopedAStatus setDataLinkStatus(
            const std::optional<DataLinkStatus>& dataLinkStatus) override;

    binder_status_t dump(int fd, const char** args, uint32_t numArgs) override;

  protected:
    /**
     * Update the accessory information object, then notify the framework.
     *
     * The updater function will be run while holding the data lock.
     *
     * @tparam Fn The updater function type
     * @param updater The updater function
     */
    template <typename Fn>
    void updateAccessoryInfo(Fn&& updater) {
        AccessoryInfo infoCopy;
        std::shared_ptr<IAccessoryCallback> callback;

        {
            std::lock_guard<std::mutex> lock(mMutex);
            updater(mAccessoryInfo);
            infoCopy = mAccessoryInfo;
            callback = mCallback;
        }

        if (callback != nullptr) {
            callback->onAccessoryInfoUpdated(infoCopy);
        }
    }

    /**
     * Call this to ask the framework to connect to the accessory.
     *
     * If the callback isn't set, the request will be cached: The last request will be remembered.
     */
    void onRequestDataLinkConnection();

    /**
     * Get the last data link status value.
     *
     * @return The data link status
     */
    std::optional<DataLinkStatus> getDataLinkStatus() const;

    /**
     * Called when the data link status has been changed.
     *
     * It is optional to override this if the data link mechanism will never be used by this
     * accessory.
     */
    virtual void onDataLinkStatusUpdated(const std::optional<DataLinkStatus>& /*dataLinkStatus*/) {}

  private:
    mutable ::std::mutex mMutex;

    AccessoryInfo mAccessoryInfo;

    ::std::shared_ptr<IAccessoryCallback> mCallback;
    ::std::optional<DataLinkStatus> mDataLinkStatus;

    bool mPendingDataLinkConnectionRequest = false;
};

}  // namespace accessories
}  // namespace lineage
}  // namespace vendor
}  // namespace aidl
