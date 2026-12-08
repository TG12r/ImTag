#pragma once

#include "ImTag/tags/tag.hpp"
#include <string>
#include <unordered_map>

namespace ImTag {

    class optionTag : public Tag {
    public:
        std::string label;

        optionTag(std::unordered_map<std::string, std::string>& attrs, int l) {
            this->linea = l;
            this->label = attrs["label"];
        }

        bool requiereContextoViewport() const override { return false; }

        std::string traducirACpp() override {
            return "";
        }
    };

} // namespace ImTag
