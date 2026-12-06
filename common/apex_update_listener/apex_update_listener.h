#pragma once

#include <atomic>
#include <functional>
#include <set>
#include <string>
#include <string_view>
#include <thread>

class ApexUpdateListener {
 private:
  struct Sigil {};

 public:
  // Information extracted from updated /apex/apex-info-list.xml
  struct Info {
    std::string module_name;
    std::string module_path;
    std::string preinstalled_module_path;
    int64_t version_code = 0;
    std::string version_name;
    bool is_factory = false;
    bool is_active = false;

    std::strong_ordering operator<=>(
        const ApexUpdateListener::Info& other) const = default;

    template <typename T>
    friend auto& operator<<(T& stream, const ApexUpdateListener::Info& i) {
      return stream << "{ moduleName: " << i.module_name
                    << ", modulePath: " << i.module_path
                    << ", preinstalledModulePath: " << i.preinstalled_module_path
                    << ", versionCode: " << i.version_code
                    << ", versionName: " << i.version_name
                    << ", i.isFactory: " << i.is_factory
                    << ", i.isActive: " << i.is_active << " }";
    }
    template <typename T>
    friend auto& operator<<(T& stream,
                            const std::set<ApexUpdateListener::Info>& s) {
      stream << "{";
      std::string sep = "";
      for (auto& i : s) {
        stream << sep << i;
        sep = ", ";
      }
      return stream << "}";
    }
  };

  using CallbackFunction =
      std::function<void(const std::set<Info>& last_versions,
                         const std::set<Info>& current_versions)>;

  ApexUpdateListener(Sigil, std::string apex_name,
                     std::string apex_info_list_file_name,
                     CallbackFunction callback, int fd, int wd,
                     std::set<Info> last_info);

  static std::unique_ptr<ApexUpdateListener> Make(
      std::string_view apex_name, CallbackFunction callback,
      bool invoke_with_initial_version = false,
      std::string_view apex_info_list_file_name = "/apex/apex-info-list.xml");

  // We need some cleanup handling
  ~ApexUpdateListener();

 private:
  const std::string apex_name_;
  const std::string apex_info_list_file_name_;
  const CallbackFunction callback_function_;
  std::atomic<bool> running_ = true;
  int file_descriptor_ = -1;
  int watch_descriptor_ = -1;
  std::set<Info> last_info_;
  std::thread thread_;

  void ThreadFunction();
  static std::set<Info> TrySlurpInfo(const std::string& apex_name,
                                     const std::string& apex_info_list_file_name);
};
