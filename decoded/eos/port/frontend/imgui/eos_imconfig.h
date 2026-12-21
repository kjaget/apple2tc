// ImGui user configuration for the EOS port (selected by IMGUI_USER_CONFIG).
#pragma once

namespace eos::imgui {
// Throws std::logic_error; lets checks catch an ImGui assertion failure.
[[noreturn]] void assertFailed(const char *expr, const char *file, int line);
} // namespace eos::imgui

#define IM_ASSERT(x) ((x) ? (void)0 : ::eos::imgui::assertFailed(#x, __FILE__, __LINE__))
