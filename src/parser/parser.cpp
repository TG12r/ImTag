#include "ImTag/parser/parser.hpp"
#include "ImTag/lexer/lexer.hpp"
#include "ImTag/tags/specificTags/cpptag.hpp"
#include "ImTag/tags/specificTags/windowtag.hpp"
#include "ImTag/tags/specificTags/buttontag.hpp"
#include "ImTag/tags/specificTags/texttag.hpp"
#include "ImTag/tags/specificTags/separatortag.hpp"
#include "ImTag/tags/specificTags/spacingtag.hpp"
#include "ImTag/tags/specificTags/samelinetag.hpp"
#include "ImTag/tags/specificTags/slidertag.hpp"

#include "ImTag/tags/specificTags/checkboxtag.hpp"
#include "ImTag/tags/specificTags/inputtag.hpp"
#include "ImTag/tags/specificTags/fonttag.hpp"
#include "ImTag/tags/specificTags/boxtag.hpp"
#include "ImTag/tags/specificTags/selecttag.hpp"
#include "ImTag/tags/specificTags/optiontag.hpp"
#include "ImTag/tags/specificTags/colorpickertag.hpp"
#include "ImTag/style/style_parser.hpp"
#include "ImTag/tags/tag.hpp"
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace parser {

std::vector<std::shared_ptr<ImTag::Tag>> Parser::parse() {
    cursor = 0;
    listaTagsPrincipales.clear();
    tagsAbiertos.clear();
    styleSheet = ImTag::StyleSheet{};

    while (cursor < tokens.size()) {
        lexer::Token token = tokens[cursor];
        cursor++;

        // Raw C++
        if (token.type == lexer::TokenType::RAW_CPP) {
            auto objetoRawCpp = std::make_shared<ImTag::CppTag>(token.value, token.line);
            objetoRawCpp->tagName = "cpp";
            verificarPadreEIncluir(objetoRawCpp);
        }

        // Bloque <style>...</style>
        else if (token.type == lexer::TokenType::STYLE_BLOCK) {
            procesarBloqueStyle(token.value, token.line);
        }

        // Tag Open
        else if (token.type == lexer::TokenType::TAG_OPEN) {
            if (token.value == "window") {
                auto attrs = leerAtributos(
                    {"name", "width", "height", "x", "y", "open", "noTitleBar", "noResize", "noMove", "noCollapse", "noScrollbar", "menuBar", "fullscreen"},
                    {"name"}
                );
                esperar(lexer::TokenType::TAG_CLOSE, "Se esperaba '>' para cerrar la etiqueta <window>");

                auto objetoWindowTag = std::make_shared<ImTag::windowTag>(attrs, token.line);
                objetoWindowTag->tagName = token.value;
                aplicarAtributosGlobales(objetoWindowTag, attrs);
                verificarPadreEIncluir(objetoWindowTag);
                tagsAbiertos.push_back(objetoWindowTag);
            }
            else if (token.value == "button") {
                auto attrs = leerAtributos({"name", "onClick"}, {"name"});
                esperar(lexer::TokenType::TAG_SELF_CLOSE, "Se esperaba '/>' para cerrar la etiqueta <button />");

                auto objetoButtonTag = std::make_shared<ImTag::buttonTag>(attrs, token.line);
                objetoButtonTag->tagName = token.value;
                aplicarAtributosGlobales(objetoButtonTag, attrs);
                verificarPadreEIncluir(objetoButtonTag);
            }
            else if (token.value == "text") {
                auto attrs = leerAtributos({"value"}, {"value"});
                esperar(lexer::TokenType::TAG_SELF_CLOSE, "Se esperaba '/>' para cerrar la etiqueta <text />");

                auto objetoTextTag = std::make_shared<ImTag::textTag>(attrs, token.line);
                objetoTextTag->tagName = token.value;
                aplicarAtributosGlobales(objetoTextTag, attrs);
                verificarPadreEIncluir(objetoTextTag);
            }
            else if (token.value == "separator") {
                leerAtributos({}, {});
                esperar(lexer::TokenType::TAG_SELF_CLOSE, "Se esperaba '/>' para cerrar la etiqueta <separator />");

                auto objetoSeparatorTag = std::make_shared<ImTag::separatorTag>(token.line);
                objetoSeparatorTag->tagName = token.value;
                verificarPadreEIncluir(objetoSeparatorTag);
            }
            else if (token.value == "spacing") {
                leerAtributos({}, {});
                esperar(lexer::TokenType::TAG_SELF_CLOSE, "Se esperaba '/>' para cerrar la etiqueta <spacing />");

                auto objetoSpacingTag = std::make_shared<ImTag::spacingTag>(token.line);
                objetoSpacingTag->tagName = token.value;
                verificarPadreEIncluir(objetoSpacingTag);
            }
            else if (token.value == "sameline") {
                leerAtributos({}, {});
                esperar(lexer::TokenType::TAG_SELF_CLOSE, "Se esperaba '/>' para cerrar la etiqueta <sameline />");

                auto objetoSameLineTag = std::make_shared<ImTag::sameLineTag>(token.line);
                objetoSameLineTag->tagName = token.value;
                verificarPadreEIncluir(objetoSameLineTag);
            }
            else if (token.value == "slider") {
                auto attrs = leerAtributos({"label", "bind", "min", "max", "type"}, {"label", "bind"});
                esperar(lexer::TokenType::TAG_SELF_CLOSE, "Se esperaba '/>' para cerrar la etiqueta <slider />");

                auto objetoSliderTag = std::make_shared<ImTag::sliderTag>(attrs, token.line);
                objetoSliderTag->tagName = token.value;
                aplicarAtributosGlobales(objetoSliderTag, attrs);
                verificarPadreEIncluir(objetoSliderTag);
            }
            else if (token.value == "checkbox") {
                auto attrs = leerAtributos({"name","bind", "onChange"}, {"name", "bind"});
                esperar(lexer::TokenType::TAG_SELF_CLOSE, "Se esperaba '/>' para cerrar la etiqueta <checkbox />");

                auto objetoCheckboxTag = std::make_shared<ImTag::checkboxTag>(attrs, token.line);
                objetoCheckboxTag->tagName = token.value;
                aplicarAtributosGlobales(objetoCheckboxTag, attrs);
                verificarPadreEIncluir(objetoCheckboxTag);
            }
            else if (token.value == "input") {
                auto attrs = leerAtributos(
                    {"label", "bind", "type", "size", "password", "readOnly"},
                    {"bind"}
                );
                esperar(lexer::TokenType::TAG_SELF_CLOSE, "Se esperaba '/>' para cerrar la etiqueta <input />");

                auto objetoInputTag = std::make_shared<ImTag::inputTag>(attrs, token.line);
                objetoInputTag->tagName = token.value;
                aplicarAtributosGlobales(objetoInputTag, attrs);
                verificarPadreEIncluir(objetoInputTag);
            }
            else if (token.value == "link") {
                auto attrs = leerAtributos({"href"}, {"href"});
                esperar(lexer::TokenType::TAG_SELF_CLOSE, "Se esperaba '/>' para cerrar la etiqueta <link />");
                procesarLinkExterno(attrs["href"], token.line);
            }
            else if (token.value == "font") {
                auto attrs = leerAtributos({"src", "size"}, {});
                esperar(lexer::TokenType::TAG_SELF_CLOSE, "Se esperaba '/>' para cerrar la etiqueta <font />");

                auto objetoFontTag = std::make_shared<ImTag::fontTag>(attrs, token.line);
                objetoFontTag->tagName = token.value;
                verificarPadreEIncluir(objetoFontTag);
            }
            else if (token.value == "box") {
                auto attrs = leerAtributos({"name", "scroll"}, {});
                esperar(lexer::TokenType::TAG_CLOSE, "Se esperaba '>' para cerrar la etiqueta <box>");

                auto objetoBoxTag = std::make_shared<ImTag::boxTag>(attrs, token.line);
                objetoBoxTag->tagName = token.value;
                aplicarAtributosGlobales(objetoBoxTag, attrs);
                verificarPadreEIncluir(objetoBoxTag);
                tagsAbiertos.push_back(objetoBoxTag);
            }
            else if (token.value == "select") {
                auto attrs = leerAtributos({"label", "bind", "onChange"}, {"bind"});
                esperar(lexer::TokenType::TAG_CLOSE, "Se esperaba '>' para cerrar la etiqueta <select>");

                auto objetoSelectTag = std::make_shared<ImTag::selectTag>(attrs, token.line);
                objetoSelectTag->tagName = token.value;
                aplicarAtributosGlobales(objetoSelectTag, attrs);
                verificarPadreEIncluir(objetoSelectTag);
                tagsAbiertos.push_back(objetoSelectTag);
            }
            else if (token.value == "option") {
                auto attrs = leerAtributos({"label"}, {"label"});
                esperar(lexer::TokenType::TAG_SELF_CLOSE, "Se esperaba '/>' para cerrar la etiqueta <option />");

                auto objetoOptionTag = std::make_shared<ImTag::optionTag>(attrs, token.line);
                objetoOptionTag->tagName = token.value;
                verificarPadreEIncluir(objetoOptionTag);
            }
            else if (token.value == "colorpicker") {
                auto attrs = leerAtributos({"label", "bind", "alpha", "noInputs", "onChange"}, {"bind"});
                esperar(lexer::TokenType::TAG_SELF_CLOSE, "Se esperaba '/>' para cerrar la etiqueta <colorpicker />");

                auto objetoColorTag = std::make_shared<ImTag::colorPickerTag>(attrs, token.line);
                objetoColorTag->tagName = token.value;
                aplicarAtributosGlobales(objetoColorTag, attrs);
                verificarPadreEIncluir(objetoColorTag);
            }
            else {
                throw std::runtime_error(
                    "Error de sintaxis en línea " + std::to_string(token.line) + ": etiqueta desconocida '<" + token.value + ">'"
                );
            }
        }

        // Tag End  
        else if (token.type == lexer::TokenType::TAG_END) {
            if (tagsAbiertos.empty()) {
                throw std::runtime_error(
                    "Error de sintaxis en línea " + std::to_string(token.line) + ": etiqueta de cierre inesperada '</" + token.value + ">' sin apertura previa"
                );
            }
            if (tagsAbiertos.back()->tagName != token.value) {
                throw std::runtime_error(
                    "Error de sintaxis en línea " + std::to_string(token.line) + ": se esperaba '</" + tagsAbiertos.back()->tagName + ">' (abierto en línea " +
                    std::to_string(tagsAbiertos.back()->linea) + "), pero se encontró '</" + token.value + ">'"
                );
            }
            tagsAbiertos.pop_back();
        }
    }

    if (!tagsAbiertos.empty()) {
        auto ultimoSinCerrar = tagsAbiertos.back();
        throw std::runtime_error(
            "Error de sintaxis en línea " + std::to_string(ultimoSinCerrar->linea) +
            ": la etiqueta '<" + ultimoSinCerrar->tagName + ">' nunca fue cerrada con '</" +
            ultimoSinCerrar->tagName + ">'"
        );
    }

    return listaTagsPrincipales;
}

void Parser::verificarPadreEIncluir(std::shared_ptr<ImTag::Tag> objeto) {
    if (!tagsAbiertos.empty()) {
        tagsAbiertos.back()->hijos.push_back(objeto);
    } else {
        listaTagsPrincipales.push_back(objeto);
    }
}

lexer::Token Parser::esperar(lexer::TokenType tipoEsperado, const std::string& mensajeError) {
    if (cursor >= tokens.size() || tokens[cursor].type != tipoEsperado) {
        int numLinea = (cursor < tokens.size()) ? tokens[cursor].line : (!tokens.empty() ? tokens.back().line : 1);
        throw std::runtime_error("Error de sintaxis en línea " + std::to_string(numLinea) + ": " + mensajeError);
    }
    return tokens[cursor++]; // Consume el token esperado y avanza al siguiente
}

std::unordered_map<std::string, std::string> Parser::leerAtributos(
    const std::vector<std::string>& permitidos,
    const std::vector<std::string>& obligatorios
) {
    std::unordered_map<std::string, std::string> mapa;

    // Lee todos los atributos mientras vengan identificadores
    while (cursor < tokens.size() && tokens[cursor].type == lexer::TokenType::IDENTIFIER) {
        std::string nombre = tokens[cursor++].value;
        esperar(lexer::TokenType::EQUAL, "Se esperaba '=' después de " + nombre);
        std::string valor = esperar(lexer::TokenType::STRING, "Se esperaba valor entre comillas").value;

        // Comprueba si está en la lista de permitidos o es atributo global (id, class, style, disabled, activeClass, activeWhen)
        bool valido = (nombre == "id" || nombre == "class" || nombre == "style" ||
                       nombre == "disabled" || nombre == "activeClass" || nombre == "activeWhen");
        if (!valido) {
            for (const auto& p : permitidos) {
                if (p == nombre) {
                    valido = true;
                    break;
                }
            }
        }
        if (!valido) {
            printf("Aviso en línea %d: atributo '%s' no es válido para este tag\n", tokens[cursor - 1].line, nombre.c_str());
        }

        mapa[nombre] = valor;
    }

    // Comprueba los atributos obligatorios
    for (const auto& ob : obligatorios) {
        if (mapa.find(ob) == mapa.end()) {
            int numLinea = (cursor < tokens.size()) ? tokens[cursor].line : (!tokens.empty() ? tokens.back().line : 1);
            throw std::runtime_error(
                "Error de sintaxis en línea " + std::to_string(numLinea) +
                ": falta el atributo obligatorio '" + ob + "'"
            );
        }
    }

    return mapa;
}

void Parser::aplicarAtributosGlobales(
    std::shared_ptr<ImTag::Tag> objeto,
    const std::unordered_map<std::string, std::string>& attrs
) {
    auto itId = attrs.find("id");
    if (itId != attrs.end()) {
        objeto->id = itId->second;
    }

    auto itClass = attrs.find("class");
    if (itClass != attrs.end()) {
        std::istringstream ss(itClass->second);
        std::string cls;
        while (ss >> cls) {
            objeto->clases.push_back(cls);
        }
    }

    auto itStyle = attrs.find("style");
    if (itStyle != attrs.end() && !itStyle->second.empty()) {
        ImTag::StyleParser styleParser;
        objeto->inlineStyle = styleParser.parseInline(itStyle->second);
    }

    auto itDisabled = attrs.find("disabled");
    if (itDisabled != attrs.end() && itDisabled->second == "true") {
        objeto->disabled = true;
    }

    auto itActiveClass = attrs.find("activeClass");
    if (itActiveClass != attrs.end()) {
        std::istringstream ss(itActiveClass->second);
        std::string cls;
        while (ss >> cls) {
            objeto->activeClasses.push_back(cls);
        }
    }

    auto itActiveWhen = attrs.find("activeWhen");
    if (itActiveWhen != attrs.end()) {
        objeto->activeWhen = itActiveWhen->second;
    }
}

void Parser::procesarBloqueStyle(const std::string& cssCode, int linea) {
    ImTag::StyleParser styleParser;
    ImTag::StyleSheet nuevo = styleParser.parse(cssCode, linea, styleSheet.variables);

    for (const auto& [nombreVar, valorVar] : nuevo.variables) {
        styleSheet.variables[nombreVar] = valorVar;
    }
    for (const auto& [selector, regla] : nuevo.reglas) {
        for (const auto& [prop, val] : regla.normal) {
            styleSheet.reglas[selector].normal[prop] = val;
        }
        for (const auto& [prop, val] : regla.hover) {
            styleSheet.reglas[selector].hover[prop] = val;
        }
        for (const auto& [prop, val] : regla.active) {
            styleSheet.reglas[selector].active[prop] = val;
        }
    }
}

void Parser::procesarLinkExterno(const std::string& href, int linea) {
    std::filesystem::path ruta(href);
    if (ruta.is_relative() && !baseDir.empty()) {
        ruta = std::filesystem::path(baseDir) / ruta;
    }

    std::ifstream archivo(ruta);
    if (!archivo.is_open()) {
        throw std::runtime_error(
            "Error en línea " + std::to_string(linea) +
            ": no se pudo abrir la hoja de estilos '" + ruta.string() + "'"
        );
    }

    std::string cssCode((std::istreambuf_iterator<char>(archivo)), std::istreambuf_iterator<char>());
    try {
        procesarBloqueStyle(cssCode, 1);
    } catch (const std::exception& e) {
        throw std::runtime_error(
            "En '" + ruta.string() + "' (enlazado en línea " + std::to_string(linea) + "): " + e.what()
        );
    }
}

} // namespace parser