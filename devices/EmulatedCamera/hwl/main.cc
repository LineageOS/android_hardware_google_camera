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

#include <cstdlib>
#include <dlfcn.h>
#include <log/log.h>

#include "aidl_service.h"
#include "entry_points.h"

#ifndef LAZY_SERVICE
#define LAZY_SERVICE false
#endif

#ifdef __ANDROID_APEX__
constexpr std::string_view kApexName =
    "com.google.emulated.camera.provider.hal";
#else
constexpr std::string_view kApexName = "";
#endif

int main() {
  android::google_camera_hal::EntryPoints entry_points;
  void* hwl_lib_handle = nullptr;

  // HWL layer implementation path
  constexpr std::string_view kCameraHwlLib = "libgooglecamerahwl_impl.so";

  ALOGI("Loading %s library", kCameraHwlLib.data());
  hwl_lib_handle = dlopen(kCameraHwlLib.data(), RTLD_NOW);

  if (hwl_lib_handle == nullptr) {
    ALOGE("HWL loading %s failed due to error: %s", kCameraHwlLib.data(),
          dlerror());
    return EXIT_FAILURE;
  }

  auto create_hwl =
      reinterpret_cast<android::google_camera_hal::CreateCameraProviderHwl_t>(
          dlsym(hwl_lib_handle, "CreateCameraProviderHwl"));
  if (create_hwl == nullptr) {
    ALOGE("dlsym failed (%s).", kCameraHwlLib.data());
    dlclose(hwl_lib_handle);
    return EXIT_FAILURE;
  }

  entry_points.create_camera_provider = [create_hwl]() {
    return std::unique_ptr<android::google_camera_hal::CameraProviderHwl>(
        create_hwl());
  };

  android::hardware::camera::CameraServiceOptions options = {
      .apex_name = kApexName,
      .is_lazy = LAZY_SERVICE,
      .entry_points = entry_points,
  };

  int result = android::hardware::camera::CameraServiceMain(options);

  if (hwl_lib_handle != nullptr) {
    dlclose(hwl_lib_handle);
  }

  return result;
}
