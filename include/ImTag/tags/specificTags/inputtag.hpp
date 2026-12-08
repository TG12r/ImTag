#pragma once
#include "ImTag/style/style_resolver.hpp"
#include "ImTag/tags/tag.hpp"
#include <string>
#include <unordered_map>

namespace ImTag {
    class inputTag : public Tag {
    public:
        std::unordered_map<std::string, std::string> attrs;

        inputTag(std::unordered_map<std::string, std::string> &attrs, int l) {
            this->attrs = attrs;
            this->linea = l;
        }

        std::string traducirACpp() override { 
            StyleScopeCode estilos = StyleResolver::construirCodigoEstilo(*this);
            std::string label = attrs.count("label") ? attrs["label"] : "";
            std::string variable = attrs["bind"];
            std::string tipo = attrs.count("type") ? attrs["type"] : "text";
            std::string widget;

            bool esModern = (estiloResuelto.normal.count("widget-style") && estiloResuelto.normal.at("widget-style") == "modern");
            std::string inputLabel = esModern ? ("##inp_" + std::to_string(linea) + "_" + label) : label;
            std::string prefixModern;
            if (esModern && !label.empty()) {
                std::string anchoInp = estiloResuelto.normal.count("width")
                    ? unidadesDeMedida(estiloResuelto.normal.at("width"), false)
                    : "145.0f";
                prefixModern += "ImGui::AlignTextToFramePadding();\n";
                prefixModern += "ImGui::TextUnformatted(\"" + label + "\");\n";
                prefixModern += "ImGui::SameLine();\n";
                prefixModern += "{\n    float __inp_w = " + anchoInp + ";\n";
                prefixModern += "    float __inp_avail = ImGui::GetContentRegionAvail().x;\n";
                prefixModern += "    if (__inp_avail > __inp_w) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + __inp_avail - __inp_w);\n";
                prefixModern += "    ImGui::SetNextItemWidth(__inp_w);\n}\n";
            }

            if (tipo == "int") {
                if (!variable.empty() && variable[0] != '&') variable = "&" + variable;
                widget = "ImGui::InputInt(\"" + inputLabel + "\", " + variable + ");\n";
            } else if (tipo == "float") {
                if (!variable.empty() && variable[0] != '&') variable = "&" + variable;
                widget = "ImGui::InputFloat(\"" + inputLabel + "\", " + variable + ");\n";
            } else {
                // type == "text" (por defecto)
                std::string tamano = attrs.count("size") ? attrs["size"] : "sizeof(" + variable + ")";
                
                std::string flags = "0";
                if (attrs["password"] == "true") flags += " | ImGuiInputTextFlags_Password";
                if (attrs["readOnly"] == "true") flags += " | ImGuiInputTextFlags_ReadOnly";

                if (flags == "0") {
                    widget = "ImGui::InputText(\"" + inputLabel + "\", " + variable + ", " + tamano + ");\n";
                } else {
                    widget = "ImGui::InputText(\"" + inputLabel + "\", " + variable + ", " + tamano + ", " + flags + ");\n";
                }
            }

            return estilos.beforeWidget + prefixModern + widget + estilos.afterWidget;
        }
    };
} // namespace ImTag
