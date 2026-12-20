#include "SaveStorage.hpp"

namespace eos::ports {

SaveResult MemorySaveStorage::read(StateBlob &blob) const {
  if (blob_.empty()) {
    return {false, "no saved state"};
  }
  blob = blob_;
  return {true, {}};
}

}  // namespace eos::ports
