#include "ImTag/style/style_resolver.hpp"
#include "ImTag/style/style_values.hpp"
#include "ImTag/utils/unidades.hpp"

namespace ImTag {

namespace {

void mezclarPropiedades(StyleProperties& destino, const StyleProperties& origen) {
    for (const auto& [prop, val] : origen) {
        destino[prop] = val;
    }
}

void mezclarRegla(ResolvedStyle& destino, const StyleRule& regla) {
    mezclarPropiedades(destino.normal, regla.normal);
    mezclarPropiedades(destino.hover, regla.hover);
    mezclarPropiedades(destino.active, regla.active);
}

bool tieneProp(const StyleProperties& props, const std::string& clave) {
    return props.find(clave) != props.end();
}

struct StyleEmitter {
    StyleScopeCode scope;
    int pushColors = 0;
    int pushVars = 0;

    void pushColor(const std::string& imguiCol, const std::string& cssColor) {
        scope.beforeWidget += "ImGui::PushStyleColor(" + imguiCol + ", " + colorToImVec4(cssColor) + ");\n";
        pushColors++;
    }

    void pushVarFloat(const std::string& imguiVar, const std::string& cssVal) {
        scope.beforeWidget += "ImGui::PushStyleVar(" + imguiVar + ", " + parseScalarFloat(cssVal) + ");\n";
        pushVars++;
    }

    void pushVarVec2(const std::string& imguiVar, const std::string& cssVal) {
        scope.beforeWidget += "ImGui::PushStyleVar(" + imguiVar + ", " + parseImVec2(cssVal) + ");\n";
        pushVars++;
    }

