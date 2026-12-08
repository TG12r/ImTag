#include "ImTag/style/style_parser.hpp"
#include <algorithm>
#include <cctype>
#include <sstream>
#include <stdexcept>

namespace ImTag {

namespace {

std::string trim(const std::string& s) {
    size_t inicio = s.find_first_not_of(" \t\r\n");
    if (inicio == std::string::npos) return "";
    size_t fin = s.find_last_not_of(" \t\r\n");
    return s.substr(inicio, fin - inicio + 1);
}

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return s;
}

std::vector<std::string> dividirSelectores(const std::string& selectorCompleto) {
    std::vector<std::string> resultado;
    std::stringstream ss(selectorCompleto);
    std::string parte;
    while (std::getline(ss, parte, ',')) {
        std::string limpio = trim(parte);
        if (!limpio.empty()) {
            resultado.push_back(limpio);
        }
    }
    return resultado;
}

bool esSelectorAnidado(const std::string& cssCode, size_t pos) {
    for (size_t j = pos; j < cssCode.length(); ++j) {
        char ch = cssCode[j];
        if (ch == '{') return true;
        if (ch == ';' || ch == '}') return false;
    }
    return false;
}

bool esLongitudCss(const std::string& tok) {
    if (tok.empty()) return false;
    return std::isdigit(static_cast<unsigned char>(tok[0])) || tok[0] == '-' || tok[0] == '.';
}

std::vector<std::string> dividirEspaciosRespetandoParen(const std::string& val) {
    std::vector<std::string> tokens;
    std::string actual;
    int prof = 0;
    for (char c : val) {
        if (c == '(') prof++;
        else if (c == ')' && prof > 0) prof--;
        if (std::isspace(static_cast<unsigned char>(c)) && prof == 0) {
            if (!actual.empty()) {
                tokens.push_back(actual);
                actual.clear();
            }
        } else {
            actual += c;
        }
    }
    if (!actual.empty()) tokens.push_back(actual);
    return tokens;
}

void expandirPropiedad(
    const std::string& prop,
    const std::string& val,
    StyleProperties& destino
) {
    if (prop == "background") {
        destino["background-color"] = val;
        return;
    }

    if (prop == "border") {
        std::string low = toLower(trim(val));
        if (low == "none" || low == "0" || low == "0px") {
            destino["border-width"] = "0px";
            return;
        }
        for (const auto& tok : dividirEspaciosRespetandoParen(val)) {
            std::string lowTok = toLower(tok);
            if (lowTok == "solid" || lowTok == "dashed" || lowTok == "dotted") {
                continue;
            }
            if (esLongitudCss(tok)) {
                destino["border-width"] = tok;
            } else {
                destino["border-color"] = tok;
            }
        }
        return;
    }

    if (prop == "margin") {
        std::istringstream ss(val);
        std::string tok;
        std::vector<std::string> partes;
        while (ss >> tok) {
            partes.push_back(tok);
        }
        if (partes.size() == 1) {
            destino["margin-top"] = partes[0];
            destino["margin-bottom"] = partes[0];
        } else if (partes.size() == 2) {
            destino["margin-top"] = partes[0];
            destino["margin-bottom"] = partes[0];
            if (toLower(partes[1]) == "auto") {
                destino["align-self"] = "center";
            }
        } else if (partes.size() == 4) {
            destino["margin-top"] = partes[0];
            destino["margin-bottom"] = partes[2];
            if (toLower(partes[1]) == "auto" && toLower(partes[3]) == "auto") {
                destino["align-self"] = "center";
            } else if (toLower(partes[3]) == "auto") {
                destino["align-self"] = "right";
            }
        }
        return;
    }

    if (prop == "margin-left" && toLower(trim(val)) == "auto") {
        destino["align-self"] = "right";
        return;
    }

    destino[prop] = val;
}

void guardarPropiedadesEnSelector(
    StyleSheet& sheet,
    const std::string& sel,
    const StyleProperties& props
) {
    if (sel == ":root") {
        for (const auto& [prop, val] : props) {
            sheet.variables[prop] = val;
        }
    } else if (sel.size() > 6 && sel.substr(sel.size() - 6) == ":hover") {
        std::string base = trim(sel.substr(0, sel.size() - 6));
        for (const auto& [prop, val] : props) {
            sheet.reglas[base].hover[prop] = val;
        }
    } else if (sel.size() > 7 && sel.substr(sel.size() - 7) == ":active") {
        std::string base = trim(sel.substr(0, sel.size() - 7));
        for (const auto& [prop, val] : props) {
            sheet.reglas[base].active[prop] = val;
        }
    } else {
        for (const auto& [prop, val] : props) {
            sheet.reglas[sel].normal[prop] = val;
        }
    }
}

} // namespace

