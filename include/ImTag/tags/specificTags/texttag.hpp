#pragma once
#include "ImTag/style/style_resolver.hpp"
#include "ImTag/tags/tag.hpp"
#include <string>
#include <unordered_map>

namespace ImTag {
    class textTag : public Tag {
        public:
            std::string value;

            textTag(std::unordered_map<std::string, std::string> &attrs, int l) {
                this->linea = l;
                this->value = attrs["value"];
            }

            std::string traducirACpp() override { 
                StyleScopeCode estilos = StyleResolver::construirCodigoEstilo(*this, value);
                return estilos.beforeWidget + "ImGui::Text(\"" + value + "\");\n" + estilos.afterWidget;
            }
        };
} // namespace ImTag
