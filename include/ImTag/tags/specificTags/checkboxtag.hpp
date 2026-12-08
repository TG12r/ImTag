#pragma once
#include "ImTag/style/style_resolver.hpp"
#include "ImTag/style/style_values.hpp"
#include "ImTag/tags/tag.hpp"
#include <string>
#include <unordered_map>

namespace ImTag {
    class checkboxTag : public Tag {
        public:
            std::unordered_map<std::string, std::string> attrs;

            checkboxTag(std::unordered_map<std::string, std::string> &attrs, int l) {
                this->linea = l;
                this->attrs = attrs;
            }

            std::string traducirACpp() override { 
                StyleScopeCode estilos = StyleResolver::construirCodigoEstilo(*this);
                std::string variable = attrs["bind"];
                if (!variable.empty() && variable[0] != '&') {
                    variable = "&" + variable;
                }
                std::string onChange = attrs.count("onChange") ? attrs["onChange"] : "";

                if (estiloResuelto.normal.count("widget-style") && estiloResuelto.normal.at("widget-style") == "modern") {
                    std::string accentCol = estiloResuelto.normal.count("accent-color")
                        ? colorToImU32(estiloResuelto.normal.at("accent-color"))
                        : "ImGui::GetColorU32(ImGuiCol_CheckMark)";
                    std::string boxBg = estiloResuelto.normal.count("background-color")
                        ? colorToImU32(estiloResuelto.normal.at("background-color"))
                        : "ImGui::GetColorU32(ImGuiCol_FrameBg)";
                    std::string borderCol = estiloResuelto.normal.count("border-color")
                        ? colorToImU32(estiloResuelto.normal.at("border-color"))
                        : "IM_COL32(255, 255, 255, 55)";
                    std::string uid = "##chk_" + std::to_string(linea) + "_" + attrs["name"];

                    std::string code = estilos.beforeWidget;
                    code += "{\n";
                    code += "    ImGui::AlignTextToFramePadding();\n";
                    code += "    ImGui::TextUnformatted(\"" + attrs["name"] + "\");\n";
                    code += "    ImGui::SameLine();\n";
                    code += "    float __chk_sz = 18.0f;\n";
                    code += "    float __chk_avail = ImGui::GetContentRegionAvail().x;\n";
                    code += "    if (__chk_avail > __chk_sz) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + __chk_avail - __chk_sz);\n";
                    code += "    ImVec2 __cp = ImGui::GetCursorScreenPos();\n";
                    code += "    __cp.y += (ImGui::GetFrameHeight() - __chk_sz) * 0.5f;\n";
                    code += "    ImGui::SetCursorScreenPos(__cp);\n";
                    code += "    bool __chk_pressed = ImGui::InvisibleButton(\"" + uid + "\", ImVec2(__chk_sz, __chk_sz));\n";
                    code += "    if (__chk_pressed) {\n";
                    code += "        *(" + variable + ") = !(*(" + variable + "));\n";
                    if (!onChange.empty()) {
                        code += "        " + onChange + (onChange.back() != ';' ? ";" : "") + "\n";
                    }
                    code += "    }\n";
                    code += "    ImDrawList* __cdl = ImGui::GetWindowDrawList();\n";
                    code += "    bool __chk_val = *(" + variable + ");\n";
                    code += "    ImU32 __fill = __chk_val ? " + accentCol + " : " + boxBg + ";\n";
                    code += "    __cdl->AddRectFilled(__cp, ImVec2(__cp.x + __chk_sz, __cp.y + __chk_sz), __fill, 5.0f);\n";
                    code += "    __cdl->AddRect(__cp, ImVec2(__cp.x + __chk_sz, __cp.y + __chk_sz), " + borderCol + ", 5.0f, 0, 1.2f);\n";
                    code += "    if (__chk_val) {\n";
                    code += "        ImU32 __tk = IM_COL32(255, 255, 255, 255);\n";
                    code += "        __cdl->AddLine(ImVec2(__cp.x + 4.0f, __cp.y + 9.5f), ImVec2(__cp.x + 7.5f, __cp.y + 13.0f), __tk, 2.0f);\n";
                    code += "        __cdl->AddLine(ImVec2(__cp.x + 7.5f, __cp.y + 13.0f), ImVec2(__cp.x + 14.0f, __cp.y + 5.0f), __tk, 2.0f);\n";
                    code += "    }\n";
                    code += "}\n";
                    code += estilos.afterWidget;
                    return code;
                }

                std::string widget;
                if (onChange.empty()) {
                    widget = "ImGui::Checkbox(\"" + attrs["name"] + "\", " + variable + ");\n";
                } else {
                    widget = "if (ImGui::Checkbox(\"" + attrs["name"] + "\", " + variable + ")) {\n    " + onChange;
                    if (onChange.back() != ';') {
                        widget += ";";
                    }
                    widget += "\n}\n";
                }

                return estilos.beforeWidget + widget + estilos.afterWidget;
            }
        };
} // namespace ImTag
