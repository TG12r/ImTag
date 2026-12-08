#pragma once

#include "ImTag/utils/unidades.hpp"
#include <algorithm>
#include <cctype>
#include <iomanip>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace ImTag {

namespace detail {

    inline std::string trimCss(const std::string& s) {
        size_t inicio = s.find_first_not_of(" \t\r\n");
        if (inicio == std::string::npos) return "";
        size_t fin = s.find_last_not_of(" \t\r\n");
        return s.substr(inicio, fin - inicio + 1);
    }

    inline std::string toLowerCss(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char ch) {
            return static_cast<char>(std::tolower(ch));
        });
        return s;
    }

    inline std::string formatFloatLiteral(float v) {
        if (v < 0.0f) v = 0.0f;
        if (v > 1.0f) v = 1.0f;
        std::ostringstream oss;
        oss.imbue(std::locale::classic());
        oss << std::fixed << std::setprecision(3) << v << 'f';
        return oss.str();
    }

    inline std::string makeImVec4String(float r, float g, float b, float a) {
        return "ImVec4(" +
               formatFloatLiteral(r) + ", " +
               formatFloatLiteral(g) + ", " +
               formatFloatLiteral(b) + ", " +
               formatFloatLiteral(a) + ")";
    }

} // namespace detail

    inline std::string colorToImVec4(const std::string& cssColor) {
        std::string limpio = detail::toLowerCss(detail::trimCss(cssColor));
        if (limpio.empty()) {
            throw std::runtime_error("Color CSS vacio");
        }

        // 1. Nombres básicos de colores
        static const std::unordered_map<std::string, std::string> coloresNombrados = {
            {"red",         "ImVec4(1.000f, 0.000f, 0.000f, 1.000f)"},
            {"green",       "ImVec4(0.000f, 1.000f, 0.000f, 1.000f)"},
            {"blue",        "ImVec4(0.000f, 0.000f, 1.000f, 1.000f)"},
            {"white",       "ImVec4(1.000f, 1.000f, 1.000f, 1.000f)"},
            {"black",       "ImVec4(0.000f, 0.000f, 0.000f, 1.000f)"},
            {"yellow",      "ImVec4(1.000f, 1.000f, 0.000f, 1.000f)"},
            {"gray",        "ImVec4(0.502f, 0.502f, 0.502f, 1.000f)"},
            {"grey",        "ImVec4(0.502f, 0.502f, 0.502f, 1.000f)"},
            {"transparent", "ImVec4(0.000f, 0.000f, 0.000f, 0.000f)"}
        };

        auto itNombre = coloresNombrados.find(limpio);
        if (itNombre != coloresNombrados.end()) {
            return itNombre->second;
        }

        // 2. Formato Hexadecimal: #RGB, #RGBA, #RRGGBB, #RRGGBBAA
        if (limpio[0] == '#') {
            std::string hex = limpio.substr(1);
            for (char ch : hex) {
                if (!std::isxdigit(static_cast<unsigned char>(ch))) {
                    throw std::runtime_error("Color hexadecimal CSS invalido: " + cssColor);
                }
            }

            if (hex.size() == 3) {
                hex = std::string() + hex[0] + hex[0] + hex[1] + hex[1] + hex[2] + hex[2] + "ff";
            } else if (hex.size() == 4) {
                hex = std::string() + hex[0] + hex[0] + hex[1] + hex[1] + hex[2] + hex[2] + hex[3] + hex[3];
            } else if (hex.size() == 6) {
                hex += "ff";
            } else if (hex.size() != 8) {
                throw std::runtime_error("Longitud hexadecimal CSS invalida: " + cssColor);
            }

            float r = static_cast<float>(std::stoi(hex.substr(0, 2), nullptr, 16)) / 255.0f;
            float g = static_cast<float>(std::stoi(hex.substr(2, 2), nullptr, 16)) / 255.0f;
            float b = static_cast<float>(std::stoi(hex.substr(4, 2), nullptr, 16)) / 255.0f;
            float a = static_cast<float>(std::stoi(hex.substr(6, 2), nullptr, 16)) / 255.0f;
            return detail::makeImVec4String(r, g, b, a);
        }

        // 3. Formato rgb(r, g, b) y rgba(r, g, b, a)
        bool esRgba = (limpio.rfind("rgba(", 0) == 0);
        bool esRgb = (!esRgba && limpio.rfind("rgb(", 0) == 0);
        if ((esRgb || esRgba) && limpio.back() == ')') {
            size_t inicioParen = limpio.find('(');
            std::string contenido = limpio.substr(inicioParen + 1, limpio.size() - inicioParen - 2);
            std::stringstream ss(contenido);
            std::string parte;
            std::vector<float> valores;

            while (std::getline(ss, parte, ',')) {
                std::string p = detail::trimCss(parte);
                if (p.empty()) {
                    throw std::runtime_error("Color CSS rgb/rgba mal formado: " + cssColor);
                }
                try {
                    valores.push_back(std::stof(p));
                } catch (...) {
                    throw std::runtime_error("Componente numerico invalido en color CSS: " + cssColor);
                }
            }

            if (esRgb && valores.size() == 3) {
                return detail::makeImVec4String(
                    valores[0] / 255.0f,
                    valores[1] / 255.0f,
                    valores[2] / 255.0f,
                    1.0f
                );
            }
            if (esRgba && valores.size() == 4) {
                return detail::makeImVec4String(
                    valores[0] / 255.0f,
                    valores[1] / 255.0f,
                    valores[2] / 255.0f,
                    valores[3]
                );
            }
            throw std::runtime_error("Cantidad incorrecta de argumentos en color CSS: " + cssColor);
        }

        throw std::runtime_error("Formato de color CSS no soportado: " + cssColor);
    }

    inline std::string parseImVec2(const std::string& val) {
        std::istringstream ss(val);
        std::string token;
        std::vector<std::string> partes;
        while (ss >> token) {
            partes.push_back(token);
        }

        if (partes.empty()) {
            throw std::runtime_error("Valor ImVec2 CSS vacio");
        }

        if (partes.size() == 1) {
            std::string x = unidadesDeMedida(partes[0], false);
            std::string y = unidadesDeMedida(partes[0], true);
            return "ImVec2(" + x + ", " + y + ")";
        }

        // En CSS con 2 valores: primero vertical (Y), segundo horizontal (X)
        std::string y = unidadesDeMedida(partes[0], true);
        std::string x = unidadesDeMedida(partes[1], false);
        return "ImVec2(" + x + ", " + y + ")";
    }

    inline std::string parseScalarFloat(const std::string& val) {
        std::string limpio = detail::trimCss(val);
        if (limpio.empty()) {
            throw std::runtime_error("Valor numerico CSS vacio");
        }
        if (limpio.back() == '%') {
            float num = std::stof(limpio.substr(0, limpio.size() - 1));
            std::ostringstream oss;
            oss.imbue(std::locale::classic());
            oss << std::fixed << std::setprecision(3) << (num / 100.0f) << 'f';
            return oss.str();
        }
        return unidadesDeMedida(limpio, false);
    }

    struct GradientSpec {
        std::string topLeft;
        std::string topRight;
        std::string botRight;
        std::string botLeft;
    };

    inline bool esGradienteCss(const std::string& val) {
        std::string low = detail::toLowerCss(detail::trimCss(val));
        return low.rfind("linear-gradient(", 0) == 0 && !low.empty() && low.back() == ')';
    }

    inline std::string colorToImU32(const std::string& cssColor) {
        return "ImGui::ColorConvertFloat4ToU32(" + colorToImVec4(cssColor) + ")";
    }

    inline GradientSpec parseLinearGradient(const std::string& cssVal) {
        std::string limpio = detail::trimCss(cssVal);
        if (!esGradienteCss(limpio)) {
            throw std::runtime_error("Gradiente CSS invalido: " + cssVal);
        }

        size_t inicioParen = limpio.find('(');
        std::string contenido = limpio.substr(inicioParen + 1, limpio.size() - inicioParen - 2);

        std::vector<std::string> args;
        std::string actual;
        int prof = 0;
        for (char c : contenido) {
            if (c == '(') prof++;
            else if (c == ')') prof--;
            if (c == ',' && prof == 0) {
                std::string t = detail::trimCss(actual);
                if (!t.empty()) args.push_back(t);
                actual.clear();
            } else {
                actual += c;
            }
        }
        std::string t = detail::trimCss(actual);
        if (!t.empty()) args.push_back(t);

        std::string dir = "to bottom";
        size_t idxColor = 0;
        if (args.size() >= 3) {
            std::string primera = detail::toLowerCss(args[0]);
            if (primera.rfind("to ", 0) == 0 || primera.find("deg") != std::string::npos) {
                dir = primera;
                idxColor = 1;
            }
        }

        if (args.size() - idxColor < 2) {
            throw std::runtime_error("linear-gradient requiere al menos 2 colores: " + cssVal);
        }

        std::string c1 = colorToImU32(args[idxColor]);
        std::string c2 = colorToImU32(args[idxColor + 1]);

        if (dir == "to right" || dir == "90deg") {
            return {c1, c2, c2, c1};
        }
        if (dir == "to left" || dir == "270deg") {
            return {c2, c1, c1, c2};
        }
        if (dir == "to top" || dir == "0deg") {
            return {c2, c2, c1, c1};
        }
        // "to bottom" / "180deg" por defecto
        return {c1, c1, c2, c2};
    }

} // namespace ImTag
