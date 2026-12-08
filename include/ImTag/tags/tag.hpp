#pragma once

#include "ImTag/style/style_types.hpp"
#include <memory>
#include <string>
#include <vector>

namespace ImTag {

    class Tag {
    public:
        int linea = 0;
        int columna = 0;
        std::string tagName;

        // Atributos globales de estilo (estilo CSS)
        std::string id;
        std::vector<std::string> clases;
        std::vector<std::string> activeClasses;
        std::string activeWhen;
        StyleProperties inlineStyle;
        ResolvedStyle estiloResuelto;
        ResolvedStyle estiloActivo;
        bool disabled = false;

        // Un tag contenedor puede tener hijos (otros tags o bloques C++)
        std::vector<std::shared_ptr<Tag>> hijos;

        virtual ~Tag() = default;

        virtual bool requiereContextoViewport() const { return true; }

        // Cada clase hija implementa OBLIGATORIAMENTE cómo se traduce
        virtual std::string traducirACpp() = 0;
    };

}
