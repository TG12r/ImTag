#pragma once

#include "ImTag/style/style_resolver.hpp"
#include "ImTag/tags/specificTags/optiontag.hpp"
#include "ImTag/tags/tag.hpp"
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace ImTag {

    class selectTag : public Tag {
    public:
        std::unordered_map<std::string, std::string> attrs;

        selectTag(std::unordered_map<std::string, std::string>& attrs, int l) {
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
            std::string onChange = attrs.count("onChange") ? attrs["onChange"] : "";

            std::vector<std::string> opciones;
            for (const auto& hijo : hijos) {
                auto opt = std::dynamic_pointer_cast<optionTag>(hijo);
                if (opt) {
                    opciones.push_back(opt->label);
                }
            }

            if (opciones.empty()) {
                return estilos.beforeWidget + "if (ImGui::BeginCombo(\"" + label + "\", \"\")) { ImGui::EndCombo(); }\n" + estilos.afterWidget;
            }

            bool esModern = (estiloResuelto.normal.count("widget-style") && estiloResuelto.normal.at("widget-style") == "modern");
            std::string comboLabel = esModern ? ("##sel_" + std::to_string(linea) + "_" + label) : label;

            std::string code = estilos.beforeWidget;
            code += "{\n";
            if (esModern && !label.empty()) {
                std::string anchoCombo = estiloResuelto.normal.count("width")
                    ? unidadesDeMedida(estiloResuelto.normal.at("width"), false)
                    : "145.0f";
                code += "    ImGui::AlignTextToFramePadding();\n";
                code += "    ImGui::TextUnformatted(\"" + label + "\");\n";
                code += "    ImGui::SameLine();\n";
                code += "    float __sel_w = " + anchoCombo + ";\n";
                code += "    float __sel_avail = ImGui::GetContentRegionAvail().x;\n";
                code += "    if (__sel_avail > __sel_w) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + __sel_avail - __sel_w);\n";
                code += "    ImGui::SetNextItemWidth(__sel_w);\n";
            }
            code += "    const char* __imtag_opts[] = { ";
            for (size_t i = 0; i < opciones.size(); ++i) {
                code += "\"" + opciones[i] + "\"";
                if (i + 1 < opciones.size()) code += ", ";
            }
            code += " };\n";
            code += "    int __imtag_cnt = " + std::to_string(opciones.size()) + ";\n";
            code += "    if (" + varName + " < 0 || " + varName + " >= __imtag_cnt) " + varName + " = 0;\n";
            code += "    if (ImGui::BeginCombo(\"" + comboLabel + "\", __imtag_opts[" + varName + "])) {\n";
            code += "        for (int __i = 0; __i < __imtag_cnt; ++__i) {\n";
            code += "            bool __sel = (" + varName + " == __i);\n";
            code += "            if (ImGui::Selectable(__imtag_opts[__i], __sel)) {\n";
            code += "                " + varName + " = __i;\n";
            if (!onChange.empty()) {
                code += "                " + onChange;
                if (onChange.back() != ';') code += ";";
                code += "\n";
            }
            code += "            }\n";
            code += "            if (__sel) ImGui::SetItemDefaultFocus();\n";
            code += "        }\n";
            code += "        ImGui::EndCombo();\n";
            code += "    }\n";
            code += "}\n";
            code += estilos.afterWidget;
            return code;
        }
    };

} // namespace ImTag
