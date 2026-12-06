/*
 * Copyright (C) 2019 The Android Open Source Project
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

#include "capture_session_utils.h"

#include <utility>
#include <vector>

#include "camera_buffer_allocator_hwl.h"
#include "camera_device_session_hwl.h"
#include "capture_session.h"
#include "entry_points.h"
#include "hal_types.h"
#include "hwl_types.h"

namespace android {
namespace google_camera_hal {

std::unique_ptr<CaptureSession> CreateCaptureSession(
    const StreamConfiguration& stream_config,
    const std::vector<WrapperCaptureSessionEntryFuncs>&
        wrapper_capture_session_entries,
    const std::vector<std::unique_ptr<ExternalCaptureSessionFactory>>&
        external_capture_session_entries,
    const std::vector<CaptureSessionEntryFuncs>& capture_session_entries,
    HwlSessionCallback hwl_session_callback,
    CameraBufferAllocatorHwl* camera_buffer_allocator_hwl,
    CameraDeviceSessionHwl* camera_device_session_hwl,
    std::vector<HalStream>* hal_config,
    CreateZslSnapshotProcessBlockFunc create_zsl_snapshot_process_block,
    ProcessCaptureResultFunc process_capture_result, NotifyFunc notify,
    ProcessBatchCaptureResultFunc process_batch_capture_result,
    NotifyBatchFunc notify_batch,
    NotifyOverridePendingBufferFunc notify_override_pending_buffer) {
  // first pass: check predefined wrapper capture session
  for (const auto& sessionEntry : wrapper_capture_session_entries) {
    if (sessionEntry.IsStreamConfigurationSupported(
            camera_device_session_hwl, stream_config,
            create_zsl_snapshot_process_block)) {
      return sessionEntry.CreateSession(
          stream_config, external_capture_session_entries,
          capture_session_entries, std::move(hwl_session_callback),
          camera_buffer_allocator_hwl, camera_device_session_hwl, hal_config,
          std::move(create_zsl_snapshot_process_block),
          std::move(process_capture_result), std::move(notify));
    }
  }

  // second pass: check loaded external capture sessions
  for (const auto& externalSession : external_capture_session_entries) {
    if (externalSession->IsStreamConfigurationSupported(
            camera_device_session_hwl, stream_config)) {
      return externalSession->CreateSession(
          camera_device_session_hwl, stream_config,
          std::move(process_capture_result), std::move(notify),
          std::move(hwl_session_callback),
          std::move(notify_override_pending_buffer), hal_config,
          camera_buffer_allocator_hwl);
    }
  }

  // third pass: check predefined capture sessions
  for (const auto& sessionEntry : capture_session_entries) {
    if (sessionEntry.IsStreamConfigurationSupported(camera_device_session_hwl,
                                                    stream_config)) {
      return sessionEntry.CreateSession(
          camera_device_session_hwl, stream_config,
          std::move(process_capture_result),
          std::move(process_batch_capture_result), std::move(notify),
          std::move(notify_batch), std::move(hwl_session_callback),
          std::move(notify_override_pending_buffer), hal_config,
          camera_buffer_allocator_hwl);
    }
  }
  return nullptr;
}

}  // namespace google_camera_hal
}  // namespace android
