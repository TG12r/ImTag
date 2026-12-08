#pragma once
#include "ImTag/style/style_resolver.hpp"
#include "ImTag/tags/tag.hpp"
#include "ImTag/utils/unidades.hpp"
#include <string>
#include <unordered_map>

namespace ImTag {
    class windowTag : public Tag {
    public:
        std::unordered_map<std::string, std::string> attrs;

        windowTag(std::unordered_map<std::string, std::string> &attrs, int l) {
            this->attrs = attrs;
            this->linea = l;
        }

        std::string traducirACpp() override { 
            StyleScopeCode estilos = StyleResolver::construirCodigoEstiloPara(*this, estiloResuelto);
            bool tieneCond = !activeWhen.empty();
            StyleScopeCode estilosAct = tieneCond
                ? StyleResolver::construirCodigoEstiloPara(*this, estiloActivo)
                : StyleScopeCode{};

            std::string code = "\n";
            if (tieneCond) {
                code += "int __imtag_wpc_" + std::to_string(linea) + " = 0;\n";
                code += "int __imtag_wpv_" + std::to_string(linea) + " = 0;\n";
                code += "if (" + activeWhen + ") {\n";
                code += estilosAct.beforeWidget;
                code += "    __imtag_wpc_" + std::to_string(linea) + " = " + std::to_string(estilosAct.pushColors) + ";\n";
                code += "    __imtag_wpv_" + std::to_string(linea) + " = " + std::to_string(estilosAct.pushVars) + ";\n";
                code += "} else {\n";
                code += estilos.beforeWidget;
                code += "    __imtag_wpc_" + std::to_string(linea) + " = " + std::to_string(estilos.pushColors) + ";\n";
                code += "    __imtag_wpv_" + std::to_string(linea) + " = " + std::to_string(estilos.pushVars) + ";\n";
                code += "}\n";
            } else {
                code += estilos.beforeWidget;
            }

            auto emitInside = [&]() -> std::string {
                if (!tieneCond) return estilos.insideWindow;
                std::string s;
                if (!estilosAct.insideWindow.empty() || !estilos.insideWindow.empty()) {
                    s += "if (" + activeWhen + ") {\n" + estilosAct.insideWindow + "} else {\n" + estilos.insideWindow + "}\n";
                }
                return s;
            };

            auto emitAfter = [&]() -> std::string {
                if (!tieneCond) return estilos.afterWidget;
                std::string s;
                s += "if (__imtag_wpc_" + std::to_string(linea) + " > 0) ImGui::PopStyleColor(__imtag_wpc_" + std::to_string(linea) + ");\n";
                s += "if (__imtag_wpv_" + std::to_string(linea) + " > 0) ImGui::PopStyleVar(__imtag_wpv_" + std::to_string(linea) + ");\n";
                return s;
            };

            // Si es ventana fullscreen
            if (attrs["fullscreen"] == "true") {
                bool tienePaddingCss = (estiloResuelto.normal.count("padding") > 0) ||
                                       (tieneCond && estiloActivo.normal.count("padding") > 0);
                int varsFullscreen = tienePaddingCss ? 2 : 3;

                code += "ImGui::SetNextWindowPos(__imtag_vp->WorkPos);\n";
                code += "ImGui::SetNextWindowSize(__imtag_vp->WorkSize);\n";
                code += "ImGui::SetNextWindowViewport(__imtag_vp->ID);\n";
                code += "ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);\n";
                code += "ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);\n";
                if (!tienePaddingCss) {
                    code += "ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));\n";
                }

                std::string flags = "ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus";
                if (attrs["menuBar"] == "true") flags += " | ImGuiWindowFlags_MenuBar";

                code += "if (ImGui::Begin(\"" + attrs["name"] + "\", nullptr, " + flags + ")) {\n";
                code += "    ImGui::PopStyleVar(" + std::to_string(varsFullscreen) + ");\n";
                code += emitInside();
                for (const auto &hijo : hijos) {
                    code += hijo->traducirACpp();
                }
                code += estilos.beforeEndWindow;
                code += "}\n";
                code += "else {\n";
                code += "    ImGui::PopStyleVar(" + std::to_string(varsFullscreen) + ");\n";
                code += "}\n";
                code += "ImGui::End();\n";
                code += emitAfter();
                return code;
            }

            // Posición inicial (si se especificó x o y)
            if (attrs.count("x") || attrs.count("y")) {
                std::string posX = attrs.count("x") ? unidadesDeMedida(attrs["x"], false) : "0.0f";
                std::string posY = attrs.count("y") ? unidadesDeMedida(attrs["y"], true) : "0.0f";
                code += "ImGui::SetNextWindowPos(ImVec2(__imtag_vp->WorkPos.x + " + posX + ", __imtag_vp->WorkPos.y + " + posY + "), ImGuiCond_FirstUseEver);\n";
            }

            // Tamaño inicial (atributo > CSS > valor por defecto)
            std::string rawWidth = attrs.count("width")
                ? attrs["width"]
                : (estiloResuelto.normal.count("width") ? estiloResuelto.normal.at("width") : "");
            std::string rawHeight = attrs.count("height")
                ? attrs["height"]
                : (estiloResuelto.normal.count("height") ? estiloResuelto.normal.at("height") : "");

            std::string width  = !rawWidth.empty()  ? unidadesDeMedida(rawWidth, false)  : "400.0f";
            std::string height = !rawHeight.empty() ? unidadesDeMedida(rawHeight, true) : "300.0f";
            code += "ImGui::SetNextWindowSize(ImVec2(" + width + ", " + height + "), ImGuiCond_FirstUseEver);\n";

            // Flags de ventana
            std::string flags = "0";
            if (attrs["noTitleBar"] == "true") flags += " | ImGuiWindowFlags_NoTitleBar";
            if (attrs["noResize"]   == "true") flags += " | ImGuiWindowFlags_NoResize";
            if (attrs["noMove"]     == "true") flags += " | ImGuiWindowFlags_NoMove";
            if (attrs["noCollapse"] == "true") flags += " | ImGuiWindowFlags_NoCollapse";
            if (attrs["noScrollbar"] == "true") flags += " | ImGuiWindowFlags_NoScrollbar";
            if (attrs["menuBar"]    == "true") flags += " | ImGuiWindowFlags_MenuBar";

            // Parámetro p_open (para poder cerrar la ventana con la 'X')
            std::string p_open = attrs.count("open") ? attrs["open"] : "nullptr";

            // ImGui::Begin con optimización if (...)
            code += "if (ImGui::Begin(\"" + attrs["name"] + "\", " + p_open + ", " + flags + ")) {\n";
            code += emitInside();

            // Contenido interior (hijos)
            for (const auto &hijo : hijos) {
                code += hijo->traducirACpp();
            }

            code += estilos.beforeEndWindow;
            // Cierre obligatorio de ventana
            code += "}\n";
            code += "ImGui::End();\n";
            code += emitAfter();

            return code;
        }
    };
} // namespace ImTag
