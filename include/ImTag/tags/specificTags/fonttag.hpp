#pragma once

#include "ImTag/tags/tag.hpp"
#include "ImTag/utils/unidades.hpp"
#include <string>
#include <unordered_map>

namespace ImTag {

    class fontTag : public Tag {
    public:
        std::unordered_map<std::string, std::string> attrs;

        fontTag(std::unordered_map<std::string, std::string>& attrs, int l) {
            this->attrs = attrs;
            this->linea = l;
        }

        bool requiereContextoViewport() const override { return false; }

        std::string traducirACpp() override {
            std::string size = attrs.count("size") && !attrs["size"].empty()
                ? unidadesDeMedida(attrs["size"], false)
                : "18.0f";

            std::string code = "{\n";
            code += "    ImFontConfig __imtag_font_cfg;\n";
            code += "    __imtag_font_cfg.OversampleH = 3;\n";
            code += "    __imtag_font_cfg.OversampleV = 2;\n";
            code += "    __imtag_font_cfg.PixelSnapH = true;\n";

            if (attrs.count("src") && !attrs["src"].empty()) {
                code += "    ImFont* __imtag_font = ImGui::GetIO().Fonts->AddFontFromFileTTF(\"" + attrs["src"] + "\", " + size + ", &__imtag_font_cfg);\n";
                code += "    if (__imtag_font == nullptr) {\n";
                code += "        __imtag_font = ImGui::GetIO().Fonts->AddFontFromMemoryCompressedTTF(__imtag_inter_data, static_cast<int>(__imtag_inter_size), " + size + ", &__imtag_font_cfg);\n";
                code += "    }\n";
            } else {
                code += "    ImFont* __imtag_font = ImGui::GetIO().Fonts->AddFontFromMemoryCompressedTTF(__imtag_inter_data, static_cast<int>(__imtag_inter_size), " + size + ", &__imtag_font_cfg);\n";
            }

            code += "    if (__imtag_font == nullptr) {\n";
            code += "        ImGui::GetIO().Fonts->AddFontDefault();\n";
            code += "    }\n";
            code += "}\n";
            return code;
        }
    };

} // namespace ImTag
