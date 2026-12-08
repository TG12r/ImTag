#pragma once

#include "ImTag/style/style_types.hpp"
#include "ImTag/tags/tag.hpp"
#include <memory>
#include <string>
#include <vector>

namespace ImTag {

    struct StyleScopeCode {
        std::string beforeWidget;     // PushStyleColor / PushStyleVar / SetNextItemWidth antes del widget
        std::string insideWindow;     // Comandos que van dentro de if (ImGui::Begin(...)) (ej. font-size / gradiente)
        std::string beforeEndWindow;  // Comandos justo antes de cerrar '}' de if (ImGui::Begin(...))
        std::string afterWidget;      // PopStyleColor / PopStyleVar después del widget o de ImGui::End()
        int pushColors = 0;
        int pushVars = 0;
    };

    class StyleResolver {
    public:
        // Resuelve la cascada (tag -> .clases -> #id -> inline) para un nodo individual
        static ResolvedStyle resolverTag(const Tag& tag, const StyleSheet& sheet);

        // Recorre el árbol completo de forma recursiva asignando estiloResuelto y estiloActivo
        static void aplicarEstilos(
            const std::vector<std::shared_ptr<Tag>>& tags,
            const StyleSheet& sheet
        );

        // Genera el código Push/Pop seguro para un tag y un estilo resuelto concreto
        static StyleScopeCode construirCodigoEstiloPara(
            const Tag& tag,
            const ResolvedStyle& style,
            const std::string& textoMedicion = ""
        );

        // Genera el código Push/Pop seguro usando estiloResuelto del tag
        static StyleScopeCode construirCodigoEstilo(const Tag& tag, const std::string& textoMedicion = "");
    };

} // namespace ImTag
