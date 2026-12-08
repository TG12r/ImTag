#pragma once

#include "ImTag/style/style_resolver.hpp"
#include "ImTag/tags/tag.hpp"
#include "ImTag/utils/unidades.hpp"
#include <string>
#include <unordered_map>

namespace ImTag {

    class boxTag : public Tag {
    public:
        std::unordered_map<std::string, std::string> attrs;

        boxTag(std::unordered_map<std::string, std::string>& attrs, int l) {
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
                code += "int __imtag_bpc_" + std::to_string(linea) + " = 0;\n";
                code += "int __imtag_bpv_" + std::to_string(linea) + " = 0;\n";
                code += "if (" + activeWhen + ") {\n";
                code += estilosAct.beforeWidget;
                code += "    __imtag_bpc_" + std::to_string(linea) + " = " + std::to_string(estilosAct.pushColors) + ";\n";
                code += "    __imtag_bpv_" + std::to_string(linea) + " = " + std::to_string(estilosAct.pushVars) + ";\n";
                code += "} else {\n";
                code += estilos.beforeWidget;
                code += "    __imtag_bpc_" + std::to_string(linea) + " = " + std::to_string(estilos.pushColors) + ";\n";
                code += "    __imtag_bpv_" + std::to_string(linea) + " = " + std::to_string(estilos.pushVars) + ";\n";
                code += "}\n";
            } else {
                code += estilos.beforeWidget;
            }

            std::string boxId = attrs.count("name") && !attrs["name"].empty()
                ? attrs["name"]
                : (!id.empty() ? id : "__imtag_box_" + std::to_string(linea));

            bool tieneHeight = (estiloResuelto.normal.count("height") > 0);
            std::string w = estiloResuelto.normal.count("width")
                ? unidadesDeMedida(estiloResuelto.normal.at("width"), false)
                : "0.0f";
            std::string h = tieneHeight
                ? unidadesDeMedida(estiloResuelto.normal.at("height"), true)
                : "0.0f";

            std::string childFlags = "ImGuiChildFlags_AlwaysUseWindowPadding";
            if (estiloResuelto.normal.count("border-width") || estiloResuelto.normal.count("border-color")) {
                childFlags += " | ImGuiChildFlags_Borders";
            }
            if (!tieneHeight && attrs["scroll"] != "true") {
                childFlags += " | ImGuiChildFlags_AutoResizeY";
            }

            code += "if (ImGui::BeginChild(\"" + boxId + "\", ImVec2(" + w + ", " + h + "), " + childFlags + ")) {\n";
            if (tieneCond && (!estilosAct.insideWindow.empty() || !estilos.insideWindow.empty())) {
                code += "if (" + activeWhen + ") {\n" + estilosAct.insideWindow + "} else {\n" + estilos.insideWindow + "}\n";
            } else {
                code += estilos.insideWindow;
            }

            bool esFlexRow = (estiloResuelto.normal.count("display") && estiloResuelto.normal.at("display") == "flex" &&
                              estiloResuelto.normal.count("flex-direction") && estiloResuelto.normal.at("flex-direction") == "row");
            bool primerVisual = true;

            for (const auto& hijo : hijos) {
                std::string hijoCpp = hijo->traducirACpp();
                if (esFlexRow) {
                    bool soloEspacios = (hijo->tagName == "cpp" && hijoCpp.find_first_not_of(" \t\r\n") == std::string::npos);
                    if (!soloEspacios) {
                        if (!primerVisual && hijo->tagName != "sameline") {
                            code += "ImGui::SameLine();\n";
                        }
                        primerVisual = false;
                    }
                }
                code += hijoCpp;
            }

            code += estilos.beforeEndWindow;
            code += "}\n";
            code += "ImGui::EndChild();\n";
            if (tieneCond) {
                code += "if (__imtag_bpc_" + std::to_string(linea) + " > 0) ImGui::PopStyleColor(__imtag_bpc_" + std::to_string(linea) + ");\n";
                code += "if (__imtag_bpv_" + std::to_string(linea) + " > 0) ImGui::PopStyleVar(__imtag_bpv_" + std::to_string(linea) + ");\n";
            } else {
                code += estilos.afterWidget;
            }
            return code;
        }
    };

} // namespace ImTag
