#pragma once

#include "ImTag/style/style_resolver.hpp"
#include "ImTag/tags/tag.hpp"
#include <string>
#include <unordered_map>

namespace ImTag {

    class colorPickerTag : public Tag {
    public:
        std::unordered_map<std::string, std::string> attrs;

        colorPickerTag(std::unordered_map<std::string, std::string>& attrs, int l) {
            this->attrs = attrs;
            this->linea = l;
        }

        std::string traducirACpp() override {
            StyleScopeCode estilos = StyleResolver::construirCodigoEstilo(*this);
            std::string label = attrs.count("label") ? attrs["label"] : "";
            std::string varName = attrs["bind"];
            if (!varName.empty() && varName[0] == '&') {
                varName = varName.substr(1);
            }

            bool sinAlpha = (attrs.count("alpha") && attrs["alpha"] == "false");
            std::string flags = "0";
            if (attrs.count("noInputs") && attrs["noInputs"] == "true") {
                flags += " | ImGuiColorEditFlags_NoInputs";
            }

            bool esModern = (estiloResuelto.normal.count("widget-style") && estiloResuelto.normal.at("widget-style") == "modern");
            std::string colLabel = esModern ? ("##col_" + std::to_string(linea) + "_" + label) : label;
            std::string prefixModern;
            if (esModern && !label.empty()) {
                prefixModern += "ImGui::AlignTextToFramePadding();\n";
                prefixModern += "ImGui::TextUnformatted(\"" + label + "\");\n";
                prefixModern += "ImGui::SameLine();\n";
                prefixModern += "{\n    float __col_w = ImGui::GetFrameHeight();\n";
                prefixModern += "    float __col_avail = ImGui::GetContentRegionAvail().x;\n";
                prefixModern += "    if (__col_avail > __col_w) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + __col_avail - __col_w);\n}\n";
            }

            std::string fn = sinAlpha ? "ImGui::ColorEdit3" : "ImGui::ColorEdit4";
            std::string llamada = fn + "(\"" + colLabel + "\", " + varName + ", " + flags + ")";
            std::string onChange = attrs.count("onChange") ? attrs["onChange"] : "";

            std::string widget;
            if (onChange.empty()) {
                widget = llamada + ";\n";
            } else {
                widget = "if (" + llamada + ") {\n    " + onChange;
                if (onChange.back() != ';') widget += ";";
                widget += "\n}\n";
            }

            return estilos.beforeWidget + prefixModern + widget + estilos.afterWidget;
        }
    };

} // namespace ImTag
