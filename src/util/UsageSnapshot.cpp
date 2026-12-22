#include "UsageSnapshot.h"

#if NEUINK_BATTERY_HISTORY

#include <HalStorage.h>
#include <Logging.h>

#include <cstring>
#include <vector>

#include "util/AppUsage.h"

namespace {
constexpr char kPath[] = "/.crosspoint/usage.bin";
constexpr char kTag[] = "USG";
constexpr uint32_t kMagic = 0x5553474E;  // "USGN"

struct Header {
  uint32_t magic;
  uint16_t historySize;
  uint16_t usageSize;
};
// After the header: the battery graph, the app times and, from after 0.4.3 on, the last long sleep (left out while there is
// none). It is last so a file from before it, and an older firmware reading a newer file, both still work.
}  // namespace

namespace UsageSnapshot {

void save() {
  const size_t usageSize = AppUsage::stateSize();
  std::vector<uint8_t> data(sizeof(Header) + BatteryHistory::kStateSize + usageSize);
  const Header header{kMagic, static_cast<uint16_t>(BatteryHistory::kStateSize), static_cast<uint16_t>(usageSize)};
  memcpy(data.data(), &header, sizeof(header));
  uint8_t history[BatteryHistory::kStateSize];
  // Never overwrite a good file with an empty or garbage copy.
  if (!BatteryHistory::saveState(history) ||
      !AppUsage::saveState(data.data() + sizeof(header) + sizeof(history))) {
    return;
  }
  memcpy(data.data() + sizeof(header), history, sizeof(history));
  uint8_t longSleep[BatteryHistory::kLongSleepStateSize];
  if (BatteryHistory::saveLongSleep(longSleep)) data.insert(data.end(), longSleep, longSleep + sizeof(longSleep));

  HalFile file;
  if (!Storage.openFileForWrite(kTag, kPath, file)) {
    LOG_ERR(kTag, "Cannot write %s", kPath);
    return;
  }
  const size_t written = file.write(data.data(), data.size());
  file.close();
  if (written != data.size()) LOG_ERR(kTag, "Short write to %s", kPath);
}

void restore() {
  HalFile file;
  if (!Storage.exists(kPath) || !Storage.openFileForRead(kTag, kPath, file)) return;
  Header header{};
  std::vector<uint8_t> data(AppUsage::stateSize());
  uint8_t history[BatteryHistory::kStateSize];
  const bool historyOk = file.read(&header, sizeof(header)) == static_cast<int>(sizeof(header)) &&
                         header.magic == kMagic && header.historySize == sizeof(history) &&
                         file.read(history, sizeof(history)) == static_cast<int>(sizeof(history));
  // The app times' layout changes when apps get slots: then only they start over, the battery graph stays.
  const bool usageOk = historyOk && header.usageSize == data.size() &&
                       file.read(data.data(), data.size()) == static_cast<int>(data.size());
  uint8_t longSleep[BatteryHistory::kLongSleepStateSize];
  const bool longSleepOk = historyOk && file.seekSet(sizeof(header) + sizeof(history) + header.usageSize) &&
                           file.read(longSleep, sizeof(longSleep)) == static_cast<int>(sizeof(longSleep));
  file.close();
  if (!historyOk) return;  // another firmware's layout: start over
  BatteryHistory::restoreState(history);
  if (longSleepOk) BatteryHistory::restoreLongSleep(longSleep);
  if (usageOk) AppUsage::restoreState(data.data());
}

}  // namespace UsageSnapshot
#endif