    void finalizarPops() {
        if (pushColors > 0) {
            scope.afterWidget += "ImGui::PopStyleColor(" + std::to_string(pushColors) + ");\n";
        }
        if (pushVars > 0) {
            scope.afterWidget += "ImGui::PopStyleVar(" + std::to_string(pushVars) + ");\n";
        }
    }
};

void emitirGradienteFondo(const std::string& cssGrad, std::string& destino) {
    GradientSpec g = parseLinearGradient(cssGrad);
    destino += "{\n";
    destino += "    ImVec2 __g_p0 = ImGui::GetWindowPos();\n";
    destino += "    ImVec2 __g_sz = ImGui::GetWindowSize();\n";
    destino += "    ImGui::GetWindowDrawList()->AddRectFilledMultiColor(__g_p0, ImVec2(__g_p0.x + __g_sz.x, __g_p0.y + __g_sz.y), " +
               g.topLeft + ", " + g.topRight + ", " + g.botRight + ", " + g.botLeft + ");\n";
    destino += "}\n";
}

void emitirEstilosVentana(const ResolvedStyle& style, StyleEmitter& emitter) {
    if (tieneProp(style.normal, "background-color")) {
        const std::string& bg = style.normal.at("background-color");
        if (esGradienteCss(bg)) {
            emitter.scope.beforeWidget += "ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));\n";
            emitter.pushColors++;
            emitirGradienteFondo(bg, emitter.scope.insideWindow);
        } else {
            emitter.pushColor("ImGuiCol_WindowBg", bg);
        }
    }
    if (tieneProp(style.normal, "title-bg")) {
        std::string titleBg = style.normal.at("title-bg");
        emitter.pushColor("ImGuiCol_TitleBg", titleBg);
        emitter.pushColor("ImGuiCol_TitleBgActive", tieneProp(style.normal, "title-bg-active") ? style.normal.at("title-bg-active") : titleBg);
        emitter.pushColor("ImGuiCol_TitleBgCollapsed", titleBg);
    }
    if (tieneProp(style.normal, "color")) {
        emitter.pushColor("ImGuiCol_Text", style.normal.at("color"));
    }
    if (tieneProp(style.normal, "border-color")) {
        emitter.pushColor("ImGuiCol_Border", style.normal.at("border-color"));
    }
    if (tieneProp(style.normal, "border-radius")) {
        emitter.pushVarFloat("ImGuiStyleVar_WindowRounding", style.normal.at("border-radius"));
    }
    if (tieneProp(style.normal, "border-width")) {
        emitter.pushVarFloat("ImGuiStyleVar_WindowBorderSize", style.normal.at("border-width"));
    }
    if (tieneProp(style.normal, "padding")) {
        emitter.pushVarVec2("ImGuiStyleVar_WindowPadding", style.normal.at("padding"));
    }
    if (tieneProp(style.normal, "gap")) {
        emitter.pushVarVec2("ImGuiStyleVar_ItemSpacing", style.normal.at("gap"));
    }
    if (tieneProp(style.normal, "opacity")) {
        emitter.pushVarFloat("ImGuiStyleVar_Alpha", style.normal.at("opacity"));
    }
    if (tieneProp(style.normal, "font-size")) {
        std::string factor = parseScalarFloat(style.normal.at("font-size"));
        emitter.scope.insideWindow += "#if IMGUI_VERSION_NUM >= 19200\n";
        emitter.scope.insideWindow += "    ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * " + factor + ");\n";
        emitter.scope.insideWindow += "#else\n";
        emitter.scope.insideWindow += "    ImGui::SetWindowFontScale(" + factor + ");\n";
        emitter.scope.insideWindow += "#endif\n";

        emitter.scope.beforeEndWindow += "#if IMGUI_VERSION_NUM >= 19200\n";
        emitter.scope.beforeEndWindow += "    ImGui::PopFont();\n";
        emitter.scope.beforeEndWindow += "#endif\n";
    }
}

void emitirEstilosBox(const ResolvedStyle& style, StyleEmitter& emitter) {
    if (tieneProp(style.normal, "background-color")) {
        const std::string& bg = style.normal.at("background-color");
        if (esGradienteCss(bg)) {
            emitter.scope.beforeWidget += "ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));\n";
            emitter.pushColors++;
            emitirGradienteFondo(bg, emitter.scope.insideWindow);
        } else {
            emitter.pushColor("ImGuiCol_ChildBg", bg);
        }
    }
    if (tieneProp(style.normal, "color")) {
        emitter.pushColor("ImGuiCol_Text", style.normal.at("color"));
    }
    if (tieneProp(style.normal, "border-color")) {
        emitter.pushColor("ImGuiCol_Border", style.normal.at("border-color"));
    }
    if (tieneProp(style.normal, "border-radius")) {
        emitter.pushVarFloat("ImGuiStyleVar_ChildRounding", style.normal.at("border-radius"));
    }
    if (tieneProp(style.normal, "border-width")) {
        emitter.pushVarFloat("ImGuiStyleVar_ChildBorderSize", style.normal.at("border-width"));
    }
    if (tieneProp(style.normal, "padding")) {
        emitter.pushVarVec2("ImGuiStyleVar_WindowPadding", style.normal.at("padding"));
    }
    if (tieneProp(style.normal, "gap")) {
        emitter.pushVarVec2("ImGuiStyleVar_ItemSpacing", style.normal.at("gap"));
    }
    if (tieneProp(style.normal, "opacity")) {
        emitter.pushVarFloat("ImGuiStyleVar_Alpha", style.normal.at("opacity"));
    }
    if (tieneProp(style.normal, "font-size")) {
        std::string factor = parseScalarFloat(style.normal.at("font-size"));
        emitter.scope.insideWindow += "#if IMGUI_VERSION_NUM >= 19200\n";
        emitter.scope.insideWindow += "    ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * " + factor + ");\n";
        emitter.scope.insideWindow += "#else\n";
        emitter.scope.insideWindow += "    ImGui::SetWindowFontScale(" + factor + ");\n";
        emitter.scope.insideWindow += "#endif\n";

        emitter.scope.beforeEndWindow += "#if IMGUI_VERSION_NUM >= 19200\n";
        emitter.scope.beforeEndWindow += "    ImGui::PopFont();\n";
        emitter.scope.beforeEndWindow += "#endif\n";
    }
}


void emitirEstilosBoton(const ResolvedStyle& style, StyleEmitter& emitter) {
    bool tieneGrad = tieneProp(style.normal, "background-color") && esGradienteCss(style.normal.at("background-color"));
    if (tieneGrad) {
        emitter.scope.beforeWidget += "ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));\n";
        emitter.scope.beforeWidget += "ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));\n";
        emitter.scope.beforeWidget += "ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));\n";
        emitter.pushColors += 3;
    } else {
        if (tieneProp(style.normal, "background-color")) {
            emitter.pushColor("ImGuiCol_Button", style.normal.at("background-color"));
        }
        if (tieneProp(style.hover, "background-color") && !esGradienteCss(style.hover.at("background-color"))) {
            emitter.pushColor("ImGuiCol_ButtonHovered", style.hover.at("background-color"));
        }
        if (tieneProp(style.active, "background-color") && !esGradienteCss(style.active.at("background-color"))) {
            emitter.pushColor("ImGuiCol_ButtonActive", style.active.at("background-color"));
        }
    }
    if (tieneProp(style.normal, "color")) {
        emitter.pushColor("ImGuiCol_Text", style.normal.at("color"));
    }
    if (tieneProp(style.normal, "border-color")) {
        emitter.pushColor("ImGuiCol_Border", style.normal.at("border-color"));
    }
    if (tieneProp(style.normal, "border-radius")) {
        emitter.pushVarFloat("ImGuiStyleVar_FrameRounding", style.normal.at("border-radius"));
    }
    if (tieneProp(style.normal, "border-width")) {
        emitter.pushVarFloat("ImGuiStyleVar_FrameBorderSize", style.normal.at("border-width"));
    }
    if (tieneProp(style.normal, "padding")) {
        emitter.pushVarVec2("ImGuiStyleVar_FramePadding", style.normal.at("padding"));
    }
    if (tieneProp(style.normal, "opacity")) {
        emitter.pushVarFloat("ImGuiStyleVar_Alpha", style.normal.at("opacity"));
    }
}

void emitirEstilosCampoFrame(const std::string& tagName, const ResolvedStyle& style, StyleEmitter& emitter) {
    if (tieneProp(style.normal, "background-color")) {
        emitter.pushColor("ImGuiCol_FrameBg", style.normal.at("background-color"));
    }
    if (tieneProp(style.hover, "background-color")) {
        emitter.pushColor("ImGuiCol_FrameBgHovered", style.hover.at("background-color"));
    }
    if (tieneProp(style.active, "background-color")) {
        emitter.pushColor("ImGuiCol_FrameBgActive", style.active.at("background-color"));
    }
    if (tieneProp(style.normal, "accent-color")) {
        std::string accent = style.normal.at("accent-color");
        if (tagName == "slider") {
            emitter.pushColor("ImGuiCol_SliderGrab", accent);
            emitter.pushColor("ImGuiCol_SliderGrabActive", tieneProp(style.active, "accent-color") ? style.active.at("accent-color") : accent);
        } else if (tagName == "checkbox") {
            emitter.pushColor("ImGuiCol_CheckMark", accent);
        } else if (tagName == "select") {
            emitter.pushColor("ImGuiCol_Header", accent);
            emitter.pushColor("ImGuiCol_HeaderHovered", accent);
        }
    }
    if (tieneProp(style.normal, "color")) {
        emitter.pushColor("ImGuiCol_Text", style.normal.at("color"));
    }
    if (tieneProp(style.normal, "border-color")) {
        emitter.pushColor("ImGuiCol_Border", style.normal.at("border-color"));
    }
    if (tieneProp(style.normal, "border-radius")) {
        emitter.pushVarFloat("ImGuiStyleVar_FrameRounding", style.normal.at("border-radius"));
    }
    if (tieneProp(style.normal, "border-width")) {
        emitter.pushVarFloat("ImGuiStyleVar_FrameBorderSize", style.normal.at("border-width"));
    }
    if (tieneProp(style.normal, "padding")) {
        emitter.pushVarVec2("ImGuiStyleVar_FramePadding", style.normal.at("padding"));
    }
    if (tieneProp(style.normal, "opacity")) {
        emitter.pushVarFloat("ImGuiStyleVar_Alpha", style.normal.at("opacity"));
    }
    if (tieneProp(style.normal, "width")) {
        emitter.scope.beforeWidget += "ImGui::SetNextItemWidth(" +
                                      unidadesDeMedida(style.normal.at("width"), false) + ");\n";
    }
}

void emitirEstilosTexto(const ResolvedStyle& style, StyleEmitter& emitter) {
    if (tieneProp(style.normal, "color")) {
        emitter.pushColor("ImGuiCol_Text", style.normal.at("color"));
    }
    if (tieneProp(style.normal, "opacity")) {
        emitter.pushVarFloat("ImGuiStyleVar_Alpha", style.normal.at("opacity"));
    }
    if (tieneProp(style.normal, "font-size")) {
        std::string factor = parseScalarFloat(style.normal.at("font-size"));
        emitter.scope.beforeWidget += "#if IMGUI_VERSION_NUM >= 19200\n";
        emitter.scope.beforeWidget += "ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * " + factor + ");\n";
        emitter.scope.beforeWidget += "#else\n";
        emitter.scope.beforeWidget += "ImGui::SetWindowFontScale(" + factor + ");\n";
        emitter.scope.beforeWidget += "#endif\n";

        emitter.scope.afterWidget += "#if IMGUI_VERSION_NUM >= 19200\n";
        emitter.scope.afterWidget += "ImGui::PopFont();\n";
        emitter.scope.afterWidget += "#else\n";
        emitter.scope.afterWidget += "ImGui::SetWindowFontScale(1.0f);\n";
        emitter.scope.afterWidget += "#endif\n";
    }
}

void emitirAlineacionHorizontal(
    const Tag& tag,
    const ResolvedStyle& style,
    const std::string& textoMedicion,
    std::string& beforeWidget
) {
    const StyleProperties& props = style.normal;
    std::string align;
    if (tieneProp(props, "align-self")) {
        align = props.at("align-self");
    } else if (tieneProp(props, "text-align")) {
        align = props.at("text-align");
    }

    if (align != "center" && align != "right") {
        return;
    }

    std::string factor = (align == "center") ? "0.5f" : "1.0f";
    std::string exprAncho;

    if (tag.tagName == "text" && !textoMedicion.empty()) {
        exprAncho = "ImGui::CalcTextSize(\"" + textoMedicion + "\").x";
    } else if (tag.tagName == "button") {
        if (tieneProp(props, "width")) {
            exprAncho = unidadesDeMedida(props.at("width"), false);
        } else if (!textoMedicion.empty()) {
            exprAncho = "(ImGui::CalcTextSize(\"" + textoMedicion + "\").x + ImGui::GetStyle().FramePadding.x * 2.0f)";
        }
    } else if (tieneProp(props, "width")) {
        exprAncho = unidadesDeMedida(props.at("width"), false);
    }

    if (exprAncho.empty()) {
        return;
    }

    beforeWidget += "{\n";
    beforeWidget += "    float __imtag_w = " + exprAncho + ";\n";
    beforeWidget += "    float __imtag_avail = ImGui::GetContentRegionAvail().x;\n";
    beforeWidget += "    if (__imtag_avail > __imtag_w) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (__imtag_avail - __imtag_w) * " + factor + ");\n";
    beforeWidget += "}\n";
}

void heredarPropiedades(
    ResolvedStyle& style,
    const std::string& tagName,
    const std::string& textAlignPadre,
    const std::string& widgetStylePadre
) {
    if (tagName == "text" && !textAlignPadre.empty() &&
        !tieneProp(style.normal, "text-align") &&
        !tieneProp(style.normal, "align-self")) {
        style.normal["text-align"] = textAlignPadre;
    }
    if (!widgetStylePadre.empty() && !tieneProp(style.normal, "widget-style")) {
        style.normal["widget-style"] = widgetStylePadre;
    }
}

void aplicarEstilosRecursivo(
    const std::vector<std::shared_ptr<Tag>>& tags,
    const StyleSheet& sheet,
    const std::string& textAlignPadre,
    const std::string& widgetStylePadre
) {
    for (const auto& tag : tags) {
        if (!tag) continue;
        tag->estiloResuelto = StyleResolver::resolverTag(*tag, sheet);
        heredarPropiedades(tag->estiloResuelto, tag->tagName, textAlignPadre, widgetStylePadre);

        tag->estiloActivo = tag->estiloResuelto;
        if (!tag->activeClasses.empty()) {
            for (const auto& cls : tag->activeClasses) {
                auto itCls = sheet.reglas.find("." + cls);
                if (itCls != sheet.reglas.end()) {
                    mezclarRegla(tag->estiloActivo, itCls->second);
                }
            }
            mezclarPropiedades(tag->estiloActivo.normal, tag->inlineStyle);
        }

        std::string alignParaHijos = tieneProp(tag->estiloResuelto.normal, "text-align")
            ? tag->estiloResuelto.normal.at("text-align")
            : textAlignPadre;

        std::string wsParaHijos = tieneProp(tag->estiloResuelto.normal, "widget-style")
            ? tag->estiloResuelto.normal.at("widget-style")
            : widgetStylePadre;

        if (!tag->hijos.empty()) {
            aplicarEstilosRecursivo(tag->hijos, sheet, alignParaHijos, wsParaHijos);
        }
    }
}

} // namespace

ResolvedStyle StyleResolver::resolverTag(const Tag& tag, const StyleSheet& sheet) {
    ResolvedStyle resuelto;

    auto itTag = sheet.reglas.find(tag.tagName);
    if (itTag != sheet.reglas.end()) {
        mezclarRegla(resuelto, itTag->second);
    }

    for (const auto& cls : tag.clases) {
        auto itCls = sheet.reglas.find("." + cls);
        if (itCls != sheet.reglas.end()) {
            mezclarRegla(resuelto, itCls->second);
        }
    }

    if (!tag.id.empty()) {
        auto itId = sheet.reglas.find("#" + tag.id);
        if (itId != sheet.reglas.end()) {
            mezclarRegla(resuelto, itId->second);
        }
    }

    mezclarPropiedades(resuelto.normal, tag.inlineStyle);

    return resuelto;
}

void StyleResolver::aplicarEstilos(
    const std::vector<std::shared_ptr<Tag>>& tags,
    const StyleSheet& sheet
) {
    aplicarEstilosRecursivo(tags, sheet, "", "");
}

StyleScopeCode StyleResolver::construirCodigoEstiloPara(
    const Tag& tag,
    const ResolvedStyle& style,
    const std::string& textoMedicion
) {
    StyleEmitter emitter;

    if (tieneProp(style.normal, "margin-top")) {
        emitter.scope.beforeWidget += "ImGui::Dummy(ImVec2(0.0f, " +
                                      parseScalarFloat(style.normal.at("margin-top")) + "));\n";
    }

    if (tag.disabled) {
        emitter.scope.beforeWidget += "ImGui::BeginDisabled();\n";
    }

    if (tag.tagName == "window") {
        emitirEstilosVentana(style, emitter);
    } else if (tag.tagName == "box") {
        emitirEstilosBox(style, emitter);
    } else if (tag.tagName == "button") {
        emitirEstilosBoton(style, emitter);
    } else if (tag.tagName == "input" || tag.tagName == "slider" || tag.tagName == "checkbox" ||
               tag.tagName == "select" || tag.tagName == "colorpicker") {
        emitirEstilosCampoFrame(tag.tagName, style, emitter);
    } else if (tag.tagName == "text") {
        emitirEstilosTexto(style, emitter);
    }

    emitirAlineacionHorizontal(tag, style, textoMedicion, emitter.scope.beforeWidget);

    emitter.finalizarPops();
    emitter.scope.pushColors = emitter.pushColors;
    emitter.scope.pushVars = emitter.pushVars;

    if (tag.disabled) {
        emitter.scope.afterWidget += "ImGui::EndDisabled();\n";
    }

    if (tieneProp(style.normal, "margin-bottom")) {
        emitter.scope.afterWidget += "ImGui::Dummy(ImVec2(0.0f, " +
                                     parseScalarFloat(style.normal.at("margin-bottom")) + "));\n";
    }

    return emitter.scope;
}

StyleScopeCode StyleResolver::construirCodigoEstilo(const Tag& tag, const std::string& textoMedicion) {
    return construirCodigoEstiloPara(tag, tag.estiloResuelto, textoMedicion);
}

} // namespace ImTag
