#pragma once
#include "ImTag/style/style_resolver.hpp"
#include "ImTag/style/style_values.hpp"
#include "ImTag/tags/tag.hpp"
#include "ImTag/utils/unidades.hpp"
#include <string>
#include <unordered_map>

namespace ImTag {
    class buttonTag : public Tag {
        private:
            std::string emitirDibujoFondo(const std::string& cssVal, const std::string& rounding) const {
                if (esGradienteCss(cssVal)) {
                    GradientSpec g = parseLinearGradient(cssVal);
                    return "__imtag_dl->AddRectFilledMultiColor(__g_p0, __g_p1, " +
                           g.topLeft + ", " + g.topRight + ", " + g.botRight + ", " + g.botLeft + ");\n";
                }
                return "__imtag_dl->AddRectFilled(__g_p0, __g_p1, " + colorToImU32(cssVal) + ", " + rounding + ");\n";
            }

            std::string emitirBotonConEstilo(const ResolvedStyle& st) const {
                StyleScopeCode estilos = StyleResolver::construirCodigoEstiloPara(*this, st, name);
                std::string sizeParam;
                if (st.normal.count("width") || st.normal.count("height")) {
                    std::string w = st.normal.count("width")
                        ? unidadesDeMedida(st.normal.at("width"), false)
                        : "0.0f";
                    std::string h = st.normal.count("height")
                        ? unidadesDeMedida(st.normal.at("height"), true)
                        : "0.0f";
                    sizeParam = ", ImVec2(" + w + ", " + h + ")";
                }

                std::string code = estilos.beforeWidget;
                bool tieneGrad = st.normal.count("background-color") &&
                                 esGradienteCss(st.normal.at("background-color"));

                if (tieneGrad) {
                    std::string rounding = st.normal.count("border-radius")
                        ? parseScalarFloat(st.normal.at("border-radius"))
                        : "0.0f";

                    code += "{\n";
                    code += "    ImDrawList* __imtag_dl = ImGui::GetWindowDrawList();\n";
                    code += "    __imtag_dl->ChannelsSplit(2);\n";
                    code += "    __imtag_dl->ChannelsSetCurrent(1);\n";
                    code += "    bool __imtag_btn_clicked = ImGui::Button(\"" + name + "\"" + sizeParam + ");\n";
                    code += "    ImVec2 __g_p0 = ImGui::GetItemRectMin();\n";
                    code += "    ImVec2 __g_p1 = ImGui::GetItemRectMax();\n";
                    code += "    __imtag_dl->ChannelsSetCurrent(0);\n";

                    bool tieneActive = st.active.count("background-color") > 0;
                    bool tieneHover = st.hover.count("background-color") > 0;

                    if (tieneActive) {
                        code += "    if (ImGui::IsItemActive()) {\n        ";
                        code += emitirDibujoFondo(st.active.at("background-color"), rounding);
                        code += "    } else ";
                    }
                    if (tieneHover) {
                        code += "if (ImGui::IsItemHovered()) {\n        ";
                        code += emitirDibujoFondo(st.hover.at("background-color"), rounding);
                        code += "    } else {\n        ";
                        code += emitirDibujoFondo(st.normal.at("background-color"), rounding);
                        code += "    }\n";
                    } else if (tieneActive) {
                        code += "{\n        ";
                        code += emitirDibujoFondo(st.normal.at("background-color"), rounding);
                        code += "    }\n";
                    } else {
                        code += "    " + emitirDibujoFondo(st.normal.at("background-color"), rounding);
                    }

                    code += "    __imtag_dl->ChannelsMerge();\n";
                    code += "    if (__imtag_btn_clicked) {\n";
                    code += onClick + (!onClick.empty() && onClick.back() != ';' ? ";\n" : "\n");
                    code += "    }\n";
                    code += "}\n";
                } else {
                    code += "if (ImGui::Button(\"" + name + "\"" + sizeParam + ")){\n";
                    code += onClick;
                    if (!onClick.empty() && onClick.back() != ';') {
                        code += ";\n";
                    } else {
                        code += "\n";
                    }
                    code += "}\n";
                }

                code += estilos.afterWidget;
                return code;
            }

        public:
            std::string name;
            std::string onClick = "void()";

            buttonTag(std::unordered_map<std::string, std::string> &attrs, int l) {
                this->linea = l;
                this->name = attrs["name"];
                this->onClick = attrs["onClick"].empty() ? this->onClick : attrs["onClick"];
            }

            std::string traducirACpp() override { 
                if (!activeWhen.empty()) {
                    return "if (" + activeWhen + ") {\n" +
                           emitirBotonConEstilo(estiloActivo) +
                           "} else {\n" +
                           emitirBotonConEstilo(estiloResuelto) +
                           "}\n";
                }
                return emitirBotonConEstilo(estiloResuelto);
            }
        };
} // namespace ImTag
