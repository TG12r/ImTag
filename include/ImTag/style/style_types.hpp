#pragma once

#include <string>
#include <unordered_map>

namespace ImTag {

    // Mapa simple de propiedades CSS: ej. "background-color" -> "#3b82f6"
    using StyleProperties = std::unordered_map<std::string, std::string>;

    // Una regla agrupada para un selector (ej. ".btn-primario")
    struct StyleRule {
        StyleProperties normal; // Propiedades por defecto
        StyleProperties hover;  // Propiedades para :hover
        StyleProperties active; // Propiedades para :active
    };

    // Toda la hoja de estilos parseada de <style>...</style> o archivo externo
    struct StyleSheet {
        // Variables definidas en :root (ej. "--primario" -> "#3b82f6")
        std::unordered_map<std::string, std::string> variables;

        // Reglas indexadas por selector base:
        // - Tag: "window", "button", "text"
        // - Clase: ".btn-primario"
        // - ID: "#mi-panel"
        std::unordered_map<std::string, StyleRule> reglas;
    };

    // Estilo final resuelto para un nodo específico tras aplicar la cascada
    struct ResolvedStyle {
        StyleProperties normal;
        StyleProperties hover;
        StyleProperties active;
    };

} // namespace ImTag
