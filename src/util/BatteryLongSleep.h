#pragma once

#include <cstddef>
#include <cstdint>

// The levels on either side of the last time the reader was away for longer than the battery graph covers, so the
// Battery page can still say what that cost once the graph has nothing left of it. No hardware in here: BatteryHistory
// owns the record and feeds it.
namespace BatteryLongSleep {

constexpr uint32_t kMagic = 0x4C534C31;  // "LSL1"
constexpr uint8_t kNoLevel = 0xFF;

struct Record {
  uint32_t magic;
  // The last finished one; fromLevel is kNoLevel while there is none.
  uint32_t fromBucket;
  uint32_t toBucket;
  // The level before a gap whose first level afterwards has not been read yet.
  uint32_t pendingBucket;
  uint8_t fromLevel;
  uint8_t toLevel;
  uint8_t pendingLevel;
  uint8_t reserved;
};
static_assert(sizeof(Record) == 20, "Record is stored in a file");

inline void reset(Record& record) { record = Record{kMagic, 0, 0, 0, kNoLevel, kNoLevel, kNoLevel, 0}; }

// The graph is about to be emptied after a long gap. `levels` is its ring (index: bucket % count) with `newest` as its
// latest bucket: keeps the latest level in it.
inline void begin(Record& record, const uint8_t* levels, const size_t count, const uint32_t newest) {
  if (record.magic != kMagic) reset(record);
  for (uint32_t back = 0; back < count && back <= newest; ++back) {
    const uint8_t level = levels[(newest - back) % count];
    if (level == kNoLevel) continue;
    record.pendingBucket = newest - back;
    record.pendingLevel = level;
    return;
  }
}

// The gauge was read. The first level after a long gap finishes the record; a rise means the reader was charged
// meanwhile, which says nothing about the drain, so the record before it stays.
inline void note(Record& record, const uint32_t bucket, const uint8_t level) {
  if (record.magic != kMagic || record.pendingLevel == kNoLevel) return;
  if (bucket > record.pendingBucket && level <= record.pendingLevel) {
    record.fromBucket = record.pendingBucket;
    record.toBucket = bucket;
    record.fromLevel = record.pendingLevel;
    record.toLevel = level;
  }
  record.pendingLevel = kNoLevel;
}

inline bool finished(const Record& record) { return record.magic == kMagic && record.fromLevel != kNoLevel; }

}  // namespace BatteryLongSleep
