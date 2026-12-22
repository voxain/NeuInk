#include <gtest/gtest.h>

#include <array>
#include <cstring>

#include "BatteryLongSleep.h"

using namespace BatteryLongSleep;

namespace {
constexpr size_t kCount = 288;
constexpr uint32_t kNewest = 5000000;

struct Ring {
  std::array<uint8_t, kCount> levels;
  Ring() { levels.fill(kNoLevel); }
  void set(const uint32_t bucket, const uint8_t level) { levels[bucket % kCount] = level; }
};
}  // namespace

TEST(BatteryLongSleep, KeepsTheLevelsAroundALongGap) {
  Record record{};  // as after a power-on: no valid magic
  Ring ring;
  ring.set(kNewest - 9, 99);
  ring.set(kNewest - 3, 98);  // the newest buckets can be empty
  begin(record, ring.levels.data(), kCount, kNewest);
  EXPECT_FALSE(finished(record));
  note(record, kNewest + 13248, 65);
  ASSERT_TRUE(finished(record));
  EXPECT_EQ(record.fromLevel, 98);
  EXPECT_EQ(record.toLevel, 65);
  EXPECT_EQ(record.toBucket - record.fromBucket, 13251u);
}

TEST(BatteryLongSleep, OnlyTheFirstLevelAfterTheGapCounts) {
  Record record{};
  Ring ring;
  ring.set(kNewest, 98);
  begin(record, ring.levels.data(), kCount, kNewest);
  note(record, kNewest + 1000, 65);
  note(record, kNewest + 1001, 40);
  EXPECT_EQ(record.toLevel, 65);
}

TEST(BatteryLongSleep, AChargeDuringTheGapKeepsTheRecordBefore) {
  Record record{};
  Ring ring;
  ring.set(kNewest, 98);
  begin(record, ring.levels.data(), kCount, kNewest);
  note(record, kNewest + 1000, 65);
  Ring later;
  later.set(kNewest + 1010, 60);
  begin(record, later.levels.data(), kCount, kNewest + 1010);
  note(record, kNewest + 3000, 100);
  EXPECT_EQ(record.fromLevel, 98);
  EXPECT_EQ(record.toLevel, 65);
  note(record, kNewest + 3001, 10);  // the charged gap is over, not waiting for a lower level
  EXPECT_EQ(record.toLevel, 65);
}

TEST(BatteryLongSleep, NothingKnownBeforeTheGapRecordsNothing) {
  Record record{};
  Ring ring;
  begin(record, ring.levels.data(), kCount, kNewest);
  note(record, kNewest + 1000, 65);
  EXPECT_FALSE(finished(record));
}

TEST(BatteryLongSleep, GarbageMemoryIsNoRecord) {
  Record record;
  memset(&record, 0x5A, sizeof(record));
  note(record, kNewest, 50);
  EXPECT_FALSE(finished(record));
}
