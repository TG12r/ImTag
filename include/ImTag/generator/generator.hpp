#pragma once

#include "ImTag/style/style_types.hpp"
#include "ImTag/tags/tag.hpp"
#include <memory>
#include <string>
#include <vector>

namespace ImTag {

    std::string generarCodigoCpp(
        const std::vector<std::shared_ptr<Tag>>& tags,
        const StyleSheet& styleSheet = {}
    );

} // namespace ImTag
