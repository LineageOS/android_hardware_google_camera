#include "apex_update_listener.h"

#include <log/log.h>
#include <sys/inotify.h>
#include <sys/types.h>
#include <tinyxml2.h>

#include <cstdlib>
#include <memory>
#include <set>
#include <string>
#include <vector>

#undef LOG_TAG
#define LOG_TAG "apex_update_listener"

ApexUpdateListener::ApexUpdateListener(ApexUpdateListener::Sigil,
                                       std::string apex_name,
                                       std::string apex_info_list_file_name,
                                       CallbackFunction callback, int fd,
                                       int wd, std::set<Info> last_info)
    : apex_name_(std::move(apex_name)),
      apex_info_list_file_name_(std::move(apex_info_list_file_name)),
      callback_function_(callback),
      file_descriptor_(fd),
      watch_descriptor_(wd),
      last_info_(std::move(last_info)),
      thread_(&ApexUpdateListener::ThreadFunction, this) {
}

ApexUpdateListener::~ApexUpdateListener() {
  running_ = false;
  if (watch_descriptor_ >= 0) {
    inotify_rm_watch(file_descriptor_, watch_descriptor_);
  }
  if (file_descriptor_ >= 0) {
    close(file_descriptor_);
  }
  if (thread_.joinable()) {
    thread_.join();
  }
}
std::unique_ptr<ApexUpdateListener> ApexUpdateListener::Make(
    std::string_view apex_name, CallbackFunction callback,
    bool invoke_with_initial_version,
    std::string_view apex_info_list_file_name) {
  int file_descriptor = inotify_init();
  if (file_descriptor < 0) {
    ALOGE("Failed to inotify_init(): %s (%d)", strerror(errno), errno);
    return nullptr;
  }
  std::string apex_info_list_file_name_s(apex_info_list_file_name);
  int watch_descriptor =
      inotify_add_watch(file_descriptor, apex_info_list_file_name_s.c_str(),
                        IN_MODIFY | IN_CREATE | IN_DELETE);
  if (watch_descriptor < 0) {
    ALOGE("Failed to inotify_add_watch(%s): %s (%d)",
          apex_info_list_file_name_s.c_str(), strerror(errno), errno);
    close(file_descriptor);
    return nullptr;
  }
  if (!callback) {
    ALOGE("Called with null callback");
    return nullptr;
  }
  std::string apex_name_s(apex_name);
  std::set<Info> last_info =
      TrySlurpInfo(apex_name_s, apex_info_list_file_name_s);
  if (last_info.empty()) {
    ALOGE("File %s did not have any information about %s",
          apex_info_list_file_name_s.c_str(), apex_name_s.c_str());
    return nullptr;
  }
  if (invoke_with_initial_version) {
    callback({}, last_info);
  }

  return std::make_unique<ApexUpdateListener>(
      Sigil{}, std::move(apex_name_s), std::move(apex_info_list_file_name_s),
      callback, file_descriptor, watch_descriptor, std::move(last_info));
}

std::set<ApexUpdateListener::Info> ApexUpdateListener::TrySlurpInfo(
    const std::string& apex_name, const std::string& apex_info_list_file_name) {
  constexpr std::string_view kTrue = "true";
  tinyxml2::XMLDocument xml_doc;
  tinyxml2::XMLError status = xml_doc.LoadFile(apex_info_list_file_name.c_str());
  if (status != tinyxml2::XML_SUCCESS) {
    ALOGE("XML parsing failed: %d", status);
    return {};
  }
  tinyxml2::XMLElement* apex_info_list =
      xml_doc.FirstChildElement("apex-info-list");
  if (!apex_info_list) {
    ALOGE("XML did not contain apex-info-list");
    return {};
  }
  std::set<ApexUpdateListener::Info> ret;
  for (tinyxml2::XMLElement* apex_info =
           apex_info_list->FirstChildElement("apex-info");
       apex_info != nullptr;
       apex_info = apex_info->NextSiblingElement("apex-info")) {
    // Skip infos where the moduleName attribute doesn't match apex_name.
    if (apex_info->Attribute("moduleName", apex_name.c_str()) == nullptr) {
      continue;
    }

    // Populate info from XML attributes.
    Info info{.module_name = apex_name};
    if (const char* module_path = apex_info->Attribute("modulePath");
        module_path != nullptr) {
      info.module_path = module_path;
    }
    if (const char* preinstalled_module_path =
            apex_info->Attribute("preinstalledModulePath");
        preinstalled_module_path != nullptr) {
      info.preinstalled_module_path = preinstalled_module_path;
    }
    if (const char* version_code = apex_info->Attribute("versionCode");
        version_code != nullptr) {
      info.version_code = std::strtol(version_code, nullptr, 10);
    }
    if (const char* version_name = apex_info->Attribute("versionName");
        version_name != nullptr) {
      info.version_name = version_name;
    }
    if (const char* is_active = apex_info->Attribute("isActive");
        is_active != nullptr) {
      info.is_active = (is_active == kTrue);
    }
    if (const char* is_factory = apex_info->Attribute("isFactory"); is_factory) {
      info.is_factory = (is_factory == kTrue);
    }
    ret.insert(info);
  }
  if (ret.empty()) {
    ALOGE("XML did not contain any apex-info about %s", apex_name.c_str());
  }
  return ret;
}

void ApexUpdateListener::ThreadFunction() {
  // Maximum number of events to read at a time
  constexpr int event_number = 16;
  std::vector<struct inotify_event> events(event_number);
  pthread_setname_np(pthread_self(), "ApexListener");
  do {
    ssize_t length = read(file_descriptor_, events.data(),
                          event_number * sizeof(inotify_event));
    if (length == -EINTR) {
      continue;  // Interrupted by signal, try again
    }
    if (length < 0 || !running_) {
      if (running_) {
        ALOGE("Error reading inotify event from '%s': %s (%d)",
              apex_info_list_file_name_.c_str(), strerror(errno), errno);
      }
      return;
    }

    for (size_t i = 0; i < length / sizeof(inotify_event); i++) {
      struct inotify_event& event = events[i];

      if (event.mask & IN_CREATE) {
        ALOGI("%s created as %s", apex_info_list_file_name_.c_str(),
              (event.mask & IN_ISDIR) ? "directory" : "file");
      } else if (event.mask & IN_DELETE) {
        ALOGI("%s deleted as %s", apex_info_list_file_name_.c_str(),
              (event.mask & IN_ISDIR) ? "directory" : "file");
      } else if (event.mask & IN_MODIFY) {
        ALOGI("%s modified as %s", apex_info_list_file_name_.c_str(),
              (event.mask & IN_ISDIR) ? "directory" : "file");
      }
      // We don't really care how it was updated as long as it wasn't deleted
      if (event.mask & IN_DELETE) {
        continue;
      }
      std::set<Info> info = TrySlurpInfo(apex_name_, apex_info_list_file_name_);
      if (!info.empty() && info != last_info_ && callback_function_) {
        callback_function_(last_info_, info);
        last_info_ = info;
      }
    }
  } while (running_);
}