std::string StyleParser::limpiarComentarios(const std::string& cssCode) {
    std::string resultado;
    resultado.reserve(cssCode.size());
    bool enComentario = false;
    size_t i = 0;

    while (i < cssCode.length()) {
        if (!enComentario) {
            if (cssCode[i] == '/' && i + 1 < cssCode.length() && cssCode[i + 1] == '*') {
                enComentario = true;
                i += 2;
                continue;
            }
            resultado += cssCode[i];
            i++;
        } else {
            if (cssCode[i] == '*' && i + 1 < cssCode.length() && cssCode[i + 1] == '/') {
                enComentario = false;
                i += 2;
                continue;
            }
            if (cssCode[i] == '\n') {
                resultado += '\n';
            }
            i++;
        }
    }

    if (enComentario) {
        throw std::runtime_error("Error de sintaxis en CSS: comentario '/*' sin cerrar");
    }

    return resultado;
}

std::vector<StyleToken> StyleParser::tokenizar(const std::string& cssCode, int lineaBase) {
    size_t i = 0;
    int linea = lineaBase;
    int nivelBloque = 0;
    bool esperandoValor = false;
    std::vector<StyleToken> tokens;

    while (i < cssCode.length()) {
        char c = cssCode[i];

        if (c == '\n') {
            linea++;
        }
        if (std::isspace(static_cast<unsigned char>(c))) {
            i++;
            continue;
        }

        if (c == '{') {
            tokens.push_back(StyleToken{StyleTokenType::LBRACE, "{", linea});
            nivelBloque++;
            esperandoValor = false;
            i++;
            continue;
        }
        if (c == '}') {
            if (nivelBloque <= 0) {
                throw std::runtime_error(
                    "Error de sintaxis en CSS (línea " + std::to_string(linea) + "): '}' inesperado"
                );
            }
            tokens.push_back(StyleToken{StyleTokenType::RBRACE, "}", linea});
            nivelBloque--;
            esperandoValor = false;
            i++;
            continue;
        }

        if (nivelBloque > 0) {
            if (c == ':' && !esperandoValor && !esSelectorAnidado(cssCode, i)) {
                tokens.push_back(StyleToken{StyleTokenType::COLON, ":", linea});
                esperandoValor = true;
                i++;
                continue;
            }
            if (c == ';') {
                tokens.push_back(StyleToken{StyleTokenType::SEMICOLON, ";", linea});
                esperandoValor = false;
                i++;
                continue;
            }

            if (esperandoValor) {
                int lineaInicio = linea;
                std::string valor;
                while (i < cssCode.length() && cssCode[i] != ';' && cssCode[i] != '}') {
                    if (cssCode[i] == '\n') {
                        linea++;
                    }
                    valor += cssCode[i];
                    i++;
                }
                valor = trim(valor);
                tokens.push_back(StyleToken{StyleTokenType::VALUE, valor, lineaInicio});
                esperandoValor = false;
            } else if (esSelectorAnidado(cssCode, i)) {
                int lineaInicio = linea;
                std::string selector;
                while (i < cssCode.length() && cssCode[i] != '{' && cssCode[i] != '}') {
                    if (cssCode[i] == '\n') {
                        linea++;
                    }
                    selector += cssCode[i];
                    i++;
                }
                selector = trim(selector);
                if (!selector.empty()) {
                    tokens.push_back(StyleToken{StyleTokenType::IDENT, selector, lineaInicio});
                }
            } else {
                int lineaInicio = linea;
                std::string prop;
                while (i < cssCode.length() && cssCode[i] != ':' && cssCode[i] != '}' &&
                       cssCode[i] != ';' && !std::isspace(static_cast<unsigned char>(cssCode[i]))) {
                    prop += cssCode[i];
                    i++;
                }
                if (!prop.empty()) {
                    tokens.push_back(StyleToken{StyleTokenType::IDENT, prop, lineaInicio});
                }
            }
        } else {
            int lineaInicio = linea;
            std::string selector;
            while (i < cssCode.length() && cssCode[i] != '{' && cssCode[i] != '}') {
                if (cssCode[i] == '\n') {
                    linea++;
                }
                selector += cssCode[i];
                i++;
            }
            selector = trim(selector);
            if (!selector.empty()) {
                tokens.push_back(StyleToken{StyleTokenType::IDENT, selector, lineaInicio});
            }
        }
    }

    tokens.push_back(StyleToken{StyleTokenType::END_OF_FILE, "", linea});
    return tokens;
}

std::string StyleParser::resolverVariables(
    const std::string& valor,
    const std::unordered_map<std::string, std::string>& variables
) {
    std::string resultado = valor;
    int iteraciones = 0;

    while (true) {
        size_t inicio = resultado.find("var(");
        if (inicio == std::string::npos) {
            break;
        }
        if (++iteraciones > 32) {
            throw std::runtime_error("Error en ImCSS: referencia circular detectada en variables var(...)");
        }

        size_t fin = resultado.find(')', inicio);
        if (fin == std::string::npos) {
            throw std::runtime_error("Error de sintaxis en CSS: falta ')' al cerrar var(...)");
        }

        std::string nombreVar = trim(resultado.substr(inicio + 4, fin - (inicio + 4)));
        auto it = variables.find(nombreVar);
        if (it == variables.end()) {
            throw std::runtime_error("Error en CSS: variable no definida '" + nombreVar + "'");
        }

        resultado.replace(inicio, fin - inicio + 1, it->second);
    }

    return resultado;
}

