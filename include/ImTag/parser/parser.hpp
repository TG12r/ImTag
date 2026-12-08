#pragma once

#include "ImTag/lexer/lexer.hpp"
#include "ImTag/style/style_types.hpp"
#include "ImTag/tags/tag.hpp"
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace parser {

    class Parser {
    private:
        std::vector<lexer::Token> tokens;
        std::vector<std::shared_ptr<ImTag::Tag>> listaTagsPrincipales;
        std::vector<std::shared_ptr<ImTag::Tag>> tagsAbiertos;
        ImTag::StyleSheet styleSheet;
        std::string baseDir;
        size_t cursor = 0;

        void verificarPadreEIncluir(std::shared_ptr<ImTag::Tag> objeto);
        lexer::Token esperar(lexer::TokenType tipoEsperado, const std::string& mensajeError);
        std::unordered_map<std::string, std::string> leerAtributos(
            const std::vector<std::string>& permitidos = {},
            const std::vector<std::string>& obligatorios = {}
        );
        void aplicarAtributosGlobales(
            std::shared_ptr<ImTag::Tag> objeto,
            const std::unordered_map<std::string, std::string>& attrs
        );
        void procesarBloqueStyle(const std::string& cssCode, int linea);
        void procesarLinkExterno(const std::string& href, int linea);

    public:
        Parser(const std::vector<lexer::Token>& tokens, const std::string& baseDir = "")
            : tokens(tokens), baseDir(baseDir) {}

        std::vector<std::shared_ptr<ImTag::Tag>> parse();
        const ImTag::StyleSheet& getStyleSheet() const { return styleSheet; }
    };

} // namespace parser