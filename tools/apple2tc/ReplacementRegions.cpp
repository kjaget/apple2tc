/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "ReplacementRegions.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <set>
#include <stdexcept>

namespace replacement_regions {

namespace {

constexpr uint32_t kLow = 0x0200;
constexpr uint32_t kHigh = 0xC000; // exclusive
constexpr size_t kSpace = 0x10000;

inline bool inRange(uint32_t address) {
  return address >= kLow && address < kHigh;
}

using ByteList = std::vector<std::pair<uint16_t, uint8_t>>;

struct SourceData {
  const SourceRef *ref;
  /// Per generation: sorted by address, one entry per address (last write wins).
  std::vector<ByteList> generations;
};

struct Event {
  uint32_t generation;
  uint16_t writerPC;
  uint32_t bytes;
};

struct Extent {
  uint32_t lo, hi;
};

std::string format(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
std::string format(const char *fmt, ...) {
  char buf[512];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  return buf;
}

// Flatten the segments of every generation into per-generation sorted byte
// lists, restricted to the addresses that take part in inference.
SourceData flatten(const SourceRef &source) {
  SourceData data;
  data.ref = &source;
  data.generations.resize(source.generations.size());
  // Index of an address in the current generation's list; a generation can
  // record up to $BE00 in-range bytes, more than int16_t holds.
  std::vector<uint32_t> stamp(kSpace, 0);
  std::vector<uint32_t> stampGeneration(kSpace, UINT32_MAX);
  for (size_t g = 0; g < source.generations.size(); ++g) {
    ByteList &list = data.generations[g];
    for (const SegmentRef &segment : source.generations[g].segments) {
      for (size_t i = 0; i < segment.size; ++i) {
        const uint32_t address = (uint32_t)segment.addr + i;
        if (!inRange(address))
          continue;
        if (stampGeneration[address] != g) {
          stampGeneration[address] = (uint32_t)g;
          list.emplace_back((uint16_t)address, segment.bytes[i]);
          stamp[address] = (uint32_t)(list.size() - 1);
        } else {
          list[stamp[address]].second = segment.bytes[i];
        }
      }
    }
    std::sort(list.begin(), list.end());
  }
  return data;
}

// Step A (plan 4.3): seeds. Per generation k >= 1, cluster the changed bytes
// (neighbours at most `gap` apart); a cluster with at least `minBytes`
// qualifying bytes - changed bytes that were already recorded in this source
// or are mapped by the base image - is a seed whose extent is the first to the
// last changed byte of the cluster.
void collectSeeds(
    const SourceData &source,
    const BaseImage &base,
    const Options &options,
    std::vector<Extent> &seeds) {
  std::vector<int16_t> cur = base;
  std::vector<bool> recorded(kSpace, false);
  for (size_t g = 0; g < source.generations.size(); ++g) {
    const ByteList &list = source.generations[g];
    if (g) {
      bool open = false;
      uint32_t lo = 0, hi = 0, qualifying = 0;
      auto close = [&] {
        if (open && qualifying >= options.minBytes)
          seeds.push_back({lo, hi});
        open = false;
      };
      for (const auto &[address, value] : list) {
        if (value == cur[address])
          continue;
        const bool qualifies = recorded[address] || base[address] >= 0;
        if (open && address - hi <= options.gap) {
          hi = address;
          qualifying += qualifies;
        } else {
          close();
          open = true;
          lo = hi = address;
          qualifying = qualifies;
        }
      }
      close();
    }
    for (const auto &[address, value] : list) {
      cur[address] = value;
      recorded[address] = true;
    }
  }
}

// Step B (plan 4.3): pool the seeds of every source and merge the ones that
// overlap or are at most `mergeGap` apart. Pooling makes the result
// independent of the order of the sources.
std::vector<Extent> mergeSeeds(std::vector<Extent> seeds, uint32_t mergeGap) {
  std::sort(seeds.begin(), seeds.end(), [](const Extent &a, const Extent &b) {
    return a.lo != b.lo ? a.lo < b.lo : a.hi < b.hi;
  });
  std::vector<Extent> out;
  for (const Extent &seed : seeds) {
    if (!out.empty() && seed.lo <= out.back().hi + mergeGap)
      out.back().hi = std::max(out.back().hi, seed.hi);
    else
      out.push_back(seed);
  }
  return out;
}

// Step C1 (plan 4.3): epochs. For one source and each region, a generation
// k >= 1 is an event when at least `minBytes` bytes of the region qualify:
// executed code of the current epoch is overwritten by a different value, or
// (epoch 0 only) a never-recorded byte of the base image is changed. First
// records inside an epoch >= 1 never count, so gradually arriving evidence
// does not create epochs.
std::vector<std::vector<Event>> findEvents(
    const SourceData &source,
    const BaseImage &base,
    const std::vector<Extent> &regions,
    const Options &options) {
  std::vector<int32_t> regionOfAddress(kSpace, -1);
  for (size_t r = 0; r < regions.size(); ++r)
    for (uint32_t a = regions[r].lo; a <= regions[r].hi; ++a)
      regionOfAddress[a] = (int32_t)r;
  std::vector<int16_t> cur = base;
  std::vector<int32_t> epochOfRecord(kSpace, -1);
  std::vector<uint32_t> epoch(regions.size(), 0);
  std::vector<std::vector<Event>> events(regions.size());
  std::vector<uint32_t> count(regions.size());
  for (size_t g = 0; g < source.generations.size(); ++g) {
    const ByteList &list = source.generations[g];
    std::fill(count.begin(), count.end(), 0);
    if (g) {
      for (const auto &[address, value] : list) {
        const int32_t r = regionOfAddress[address];
        if (r < 0 || value == cur[address])
          continue;
        if (epochOfRecord[address] == (int32_t)epoch[r] ||
            (epoch[r] == 0 && epochOfRecord[address] < 0 && base[address] >= 0))
          ++count[r];
      }
      for (size_t r = 0; r < regions.size(); ++r) {
        if (count[r] >= options.minBytes) {
          ++epoch[r];
          events[r].push_back({(uint32_t)g, source.ref->generations[g].writerPC, count[r]});
        }
      }
    }
    for (const auto &[address, value] : list) {
      const int32_t r = regionOfAddress[address];
      if (r >= 0)
        epochOfRecord[address] = (int32_t)epoch[r];
      cur[address] = value;
    }
  }
  return events;
}

using SourceEvents = std::vector<std::vector<std::vector<Event>>>; // source, region

SourceEvents findAllEvents(
    const std::vector<SourceData> &sources,
    const BaseImage &base,
    const std::vector<Extent> &regions,
    const Options &options) {
  SourceEvents all;
  for (const SourceData &source : sources)
    all.push_back(findEvents(source, base, regions, options));
  return all;
}

// Step D (plan 4.3): drop regions without events, coalesce neighbours whose
// event generations are identical in every source (one replacement), then
// re-run step C1 on the coalesced list.
std::vector<Extent> coalesce(
    const std::vector<Extent> &candidates,
    const SourceEvents &events,
    const Options &options) {
  std::vector<Extent> out;
  std::vector<std::vector<std::vector<uint32_t>>> keys; // region, source, generations
  for (size_t r = 0; r < candidates.size(); ++r) {
    std::vector<std::vector<uint32_t>> key;
    bool any = false;
    for (const auto &perSource : events) {
      std::vector<uint32_t> generations;
      for (const Event &event : perSource[r])
        generations.push_back(event.generation);
      any |= !generations.empty();
      key.push_back(std::move(generations));
    }
    if (!any)
      continue;
    if (!out.empty() && keys.back() == key && candidates[r].lo - out.back().hi <= options.coalesceSpan)
      out.back().hi = candidates[r].hi;
    else {
      out.push_back(candidates[r]);
      keys.push_back(std::move(key));
    }
  }
  return out;
}

// Step C2 (plan 4.3-4.5): per source and region, the epochs with their
// content and folds. A byte first recorded during an epoch is a fold when no
// evidence shows older content of that address ran; it is treated as holding
// that value from the start of the epoch. Folds are never applied to
// generation 0 states (epoch 0 only contributes version content).
struct EpochDraft {
  Epoch epoch;
  std::vector<int16_t> content;
  bool recordedDuring = false;
  std::vector<Fold> folds;
};

std::vector<std::vector<EpochDraft>> buildEpochs(
    const SourceData &source,
    const BaseImage &base,
    const std::vector<Extent> &regions,
    const std::vector<std::vector<Event>> &events) {
  const size_t generationCount = source.generations.size();
  std::vector<int32_t> regionOfAddress(kSpace, -1);
  for (size_t r = 0; r < regions.size(); ++r)
    for (uint32_t a = regions[r].lo; a <= regions[r].hi; ++a)
      regionOfAddress[a] = (int32_t)r;

  // Addresses covered by a first-observed instruction whose bytes all equal
  // the (fully mapped) base image: the base content executed.
  std::vector<bool> baseExecuted(kSpace, false);
  for (const FirstInstructionRef &fi : source.ref->firstInstructions) {
    bool same = fi.size > 0;
    for (unsigned i = 0; i < fi.size && same; ++i) {
      const uint32_t address = (uint32_t)fi.pc + i;
      same = address < kSpace && base[address] >= 0 && base[address] == fi.bytes[i];
    }
    if (same)
      for (unsigned i = 0; i < fi.size; ++i)
        baseExecuted[fi.pc + i] = true;
  }

  std::vector<std::vector<EpochDraft>> drafts(regions.size());
  for (size_t r = 0; r < regions.size(); ++r) {
    drafts[r].emplace_back();
    drafts[r][0].epoch.endGeneration = (uint32_t)generationCount;
  }
  std::vector<size_t> nextEvent(regions.size(), 0);
  std::vector<int16_t> cur = base;
  std::vector<int16_t> everValue(kSpace, -1);
  std::vector<int32_t> lastRecordEpoch(kSpace, -1);

  auto sliceContent = [&](size_t r) {
    std::vector<int16_t> content(cur.begin() + regions[r].lo, cur.begin() + regions[r].hi + 1);
    return content;
  };

  for (size_t g = 0; g < generationCount; ++g) {
    const ByteList &list = source.generations[g];
    std::vector<bool> startsEpoch(regions.size(), false);
    for (size_t r = 0; r < regions.size(); ++r) {
      if (nextEvent[r] < events[r].size() && events[r][nextEvent[r]].generation == g) {
        const Event &event = events[r][nextEvent[r]++];
        EpochDraft draft;
        draft.epoch.startGeneration = (uint32_t)g;
        draft.epoch.endGeneration = (uint32_t)generationCount;
        draft.epoch.writerPC = event.writerPC;
        draft.epoch.eventBytes = event.bytes;
        drafts[r].back().epoch.endGeneration = (uint32_t)g;
        drafts[r].push_back(std::move(draft));
        startsEpoch[r] = true;
      }
    }
    for (const auto &[address, value] : list) {
      const int32_t r = regionOfAddress[address];
      if (r < 0)
        continue;
      EpochDraft &draft = drafts[r].back();
      const int32_t e = (int32_t)drafts[r].size() - 1;
      draft.recordedDuring = true;
      if (!startsEpoch[r] && g) {
        bool fold = lastRecordEpoch[address] != e;
        if (fold && everValue[address] >= 0 && everValue[address] != value)
          fold = false;
        if (fold && everValue[address] < 0 && baseExecuted[address] && base[address] != value)
          fold = false;
        if (fold) {
          // Content is initialised at the epoch start (below); for epoch 0 it
          // is initialised at generation 0, before any later record.
          const size_t index = address - regions[r].lo;
          if (draft.content.size() && draft.content[index] != value) {
            draft.content[index] = value;
            if (e >= 1)
              draft.folds.push_back({draft.epoch.startGeneration, address, value});
          }
        }
      }
      lastRecordEpoch[address] = e;
      everValue[address] = value;
    }
    for (const auto &[address, value] : list)
      cur[address] = value;
    for (size_t r = 0; r < regions.size(); ++r)
      if (g == 0 || startsEpoch[r])
        drafts[r].back().content = sliceContent(r);
  }
  for (size_t r = 0; r < regions.size(); ++r)
    for (EpochDraft &draft : drafts[r])
      draft.epoch.foldCount = (uint32_t)draft.folds.size();

  // Epoch 0 installation evidence is decided by the caller, which needs the
  // later epochs' content; record the first-instruction evidence here.
  for (size_t r = 0; r < regions.size(); ++r) {
    EpochDraft &first = drafts[r][0];
    if (first.recordedDuring)
      continue;
    for (const FirstInstructionRef &fi : source.ref->firstInstructions) {
      if (fi.pc < regions[r].lo || (uint32_t)fi.pc + fi.size - 1 > regions[r].hi || !fi.size)
        continue;
      bool matches = true;
      for (unsigned i = 0; i < fi.size && matches; ++i)
        matches = first.content[fi.pc - regions[r].lo + i] == fi.bytes[i];
      for (size_t e = 1; e < drafts[r].size() && matches; ++e) {
        bool differs = false;
        for (unsigned i = 0; i < fi.size && !differs; ++i) {
          // The last recorded value is the strongest evidence of later content.
          const uint32_t address = (uint32_t)fi.pc + i;
          const int16_t later =
              everValue[address] >= 0 ? everValue[address]
                                      : drafts[r][e].content[address - regions[r].lo];
          differs = later >= 0 && later != fi.bytes[i];
        }
        matches = differs;
      }
      if (matches) {
        first.recordedDuring = true;
        break;
      }
    }
  }
  return drafts;
}

bool compatible(const std::vector<int16_t> &a, const std::vector<int16_t> &b) {
  for (size_t i = 0; i < a.size(); ++i)
    if (a[i] >= 0 && b[i] >= 0 && a[i] != b[i])
      return false;
  return true;
}

} // namespace

uint32_t Plan::versionOf(size_t region, const std::string &source, uint32_t generation) const {
  if (region >= regions.size())
    throw std::out_of_range("replacement region index");
  const auto found = regions[region].epochsBySource.find(source);
  if (found == regions[region].epochsBySource.end())
    return 0;
  for (const Epoch &epoch : found->second)
    if (generation >= epoch.startGeneration && generation < epoch.endGeneration)
      return epoch.version;
  return found->second.empty() ? 0 : found->second.back().version;
}

std::optional<size_t> Plan::regionOf(uint16_t address) const {
  auto it = std::upper_bound(
      regions.begin(), regions.end(), address,
      [](uint16_t a, const Region &region) { return a < region.lo; });
  if (it == regions.begin())
    return std::nullopt;
  --it;
  if (address <= it->hi)
    return (size_t)(it - regions.begin());
  return std::nullopt;
}

Plan infer(const std::vector<SourceRef> &sourceRefs, const BaseImage &base, const Options &options) {
  if (base.size() != kSpace)
    throw std::invalid_argument("base image must have 0x10000 entries");
  Plan plan;

  // Sources are processed in sorted path order.
  std::vector<const SourceRef *> ordered;
  for (const SourceRef &ref : sourceRefs)
    ordered.push_back(&ref);
  std::stable_sort(ordered.begin(), ordered.end(), [](const SourceRef *a, const SourceRef *b) {
    return a->path < b->path;
  });
  std::vector<SourceData> sources;
  for (const SourceRef *ref : ordered)
    sources.push_back(flatten(*ref));

  // Steps A and B.
  std::vector<Extent> seeds;
  for (const SourceData &source : sources)
    collectSeeds(source, base, options, seeds);
  std::vector<Extent> candidates = mergeSeeds(std::move(seeds), options.mergeGap);

  // Steps C1 and D.
  std::vector<Extent> extents =
      coalesce(candidates, findAllEvents(sources, base, candidates, options), options);
  SourceEvents events = findAllEvents(sources, base, extents, options);

  // Region budget: keep the regions with the most event bytes.
  if (extents.size() > options.maxRegions) {
    std::vector<std::pair<uint64_t, size_t>> weight;
    for (size_t r = 0; r < extents.size(); ++r) {
      uint64_t total = 0;
      for (const auto &perSource : events)
        for (const Event &event : perSource[r])
          total += event.bytes;
      weight.emplace_back(total, r);
    }
    std::sort(weight.begin(), weight.end(), [&](const auto &a, const auto &b) {
      return a.first != b.first ? a.first > b.first : extents[a.second].lo < extents[b.second].lo;
    });
    std::set<size_t> keep;
    for (size_t i = 0; i < weight.size(); ++i) {
      if (i < options.maxRegions)
        keep.insert(weight[i].second);
      else
        plan.diagnostics.push_back(format(
            "replacement region $%04X-$%04X dropped: more than %zu regions",
            extents[weight[i].second].lo, extents[weight[i].second].hi, options.maxRegions));
    }
    std::vector<Extent> keptExtents;
    SourceEvents keptEvents(events.size());
    for (size_t r = 0; r < extents.size(); ++r) {
      if (!keep.count(r))
        continue;
      keptExtents.push_back(extents[r]);
      for (size_t s = 0; s < events.size(); ++s)
        keptEvents[s].push_back(std::move(events[s][r]));
    }
    extents = std::move(keptExtents);
    events = std::move(keptEvents);
  }

  // Step C2 and versions.
  std::vector<std::vector<std::vector<EpochDraft>>> drafts; // source, region, epoch
  for (size_t s = 0; s < sources.size(); ++s)
    drafts.push_back(buildEpochs(sources[s], base, extents, events[s]));

  std::vector<size_t> droppedRegions;
  for (size_t r = 0; r < extents.size(); ++r) {
    Region region;
    region.lo = (uint16_t)extents[r].lo;
    region.hi = (uint16_t)extents[r].hi;
    for (size_t s = 0; s < sources.size(); ++s) {
      auto &epochs = region.epochsBySource[sources[s].ref->path];
      for (size_t e = 0; e < drafts[s][r].size(); ++e) {
        EpochDraft &draft = drafts[s][r][e];
        const bool installed = e >= 1 || draft.recordedDuring;
        size_t found = region.versions.size();
        for (size_t v = 0; v < region.versions.size(); ++v) {
          if (region.versions[v].installed == installed &&
              compatible(region.versions[v].content, draft.content)) {
            found = v;
            break;
          }
        }
        if (found == region.versions.size()) {
          Version version;
          version.installed = installed;
          version.content = draft.content;
          region.versions.push_back(std::move(version));
        } else {
          auto &content = region.versions[found].content;
          for (size_t i = 0; i < content.size(); ++i)
            if (content[i] < 0)
              content[i] = draft.content[i];
        }
        region.versions[found].provenance.emplace_back(
            sources[s].ref->path, draft.epoch.startGeneration, draft.epoch.writerPC);
        draft.epoch.version = (uint32_t)found;
        epochs.push_back(draft.epoch);
      }
    }
    if (region.versions.size() > options.maxVersionsPerRegion) {
      plan.diagnostics.push_back(format(
          "replacement region $%04X-$%04X dropped: %zu versions exceed the limit of %zu",
          region.lo, region.hi, region.versions.size(), options.maxVersionsPerRegion));
      droppedRegions.push_back(r);
      continue;
    }
    plan.regions.push_back(std::move(region));
  }
  // Folds of the surviving regions.
  for (size_t s = 0; s < sources.size(); ++s) {
    std::vector<Fold> folds;
    for (size_t r = 0; r < extents.size(); ++r) {
      if (std::find(droppedRegions.begin(), droppedRegions.end(), r) != droppedRegions.end())
        continue;
      for (const EpochDraft &draft : drafts[s][r])
        folds.insert(folds.end(), draft.folds.begin(), draft.folds.end());
    }
    std::sort(folds.begin(), folds.end(), [](const Fold &a, const Fold &b) {
      return a.generation != b.generation ? a.generation < b.generation : a.address < b.address;
    });
    if (!folds.empty())
      plan.foldsBySource[sources[s].ref->path] = std::move(folds);
  }
  return plan;
}

std::string describe(const Plan &plan) {
  std::string out;
  for (const Region &region : plan.regions) {
    out += format("region $%04X-$%04X versions=%zu\n", region.lo, region.hi, region.versions.size());
    for (size_t v = 0; v < region.versions.size(); ++v) {
      const Version &version = region.versions[v];
      size_t known = 0;
      for (int16_t byte : version.content)
        known += byte >= 0;
      out += format("  version %zu %s known=%zu/%zu\n", v,
                    version.installed ? "installed" : "uninstalled", known, version.content.size());
      for (const auto &[path, generation, pc] : version.provenance)
        out += format("    from %s generation %u writer $%04X\n", path.c_str(), generation, pc);
    }
    for (const auto &[path, epochs] : region.epochsBySource)
      for (const Epoch &epoch : epochs)
        out += format("  epoch %s [%u,%u) version %u event_bytes=%u folds=%u writer=$%04X\n",
                      path.c_str(), epoch.startGeneration, epoch.endGeneration, epoch.version,
                      epoch.eventBytes, epoch.foldCount, epoch.writerPC);
  }
  for (const auto &[path, folds] : plan.foldsBySource)
    out += format("folds %s %zu\n", path.c_str(), folds.size());
  for (const std::string &diagnostic : plan.diagnostics)
    out += "diagnostic: " + diagnostic + "\n";
  return out;
}

} // namespace replacement_regions
