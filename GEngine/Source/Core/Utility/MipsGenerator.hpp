#pragma once

#include <vector>

namespace GEngine {

class Image;

[[nodiscard]] std::vector<Image> GenerateMips(Image image);

} // namespace GEngine
