/*
 * Copyright (C) 2026 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef HARDWARE_GOOGLE_CAMERA_HAL_ENTRY_POINTS_H_
#define HARDWARE_GOOGLE_CAMERA_HAL_ENTRY_POINTS_H_

#include <functional>
#include <memory>

#include "camera_provider_hwl.h"
#include "capture_session.h"
#include "process_block.h"

namespace android {
namespace google_camera_hal {

using CreateCameraProviderHwlFunc =
    std::function<std::unique_ptr<CameraProviderHwl>()>;
using CreateCaptureSessionFactoryFunc =
    std::function<std::unique_ptr<ExternalCaptureSessionFactory>()>;
using CreateZslSnapshotProcessBlockFunc =
    std::function<std::unique_ptr<ProcessBlock>(CameraDeviceSessionHwl*)>;

struct EntryPoints {
  CreateCameraProviderHwlFunc create_camera_provider;
  CreateCaptureSessionFactoryFunc create_capture_session_factory;
  CreateZslSnapshotProcessBlockFunc create_zsl_snapshot_process_block;
};

}  // namespace google_camera_hal
}  // namespace android

#endif  // HARDWARE_GOOGLE_CAMERA_HAL_ENTRY_POINTS_H_
