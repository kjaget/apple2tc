#pragma once

#include "../state/State.hpp"

namespace eos::services {

enum class RuleError {
  kNone,
  kIllegalPrerequisite,
  kInvalidModuleCount,
  kInvalidAccount,
};

[[nodiscard]] inline RuleError validate_rule_inputs(
    const eos::state::GameState &state) noexcept {
  switch (eos::state::validate(state)) {
    case eos::state::StateError::kInvalidPrerequisite:
      return RuleError::kIllegalPrerequisite;
    case eos::state::StateError::kInvalidModuleCount:
      return RuleError::kInvalidModuleCount;
    case eos::state::StateError::kInvalidPlayerReference:
      return RuleError::kInvalidAccount;
    case eos::state::StateError::kNone:
      return RuleError::kNone;
    default:
      return RuleError::kInvalidAccount;
  }
}

}  // namespace eos::services