StyleSheet StyleParser::parse(
    const std::string& cssCode,
    int lineaBase,
    const std::unordered_map<std::string, std::string>& variablesIniciales
) {
    std::string limpio = limpiarComentarios(cssCode);
    std::vector<StyleToken> tokens = tokenizar(limpio, lineaBase);
    StyleSheet sheet;
    sheet.variables = variablesIniciales;
    size_t cursor = 0;

    auto parsearBloque = [&](auto& self, const std::vector<std::string>& padres) -> void {
        if (tokens[cursor].type != StyleTokenType::IDENT) {
            throw std::runtime_error(
                "Error de sintaxis en CSS (línea " + std::to_string(tokens[cursor].line) + "): se esperaba un selector"
            );
        }
        std::string selectorCompleto = tokens[cursor].value;
        int lineaSelector = tokens[cursor].line;
        cursor++;

        if (cursor >= tokens.size() || tokens[cursor].type != StyleTokenType::LBRACE) {
            throw std::runtime_error(
                "Error de sintaxis en CSS (línea " + std::to_string(lineaSelector) + "): se esperaba '{' después del selector '" + selectorCompleto + "'"
            );
        }
        cursor++; // consumir '{'

        std::vector<std::string> selectoresActuales;
        std::vector<std::string> propios = dividirSelectores(selectorCompleto);
        if (padres.empty()) {
            selectoresActuales = propios;
        } else {
            for (const auto& padre : padres) {
                for (const auto& hijo : propios) {
                    if (hijo[0] == '&') {
                        selectoresActuales.push_back(padre + hijo.substr(1));
                    } else {
                        selectoresActuales.push_back(hijo);
                    }
                }
            }
        }

        StyleProperties propiedadesLeidas;

        while (cursor < tokens.size() &&
               tokens[cursor].type != StyleTokenType::RBRACE &&
               tokens[cursor].type != StyleTokenType::END_OF_FILE) {
            if (tokens[cursor].type == StyleTokenType::IDENT &&
                cursor + 1 < tokens.size() &&
                tokens[cursor + 1].type == StyleTokenType::LBRACE) {
                self(self, selectoresActuales);
                continue;
            }

            if (tokens[cursor].type != StyleTokenType::IDENT) {
                throw std::runtime_error(
                    "Error de sintaxis en CSS (línea " + std::to_string(tokens[cursor].line) +
                    "): se esperaba nombre de propiedad"
                );
            }
            std::string propiedad = tokens[cursor].value;
            int lineaProp = tokens[cursor].line;
            cursor++;

            if (cursor >= tokens.size() || tokens[cursor].type != StyleTokenType::COLON) {
                throw std::runtime_error(
                    "Error de sintaxis en CSS (línea " + std::to_string(lineaProp) +
                    "): se esperaba ':' después de '" + propiedad + "'"
                );
            }
            cursor++; // consumir ':'

            if (cursor >= tokens.size() || tokens[cursor].type != StyleTokenType::VALUE) {
                throw std::runtime_error(
                    "Error de sintaxis en CSS (línea " + std::to_string(lineaProp) +
                    "): se esperaba un valor para la propiedad '" + propiedad + "'"
                );
            }
            std::string valor = tokens[cursor].value;
            cursor++;

            if (cursor < tokens.size() && tokens[cursor].type == StyleTokenType::SEMICOLON) {
                cursor++; // consumir ';' opcional
            }

            std::string valorFinal = resolverVariables(valor, sheet.variables);
            expandirPropiedad(propiedad, valorFinal, propiedadesLeidas);
        }

        if (cursor >= tokens.size() || tokens[cursor].type != StyleTokenType::RBRACE) {
            throw std::runtime_error(
                "Error de sintaxis en CSS (línea " + std::to_string(lineaSelector) +
                "): falta '}' para cerrar la regla '" + selectorCompleto + "'"
            );
        }
        cursor++; // consumir '}'

        for (const auto& sel : selectoresActuales) {
            guardarPropiedadesEnSelector(sheet, sel, propiedadesLeidas);
        }
    };

    while (cursor < tokens.size() && tokens[cursor].type != StyleTokenType::END_OF_FILE) {
        parsearBloque(parsearBloque, {});
    }

    return sheet;
}

StyleProperties StyleParser::parseInline(const std::string& inlineStyle) {
    if (trim(inlineStyle).empty()) {
        return {};
    }
    StyleSheet sheet = parse("inline { " + inlineStyle + " }", 1);
    return sheet.reglas["inline"].normal;
}

} // namespace ImTag
