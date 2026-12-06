#include "pending_requests_tracker.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace android {
namespace google_camera_hal {
namespace {

using ::testing::AnyOf;
using ::testing::HasSubstr;

}  // namespace

class PendingRequestsTrackerTestPeer {
 public:
  static std::string GenerateDumpString(PendingRequestsTracker* tracker) {
    return tracker->GenerateDumpString();
  }
};

TEST(PendingRequestsTrackerTest, DumpStatusTest) {
  // 1. Setup HAL configured streams
  std::vector<HalStream> hal_configured_streams = {
      {.id = 0, .max_buffers = 10},  // Grouped stream
      {.id = 1, .max_buffers = 10},  // Grouped stream
      {.id = 2, .max_buffers = 10},  // Grouped stream
      {.id = 3, .max_buffers = 10},  // Non-grouped stream
  };

  // 2. Setup grouped streams (streams 1 and 2 grouped under stream 0)
  std::unordered_map<int32_t, int32_t> grouped_stream_id_map = {{1, 0}, {2, 0}};

  std::set<int32_t> hal_buffer_managed_stream_ids = {0, 1, 2, 3};

  // 3. Create the tracker
  auto tracker = PendingRequestsTracker::Create(hal_configured_streams,
                                                grouped_stream_id_map,
                                                hal_buffer_managed_stream_ids);

  ASSERT_NE(tracker, nullptr) << "Failed to create PendingRequestsTracker";

  // 4. Track some acquired buffers
  // Stream 0 and 1 belong to the same group, but WaitAndTrackAcquiredBuffers
  // handles overridden IDs internally
  EXPECT_EQ(tracker->WaitAndTrackAcquiredBuffers(0, 2), OK);
  EXPECT_EQ(tracker->WaitAndTrackAcquiredBuffers(1, 1), OK);
  EXPECT_EQ(tracker->WaitAndTrackAcquiredBuffers(3, 1), OK);

  // 5. Track requested buffers
  CaptureRequest request;
  request.frame_number = 1;
  request.output_buffers.push_back({.stream_id = 0, .buffer_id = 100});
  request.output_buffers.push_back({.stream_id = 2, .buffer_id = 101});
  request.output_buffers.push_back({.stream_id = 3, .buffer_id = 102});

  std::vector<int32_t> first_requested_stream_ids;
  EXPECT_EQ(
      tracker->WaitAndTrackRequestBuffers(request, &first_requested_stream_ids),
      OK);

  // 6. Invoke DumpStatus() to verify execution
  tracker->DumpStatus();

  // 7. Verify the generated dump string specifically
  const std::string dump_str =
      PendingRequestsTrackerTestPeer::GenerateDumpString(tracker.get());

  const size_t pending_acquisition_pos =
      dump_str.find("proactively acquired from the framework:");
  ASSERT_NE(pending_acquisition_pos, std::string::npos);

  const std::string pending_request_str =
      dump_str.substr(0, pending_acquisition_pos);
  const std::string pending_acquisition_str =
      dump_str.substr(pending_acquisition_pos);

  // Check that grouped streams show up properly for pending requests
  EXPECT_THAT(pending_request_str,
              testing::AnyOf(HasSubstr("{0(groups: 1,2): 2}"),
                             HasSubstr("{0(groups: 2,1): 2}")));
  // Check that the non-grouped stream shows up normally for pending requests
  EXPECT_THAT(pending_request_str, HasSubstr("{3: 1}"));

  // Check that grouped streams show up properly for acquired buffers
  EXPECT_THAT(pending_acquisition_str, AnyOf(HasSubstr("{0(groups: 1,2): 3}"),
                                             HasSubstr("{0(groups: 2,1): 3}")));
  // Check that the non-grouped stream shows up normally for acquired buffers
  EXPECT_THAT(pending_acquisition_str, HasSubstr("{3: 1}"));
}

}  // namespace google_camera_hal
}  // namespace android
