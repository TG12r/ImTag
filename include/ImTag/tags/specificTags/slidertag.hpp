#pragma once
#include "ImTag/style/style_resolver.hpp"
#include "ImTag/style/style_values.hpp"
#include "ImTag/tags/tag.hpp"
#include <string>
#include <unordered_map>

namespace ImTag {
    class sliderTag : public Tag {
    public:
        std::unordered_map<std::string, std::string> attrs;

        sliderTag(std::unordered_map<std::string, std::string> &attrs, int l) {
            this->attrs = attrs;
            this->linea = l;
        }

        std::string traducirACpp() override { 
            StyleScopeCode estilos = StyleResolver::construirCodigoEstilo(*this);
            std::string label = attrs["label"];
            std::string variable = attrs["bind"];
            
            // Si el usuario no puso '&' delante de la variable, lo añadimos nosotros
            if (!variable.empty() && variable[0] != '&') {
                variable = "&" + variable;
            }

            std::string tipo = attrs.count("type") ? attrs["type"] : "float";
            std::string minVal = attrs.count("min") ? attrs["min"] : (tipo == "int" ? "0" : "0.0f");
            std::string maxVal = attrs.count("max") ? attrs["max"] : (tipo == "int" ? "100" : "1.0f");

            if (estiloResuelto.normal.count("widget-style") && estiloResuelto.normal.at("widget-style") == "modern") {
                std::string accentCol = estiloResuelto.normal.count("accent-color")
                    ? colorToImU32(estiloResuelto.normal.at("accent-color"))
                    : "ImGui::GetColorU32(ImGuiCol_SliderGrab)";
                std::string trackCol = estiloResuelto.normal.count("background-color")
                    ? colorToImU32(estiloResuelto.normal.at("background-color"))
                    : "IM_COL32(60, 65, 85, 220)";
                std::string uid = "##sld_" + std::to_string(linea) + "_" + label;

                std::string code = estilos.beforeWidget;
                code += "{\n";
                code += "    float __s_avail = ImGui::GetContentRegionAvail().x;\n";
                code += "    char __s_valbuf[32];\n";
                if (tipo == "int") {
                    code += "    std::snprintf(__s_valbuf, sizeof(__s_valbuf), \"%d\", *(" + variable + "));\n";
                } else {
                    code += "    std::snprintf(__s_valbuf, sizeof(__s_valbuf), \"%.2f\", static_cast<double>(*(" + variable + ")));\n";
                }
                code += "    ImGui::TextUnformatted(\"" + label + "\");\n";
                code += "    ImGui::SameLine();\n";
                code += "    float __s_tw = ImGui::CalcTextSize(__s_valbuf).x;\n";
                code += "    float __s_cur = ImGui::GetContentRegionAvail().x;\n";
                code += "    if (__s_cur > __s_tw) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + __s_cur - __s_tw);\n";
                code += "    ImGui::TextUnformatted(__s_valbuf);\n";

                code += "    float __track_w = (__s_avail > 40.0f) ? __s_avail : 160.0f;\n";
                code += "    ImVec2 __sp = ImGui::GetCursorScreenPos();\n";
                code += "    ImGui::InvisibleButton(\"" + uid + "\", ImVec2(__track_w, 14.0f));\n";
                code += "    float __s_min = static_cast<float>(" + minVal + ");\n";
                code += "    float __s_max = static_cast<float>(" + maxVal + ");\n";
                code += "    if (ImGui::IsItemActive()) {\n";
                code += "        float __t = (ImGui::GetIO().MousePos.x - __sp.x) / __track_w;\n";
                code += "        if (__t < 0.0f) __t = 0.0f;\n";
                code += "        if (__t > 1.0f) __t = 1.0f;\n";
                if (tipo == "int") {
                    code += "        *(" + variable + ") = static_cast<int>(__s_min + __t * (__s_max - __s_min) + 0.5f);\n";
                } else {
                    code += "        *(" + variable + ") = __s_min + __t * (__s_max - __s_min);\n";
                }
                code += "    }\n";
                code += "    float __norm = (__s_max > __s_min) ? (static_cast<float>(*(" + variable + ")) - __s_min) / (__s_max - __s_min) : 0.0f;\n";
                code += "    if (__norm < 0.0f) __norm = 0.0f;\n";
                code += "    if (__norm > 1.0f) __norm = 1.0f;\n";
                code += "    float __cy = __sp.y + 7.0f;\n";
                code += "    float __kx = __sp.x + __norm * __track_w;\n";
                code += "    ImDrawList* __sdl = ImGui::GetWindowDrawList();\n";
                code += "    __sdl->AddRectFilled(ImVec2(__sp.x, __cy - 2.0f), ImVec2(__sp.x + __track_w, __cy + 2.0f), " + trackCol + ", 2.0f);\n";
                code += "    __sdl->AddRectFilled(ImVec2(__sp.x, __cy - 2.0f), ImVec2(__kx, __cy + 2.0f), " + accentCol + ", 2.0f);\n";
                code += "    __sdl->AddCircleFilled(ImVec2(__kx, __cy), 6.0f, " + accentCol + ");\n";
                code += "    __sdl->AddCircle(ImVec2(__kx, __cy), 6.0f, IM_COL32(255, 255, 255, 190), 0, 1.3f);\n";
                code += "}\n";
                code += estilos.afterWidget;
                return code;
            }

            std::string widget;
            if (tipo == "int") {
                widget = "ImGui::SliderInt(\"" + label + "\", " + variable + ", " + minVal + ", " + maxVal + ");\n";
            } else {
                widget = "ImGui::SliderFloat(\"" + label + "\", " + variable + ", " + minVal + ", " + maxVal + ");\n";
            }

            return estilos.beforeWidget + widget + estilos.afterWidget;
        }
    };
} // namespace ImTag
