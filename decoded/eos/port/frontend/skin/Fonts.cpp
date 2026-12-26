#include "Skin.hpp"

// frontend/skin/data/fonts, written as arrays by frontend/art/embed.cmake.
extern const unsigned char kChakraPetchMedium[];
extern const std::size_t kChakraPetchMediumSize;
extern const unsigned char kChakraPetchSemiBold[];
extern const std::size_t kChakraPetchSemiBoldSize;
extern const unsigned char kSegmentDisplay[];
extern const std::size_t kSegmentDisplaySize;

namespace eos::skin {

void loadFonts() {
  ImFontAtlas *atlas = ImGui::GetIO().Fonts;
  const auto add = [&](const unsigned char *data, std::size_t size) {
    ImFontConfig config;
    config.FontDataOwnedByAtlas = false;
    atlas->AddFontFromMemoryTTF(
        const_cast<unsigned char *>(data), static_cast<int>(size), 0.0f, &config);
  };
  if (atlas->Fonts.empty()) {
    add(kChakraPetchMedium, kChakraPetchMediumSize);
    add(kChakraPetchSemiBold, kChakraPetchSemiBoldSize);
    add(kSegmentDisplay, kSegmentDisplaySize);
  }
  for (const auto face : {Face::kBody, Face::kFigures})
    setFont(face, atlas->Fonts[0], 1.0f, false);
  for (const auto face : {Face::kBold, Face::kHead, Face::kReadout})
    setFont(face, atlas->Fonts[1], 1.0f, false);
  setSegmentFont(atlas->Fonts[2], 0.74f);
}

} // namespace eos::skin
