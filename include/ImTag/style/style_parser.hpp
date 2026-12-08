#pragma once

#include "ImTag/style/style_types.hpp"
#include <string>
#include <unordered_map>
#include <vector>

namespace ImTag {

    enum class StyleTokenType {
        IDENT,      // Selectores o nombres de propiedad (ej: ".btn", "background-color")
        LBRACE,     // "{"
        RBRACE,     // "}"
        COLON,      // ":"
        VALUE,      // Valor de una propiedad hasta ';' (ej: "#3b82f6", "8px 16px")
        SEMICOLON,  // ";"
        END_OF_FILE
    };

    struct StyleToken {
        StyleTokenType type;
        std::string value;
        int line = 1;
    };

    class StyleParser {
    private:
        // Elimina comentarios /* ... */ conservando los saltos de línea para no perder el conteo
        std::string limpiarComentarios(const std::string& cssCode);

        // Convierte el código CSS limpio en tokens
        std::vector<StyleToken> tokenizar(const std::string& cssCode, int lineaBase);

        // Reemplaza var(--nombre) por su valor guardado en el mapa de variables
        std::string resolverVariables(
            const std::string& valor,
            const std::unordered_map<std::string, std::string>& variables
        );

    public:
        // Parsea un bloque completo <style>...</style> y devuelve la hoja de estilos
        StyleSheet parse(
            const std::string& cssCode,
            int lineaBase = 1,
            const std::unordered_map<std::string, std::string>& variablesIniciales = {}
        );

        // Parsea un atributo inline style="color: #fff; padding: 8px;"
        StyleProperties parseInline(const std::string& inlineStyle);
    };

} // namespace ImTag
