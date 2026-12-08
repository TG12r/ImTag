#include "ImTag/generator/generator.hpp"
#include "ImTag/lexer/lexer.hpp"
#include "ImTag/parser/parser.hpp"
#include "ImTag/style/style_parser.hpp"
#include "ImTag/style/style_values.hpp"
#include "ImTag/utils/unidades.hpp"
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

int pruebasTotales = 0;
int pruebasFallidas = 0;

void verificar(bool condicion, const std::string& mensaje) {
    if (!condicion) {
        throw std::runtime_error("Fallo de asercion: " + mensaje);
    }
}

void verificarLanzaError(const std::function<void()>& fn, const std::string& mensaje) {
    bool lanzo = false;
    try {
        fn();
    } catch (const std::runtime_error&) {
        lanzo = true;
    }
    if (!lanzo) {
        throw std::runtime_error("Se esperaba std::runtime_error: " + mensaje);
    }
}

void ejecutarTest(const std::string& nombre, const std::function<void()>& fn) {
    pruebasTotales++;
    try {
        fn();
        std::cout << "[PASS] " << nombre << "\n";
    } catch (const std::exception& e) {
        pruebasFallidas++;
        std::cout << "[FAIL] " << nombre << " -> " << e.what() << "\n";
    }
}

} // namespace

int main() {
    // =========================================================================
    // 1. TESTS DEL LEXER
    // =========================================================================
    ejecutarTest("Lexer: conserva includes, templates C++ y comparaciones", []() {
        std::string codigo =
            "#include <iostream>\n"
            "std::vector<int> numeros;\n"
            "std::shared_ptr<MiClase> ptr;\n"
            "if (a < b && c > d) {}\n";

        auto tokens = lexer::tokenizer(codigo);
        verificar(tokens.size() == 2, "Debe haber solo RAW_CPP y END_OF_FILE");
        verificar(tokens[0].type == lexer::TokenType::RAW_CPP, "Primer token debe ser RAW_CPP");
        verificar(tokens[1].type == lexer::TokenType::END_OF_FILE, "Ultimo token debe ser END_OF_FILE");
        verificar(tokens[0].value == codigo, "El codigo C++ debe quedar intacto");
    });

    ejecutarTest("Lexer: tokeniza ventana y boton autocerrado", []() {
        std::string codigo = "<window name=\"Main\">\n<button name=\"OK\" />\n</window>";
        auto tokens = lexer::tokenizer(codigo);

        int openCount = 0;
        int selfCloseCount = 0;
        int endCount = 0;
        for (const auto& t : tokens) {
            if (t.type == lexer::TokenType::TAG_OPEN) openCount++;
            if (t.type == lexer::TokenType::TAG_SELF_CLOSE) selfCloseCount++;
            if (t.type == lexer::TokenType::TAG_END) endCount++;
        }

        verificar(openCount == 2, "Debe detectar 2 TAG_OPEN (window y button)");
        verificar(selfCloseCount == 1, "Debe detectar 1 TAG_SELF_CLOSE (button)");
        verificar(endCount == 1, "Debe detectar 1 TAG_END (</window>)");
    });

    ejecutarTest("Lexer: recupera modo normal si falta '>' antes de '</window>'", []() {
        std::string codigo = "<window name=\"Hola\"\n</window>";
        auto tokens = lexer::tokenizer(codigo);

        bool encontroTagEnd = false;
        for (const auto& t : tokens) {
            if (t.type == lexer::TokenType::TAG_END && t.value == "window") {
                encontroTagEnd = true;
            }
        }
        verificar(encontroTagEnd, "Debe detectar </window> como TAG_END y no como atributo");
    });


    // =========================================================================
    // 2. TESTS DEL PARSER
    // =========================================================================
    ejecutarTest("Parser: construye arbol padre-hijo y ventanas anidadas", []() {
        std::string codigo =
            "// Inicio\n"
            "<window name=\"Padre\">\n"
            "  <text value=\"Hola\" />\n"
            "  <window name=\"Hija\">\n"
            "    <button name=\"OK\" onClick=\"accion()\" />\n"
            "  </window>\n"
            "</window>\n"
            "// Fin\n";

        auto tokens = lexer::tokenizer(codigo);
        parser::Parser p(tokens);
        auto arbol = p.parse();

        verificar(arbol.size() == 3, "Debe haber 3 nodos raiz: CppTag, windowTag y CppTag");
        verificar(arbol[1]->tagName == "window", "El nodo central debe ser window");
        verificar(arbol[1]->hijos.size() >= 2, "La ventana Padre debe contener hijos");

        bool encontroHija = false;
        for (const auto& h : arbol[1]->hijos) {
            if (h->tagName == "window") {
                encontroHija = true;
                verificar(!h->hijos.empty(), "La ventana Hija debe contener al menos el boton");
            }
        }
        verificar(encontroHija, "Debe existir la subventana Hija dentro de Padre");
    });

    ejecutarTest("Parser: detecta falta de atributo obligatorio", []() {
        auto tokens = lexer::tokenizer("<window width=\"400\"></window>");
        parser::Parser p(tokens);
        verificarLanzaError([&]() { p.parse(); }, "Falta atributo obligatorio 'name' en <window>");
    });

    ejecutarTest("Parser: detecta etiqueta sin cierre '>'", []() {
        auto tokens = lexer::tokenizer("<window name=\"Hola\"\n</window>");
        parser::Parser p(tokens);
        verificarLanzaError([&]() { p.parse(); }, "Falta '>' al final de <window>");
    });

    ejecutarTest("Parser: detecta etiqueta desconocida", []() {
        std::vector<lexer::Token> tokens = {
            {lexer::TokenType::TAG_OPEN, "etiquetaFalsa", 1, 1},
            {lexer::TokenType::TAG_CLOSE, ">", 1, 15},
            {lexer::TokenType::END_OF_FILE, "", 1, 16}
        };
        parser::Parser p(tokens);
        verificarLanzaError([&]() { p.parse(); }, "Etiqueta desconocida debe lanzar error");
    });

    ejecutarTest("Parser: detecta etiqueta abierta sin cerrar al final del archivo", []() {
        auto tokens = lexer::tokenizer("<window name=\"Abierta\">\n<text value=\"Hola\" />");
        parser::Parser p(tokens);
        verificarLanzaError([&]() { p.parse(); }, "Falta </window> al final");
    });

    ejecutarTest("Parser: detecta cierre inesperado sin apertura previa", []() {
        auto tokens = lexer::tokenizer("</window>");
        parser::Parser p(tokens);
        verificarLanzaError([&]() { p.parse(); }, "</window> suelto debe lanzar error");
    });

    ejecutarTest("Parser: detecta cierre que no coincide con la etiqueta abierta", []() {
        std::vector<lexer::Token> tokens = {
            {lexer::TokenType::TAG_OPEN, "window", 1, 1},
            {lexer::TokenType::IDENTIFIER, "name", 1, 9},
            {lexer::TokenType::EQUAL, "=", 1, 13},
            {lexer::TokenType::STRING, "A", 1, 14},
            {lexer::TokenType::TAG_CLOSE, ">", 1, 17},
            {lexer::TokenType::TAG_END, "button", 2, 1},
            {lexer::TokenType::END_OF_FILE, "", 2, 10}
        };
        parser::Parser p(tokens);
        verificarLanzaError([&]() { p.parse(); }, "Cierre </button> cuando estaba abierto <window>");
    });


    // =========================================================================
    // 3. TESTS DE UNIDADES DE MEDIDA
    // =========================================================================
    ejecutarTest("Unidades: convierte px, numeros, vw, vh y %", []() {
        verificar(ImTag::unidadesDeMedida("400") == "400.0f", "Numero entero -> 400.0f");
        verificar(ImTag::unidadesDeMedida("250px") == "250.0f", "px -> 250.0f");
        verificar(ImTag::unidadesDeMedida("50vw").find("__imtag_vw") != std::string::npos, "vw debe usar __imtag_vw");
        verificar(ImTag::unidadesDeMedida("80vh", true).find("__imtag_vh") != std::string::npos, "vh debe usar __imtag_vh");
        verificar(ImTag::unidadesDeMedida("100%", false).find("GetContentRegionAvail().x") != std::string::npos, "% horizontal");
        verificar(ImTag::unidadesDeMedida("50%", true).find("GetContentRegionAvail().y") != std::string::npos, "% vertical");
    });

    // =========================================================================
    // 4. TESTS DEL GENERADOR DE CODIGO C++
    // =========================================================================
    ejecutarTest("Generator: no inyecta contexto si solo hay C++ puro", []() {
        auto tokens = lexer::tokenizer("int main() { return 0; }");
        parser::Parser p(tokens);
        auto arbol = p.parse();
        std::string cpp = ImTag::generarCodigoCpp(arbol);

        verificar(cpp.find("__imtag_vp") == std::string::npos, "No debe inyectar __imtag_vp sin tags ImTag");
        verificar(cpp == "int main() { return 0; }", "El C++ puro debe salir identico");
    });

    ejecutarTest("Generator: inyecta contexto una sola vez y traduce widgets", []() {
        std::string codigo =
            "// pre\n"
            "<window name=\"Test\" width=\"50vw\" height=\"80vh\">\n"
            "  <text value=\"Hola\" />\n"
            "  <separator />\n"
            "  <spacing />\n"
            "  <sameline />\n"
            "  <button name=\"Btn\" onClick=\"fn()\" />\n"
            "  <slider label=\"Vol\" bind=\"vol\" min=\"0.0f\" max=\"1.0f\" />\n"
            "  <checkbox name=\"Activo\" bind=\"activo\" />\n"
            "  <input label=\"Nombre\" bind=\"buf\" />\n"
            "</window>\n"
            "<window name=\"Segunda\"></window>";

        auto tokens = lexer::tokenizer(codigo);
        parser::Parser p(tokens);
        auto arbol = p.parse();
        std::string cpp = ImTag::generarCodigoCpp(arbol);

        size_t primera = cpp.find("__imtag_vp");
        size_t segunda = cpp.find("const ImGuiViewport* __imtag_vp", primera + 1);
        verificar(primera != std::string::npos, "Debe inyectar __imtag_vp");
        verificar(segunda == std::string::npos, "No debe declarar __imtag_vp mas de una vez");

        verificar(cpp.find("ImGui::Begin(\"Test\"") != std::string::npos, "Debe generar ImGui::Begin");
        verificar(cpp.find("ImGui::Text(\"Hola\")") != std::string::npos, "Debe generar ImGui::Text");
        verificar(cpp.find("ImGui::Separator()") != std::string::npos, "Debe generar ImGui::Separator");
        verificar(cpp.find("ImGui::Spacing()") != std::string::npos, "Debe generar ImGui::Spacing");
        verificar(cpp.find("ImGui::SameLine()") != std::string::npos, "Debe generar ImGui::SameLine");
        verificar(cpp.find("ImGui::Button(\"Btn\")") != std::string::npos, "Debe generar ImGui::Button");
        verificar(cpp.find("ImGui::SliderFloat(\"Vol\", &vol") != std::string::npos, "Debe generar ImGui::SliderFloat");
        verificar(cpp.find("ImGui::Checkbox(\"Activo\", &activo)") != std::string::npos, "Debe generar ImGui::Checkbox");
        verificar(cpp.find("ImGui::InputText(\"Nombre\", buf, sizeof(buf))") != std::string::npos, "Debe generar ImGui::InputText");
        verificar(cpp.find("ImGui::End();") != std::string::npos, "Debe generar ImGui::End");
    });

    // =========================================================================
    // 5. TESTS DEL STYLE PARSER (CSS / ImStyle)
    // =========================================================================
    ejecutarTest("StyleParser: parsea reglas, comentarios, variables :root y estados", []() {
        std::string css = R"(
            /* Tema oscuro base */
            :root {
                --primario: #3b82f6;
                --texto: #ffffff;
            }
            window {
                background-color: #1e1e2e;
                padding: 16px;
            }
            .btn-primario {
                background-color: var(--primario);
                color: var(--texto);
                border-radius: 8px;
            }
            .btn-primario:hover {
                background-color: #2563eb;
            }
            .btn-primario:active {
                background-color: #1d4ed8;
            }
        )";

        ImTag::StyleParser sp;
        ImTag::StyleSheet sheet = sp.parse(css, 1);

        verificar(sheet.variables["--primario"] == "#3b82f6", "Debe guardar variable --primario");
        verificar(sheet.reglas["window"].normal["background-color"] == "#1e1e2e", "Debe guardar window normal");
        verificar(sheet.reglas["window"].normal["padding"] == "16px", "Debe guardar padding de window");
        verificar(sheet.reglas[".btn-primario"].normal["background-color"] == "#3b82f6", "Debe resolver var(--primario)");
        verificar(sheet.reglas[".btn-primario"].normal["color"] == "#ffffff", "Debe resolver var(--texto)");
        verificar(sheet.reglas[".btn-primario"].hover["background-color"] == "#2563eb", "Debe guardar :hover");
        verificar(sheet.reglas[".btn-primario"].active["background-color"] == "#1d4ed8", "Debe guardar :active");
    });

    ejecutarTest("StyleParser: soporta multiples selectores separados por coma", []() {
        ImTag::StyleParser sp;
        auto sheet = sp.parse(".a, .b { color: #ff0000; }");
        verificar(sheet.reglas[".a"].normal["color"] == "#ff0000", "Selector .a debe tener color");
        verificar(sheet.reglas[".b"].normal["color"] == "#ff0000", "Selector .b debe tener color");
    });

    ejecutarTest("StyleParser: parseInline lee estilos inline correctamente", []() {
        ImTag::StyleParser sp;
        auto props = sp.parseInline("color: #94a3b8; padding: 8px 16px;");
        verificar(props["color"] == "#94a3b8", "Inline color");
        verificar(props["padding"] == "8px 16px", "Inline padding");
    });

    ejecutarTest("StyleParser: detecta errores de sintaxis (llave sin cerrar y var inexistente)", []() {
        ImTag::StyleParser sp;
        verificarLanzaError([&]() { sp.parse(".btn { color: #fff;"); }, "Falta '}' debe lanzar error");
        verificarLanzaError([&]() { sp.parse(".btn { color: var(--no-existe); }"); }, "Variable no definida debe lanzar error");
        verificarLanzaError([&]() { sp.parse("/* sin cerrar"); }, "Comentario sin cerrar debe lanzar error");
    });

    // =========================================================================
    // 6. TESTS DE STYLE VALUES (Conversores CSS -> ImGui)
    // =========================================================================
    ejecutarTest("StyleValues: convierte colores #RGB, #RRGGBB, #RRGGBBAA, rgb, rgba y nombres", []() {
        verificar(ImTag::colorToImVec4("#f00") == "ImVec4(1.000f, 0.000f, 0.000f, 1.000f)", "#f00 -> rojo");
        verificar(ImTag::colorToImVec4("#00ff00") == "ImVec4(0.000f, 1.000f, 0.000f, 1.000f)", "#00ff00 -> verde");
        verificar(ImTag::colorToImVec4("#0000ff80").find("ImVec4(0.000f, 0.000f, 1.000f, 0.502f)") != std::string::npos, "#0000ff80 -> alpha 0.5");
        verificar(ImTag::colorToImVec4("rgb(255, 0, 255)") == "ImVec4(1.000f, 0.000f, 1.000f, 1.000f)", "rgb()");
        verificar(ImTag::colorToImVec4("rgba(255, 0, 0, 0.5)") == "ImVec4(1.000f, 0.000f, 0.000f, 0.500f)", "rgba()");
        verificar(ImTag::colorToImVec4("transparent") == "ImVec4(0.000f, 0.000f, 0.000f, 0.000f)", "transparent");

        verificarLanzaError([]() { ImTag::colorToImVec4("#zzzzzz"); }, "Hex invalido debe lanzar error");
        verificarLanzaError([]() { ImTag::colorToImVec4("rgb(255, 0)"); }, "rgb con 2 args debe lanzar error");
    });

    ejecutarTest("StyleValues: parseImVec2 y parseScalarFloat", []() {
        verificar(ImTag::parseImVec2("10px") == "ImVec2(10.0f, 10.0f)", "10px -> ImVec2(10.0f, 10.0f)");
        verificar(ImTag::parseImVec2("8px 16px") == "ImVec2(16.0f, 8.0f)", "8px 16px -> X=16, Y=8");
        verificar(ImTag::parseScalarFloat("8px") == "8.0f", "8px -> 8.0f");
        verificar(ImTag::parseScalarFloat("150%") == "1.500f", "150% -> 1.500f");
    });


    // =========================================================================
    // 7. TESTS DE INTEGRACION CSS (Lexer + Parser + StyleResolver + Generator)
    // =========================================================================
    ejecutarTest("CSS Integracion: <style> completo con cascada, :hover, :active y Push/Pop", []() {
        std::string codigo = R"CTAG(
            <style>
                :root { --accent: #ff0000; }
                button { background-color: #111111; border-radius: 4px; }
                .btn { background-color: #222222; padding: 8px 16px; width: 200px; }
                .btn:hover { background-color: #333333; }
                .btn:active { background-color: #444444; }
                #guardar { background-color: var(--accent); }
            </style>
            <window name="Panel">
                <text value="Titulo" style="color: #00ff00; font-size: 1.5;" />
                <button id="guardar" name="Guardar" class="btn" style="border-radius: 12px;" onClick="save()" />
                <input label="Nombre" bind="buf" class="btn" />
            </window>
        )CTAG";

        auto tokens = lexer::tokenizer(codigo);
        parser::Parser p(tokens);
        auto arbol = p.parse();
        std::string cpp = ImTag::generarCodigoCpp(arbol, p.getStyleSheet());

        // Especificidad: #guardar (rojo #ff0000) gana a .btn y a button
        verificar(cpp.find("ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.000f, 0.000f, 0.000f, 1.000f));") != std::string::npos,
                  "ID #guardar debe ganar sobre .btn y button");
        // Inline style border-radius: 12px gana sobre button 4px
        verificar(cpp.find("ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 12.0f);") != std::string::npos,
                  "Inline style border-radius debe ganar");
        // Hover y Active de .btn se conservan
        verificar(cpp.find("ImGuiCol_ButtonHovered") != std::string::npos, "Debe emitir ButtonHovered");
        verificar(cpp.find("ImGuiCol_ButtonActive") != std::string::npos, "Debe emitir ButtonActive");
        // Tamano de boton desde CSS
        verificar(cpp.find("ImGui::Button(\"Guardar\", ImVec2(200.0f, 0.0f))") != std::string::npos,
                  "Button debe usar ImVec2 desde CSS width");
        // Input width usa SetNextItemWidth
        verificar(cpp.find("ImGui::SetNextItemWidth(200.0f);") != std::string::npos,
                  "Input debe usar SetNextItemWidth desde CSS width");
        // PopStyleColor y PopStyleVar equilibrados
        verificar(cpp.find("ImGui::PopStyleColor(3);") != std::string::npos, "Button debe hacer PopStyleColor(3)");
        verificar(cpp.find("ImGui::PopStyleVar(2);") != std::string::npos, "Button debe hacer PopStyleVar(2)");
        // Texto inline con font-size resetea escala (PushFont moderno + fallback SetWindowFontScale)
        verificar(cpp.find("ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.5f);") != std::string::npos, "Text debe usar PushFont en ImGui >= 1.92");
        verificar(cpp.find("ImGui::PopFont();") != std::string::npos, "Text debe hacer PopFont");
        verificar(cpp.find("ImGui::SetWindowFontScale(1.5f);") != std::string::npos, "Text debe incluir fallback SetWindowFontScale");
        verificar(cpp.find("ImGui::SetWindowFontScale(1.0f);") != std::string::npos, "Text debe restaurar fuente en fallback");
    });

    ejecutarTest("CSS Integracion: detecta bloque <style> sin cerrar", []() {
        verificarLanzaError([]() {
            lexer::tokenizer("<style> window { color: #fff; }");
        }, "Bloque <style> sin </style> debe lanzar error");
    });

    ejecutarTest("CSS Externo: <link href='...' /> soporta cualquier extension y comparte variables", []() {
        namespace fs = std::filesystem;
        fs::path tempDir = fs::temp_directory_path();
        fs::path archivoEstilo = tempDir / "imtag_test_tema.cstyle";

        {
            std::ofstream out(archivoEstilo);
            out << ":root { --externo: #00ff88; }\n";
            out << ".tarjeta { background-color: var(--externo); border-radius: 10px; }\n";
        }

        std::string codigo = R"CTAG(
            <link href="imtag_test_tema.cstyle" />
            <style>
                .btn-extra { color: var(--externo); }
            </style>
            <window name="W" class="tarjeta">
                <text value="Hola" class="btn-extra" />
            </window>
        )CTAG";

        auto tokens = lexer::tokenizer(codigo);
        parser::Parser p(tokens, tempDir.string());
        auto arbol = p.parse();
        std::string cpp = ImTag::generarCodigoCpp(arbol, p.getStyleSheet());

        fs::remove(archivoEstilo);

        verificar(cpp.find("ImGuiCol_WindowBg, ImVec4(0.000f, 1.000f, 0.533f, 1.000f)") != std::string::npos,
                  "Debe aplicar background-color desde archivo externo .cstyle");
        verificar(cpp.find("ImGuiStyleVar_WindowRounding, 10.0f") != std::string::npos,
                  "Debe aplicar border-radius desde archivo externo");
        verificar(cpp.find("ImGuiCol_Text, ImVec4(0.000f, 1.000f, 0.533f, 1.000f)") != std::string::npos,
                  "El bloque <style> debe poder usar variables :root definidas en el archivo <link />");
    });

    ejecutarTest("CSS Externo: <link /> lanza error si el archivo no existe", []() {
        auto tokens = lexer::tokenizer("<link href=\"archivo_inexistente_12345.css\" />");
        parser::Parser p(tokens);
        verificarLanzaError([&]() { p.parse(); }, "Archivo inexistente en <link /> debe lanzar error");
    });

    ejecutarTest("Font: <font /> embebe Inter directo en el C++ generado sin headers externos", []() {
        std::string codigo =
            "void init() { <font size=\"20px\" /> }\n"
            "void loop() { <window name=\"W\"></window> }\n";
        auto tokens = lexer::tokenizer(codigo);
        parser::Parser p(tokens);
        auto arbol = p.parse();
        std::string cpp = ImTag::generarCodigoCpp(arbol, p.getStyleSheet());

        verificar(cpp.find("imtag_runtime.hpp") == std::string::npos,
                  "No debe depender de headers externos de ImTag");
        verificar(cpp.find("static const unsigned char __imtag_inter_data[") != std::string::npos,
                  "Debe embeber __imtag_inter_data en el C++ generado");
        verificar(cpp.find("AddFontFromMemoryCompressedTTF(__imtag_inter_data, static_cast<int>(__imtag_inter_size), 20.0f") != std::string::npos,
                  "Debe cargar la fuente embebida a 20.0f");
        size_t posFont = cpp.find("AddFontFromMemoryCompressedTTF");
        size_t posVp = cpp.find("__imtag_vp");
        verificar(posVp > posFont, "__imtag_vp debe inyectarse despues de <font />, justo antes de <window>");
    });


    // =========================================================================
    // 8. TESTS AVANZADOS DE CSTYLE (Nesting, Shorthands, Alineacion, Box, Flex)
    // =========================================================================
    ejecutarTest("CStyle: soporta nesting (&:hover, &:active) y shorthands (border, margin)", []() {
        std::string css = R"CTAG(
            .btn {
                background-color: #111111;
                border: 2px solid #ff0000;
                margin: 12px auto;

                &:hover {
                    background-color: #222222;
                }
                &:active {
                    background-color: #333333;
                }
            }
        )CTAG";

        ImTag::StyleParser sp;
        auto sheet = sp.parse(css);

        verificar(sheet.reglas[".btn"].normal["border-width"] == "2px", "Shorthand border -> border-width");
        verificar(sheet.reglas[".btn"].normal["border-color"] == "#ff0000", "Shorthand border -> border-color");
        verificar(sheet.reglas[".btn"].normal["margin-top"] == "12px", "Shorthand margin -> margin-top");
        verificar(sheet.reglas[".btn"].normal["margin-bottom"] == "12px", "Shorthand margin -> margin-bottom");
        verificar(sheet.reglas[".btn"].normal["align-self"] == "center", "Shorthand margin: 12px auto -> align-self center");
        verificar(sheet.reglas[".btn"].hover["background-color"] == "#222222", "Nesting &:hover");
        verificar(sheet.reglas[".btn"].active["background-color"] == "#333333", "Nesting &:active");

        auto sheetRgba = sp.parse(".card { border: 1px solid rgba(255, 255, 255, 0.22); }");
        verificar(sheetRgba.reglas[".card"].normal["border-color"] == "rgba(255, 255, 255, 0.22)",
                  "Shorthand border no debe romper rgba() con espacios");
    });

    ejecutarTest("CStyle: <box>, flex row, text-align herencia, accent-color y disabled", []() {
        std::string codigo = R"CTAG(
            <style>
                window { title-bg: #112233; }
                .card {
                    background-color: #24283b;
                    border: 2px solid #7aa2f7;
                    border-radius: 10px;
                    text-align: center;
                    padding: 16px;
                }
                .fila {
                    display: flex;
                    flex-direction: row;
                    gap: 12px;
                }
                .sl { accent-color: #00ff00; }
            </style>
            <window name="App">
                <box class="card">
                    <text value="Centrado Heredado" />
                    <box class="fila">
                        <button name="A" onClick="a()" />
                        <button name="B" disabled="true" onClick="b()" />
                    </box>
                    <slider label="S" bind="v" class="sl" />
                </box>
            </window>
        )CTAG";

        auto tokens = lexer::tokenizer(codigo);
        parser::Parser p(tokens);
        auto arbol = p.parse();
        std::string cpp = ImTag::generarCodigoCpp(arbol, p.getStyleSheet());

        verificar(cpp.find("ImGuiCol_TitleBg") != std::string::npos, "Window debe aplicar title-bg");
        verificar(cpp.find("ImGui::BeginChild(") != std::string::npos, "<box> debe generar BeginChild");
        verificar(cpp.find("ImGuiChildFlags_Borders") != std::string::npos, "<box> con border debe activar Borders");
        verificar(cpp.find("ImGuiChildFlags_AutoResizeY") != std::string::npos, "<box> sin height debe activar AutoResizeY");
        verificar(cpp.find("ImGui::SameLine();") != std::string::npos, "flex-direction: row debe insertar SameLine()");
        verificar(cpp.find("ImGui::CalcTextSize(\"Centrado Heredado\")") != std::string::npos, "<text> debe heredar text-align: center");
        verificar(cpp.find("ImGui::BeginDisabled();") != std::string::npos, "disabled='true' debe emitir BeginDisabled");
        verificar(cpp.find("ImGui::EndDisabled();") != std::string::npos, "disabled='true' debe emitir EndDisabled");
        verificar(cpp.find("ImGuiCol_SliderGrab") != std::string::npos, "accent-color en slider debe emitir SliderGrab");
    });

    ejecutarTest("CStyle: linear-gradient en <box> y <button> + <select> + <colorpicker />", []() {
        std::string codigo = R"CTAG(
            <style>
                .banner {
                    background: linear-gradient(to right, #e11d74, #7aa2f7);
                }
                .btn-grad {
                    background: linear-gradient(to right, #3b82f6, #8b5cf6);
                    color: #ffffff;
                    &:hover {
                        background: linear-gradient(to right, #2563eb, #7c3aed);
                    }
                }
            </style>
            <window name="Menu">
                <box class="banner">
                    <text value="STRATA" />
                </box>
                <button name="Combat" class="btn-grad" onClick="go()" />
                <select label="Prioridad" bind="prio" class="campo">
                    <option label="Manual" />
                    <option label="Cercano" />
                </select>
                <colorpicker label="Color" bind="col" noInputs="true" />
            </window>
        )CTAG";

        auto tokens = lexer::tokenizer(codigo);
        parser::Parser p(tokens);
        auto arbol = p.parse();
        std::string cpp = ImTag::generarCodigoCpp(arbol, p.getStyleSheet());

        verificar(cpp.find("AddRectFilledMultiColor") != std::string::npos, "linear-gradient debe emitir AddRectFilledMultiColor");
        verificar(cpp.find("ChannelsSplit(2)") != std::string::npos, "button con linear-gradient debe usar ChannelsSplit(2)");
        verificar(cpp.find("ImGui::IsItemHovered()") != std::string::npos, "button gradiente con :hover debe usar IsItemHovered()");
        verificar(cpp.find("ImGui::BeginCombo(\"Prioridad\"") != std::string::npos, "<select> debe emitir BeginCombo");
        verificar(cpp.find("ImGui::Selectable(__imtag_opts[__i]") != std::string::npos, "<select> debe emitir Selectable");
        verificar(cpp.find("ImGui::ColorEdit4(\"Color\", col, 0 | ImGuiColorEditFlags_NoInputs)") != std::string::npos, "<colorpicker /> debe emitir ColorEdit4");

    ejecutarTest("CStyle: widget-style modern y activeWhen / activeClass", []() {
        std::string codigo = R"CTAG(
            <style>
                window { widget-style: modern; }
                .tab { background-color: #222222; }
                .tab-act { background: linear-gradient(to right, #e11d74, #7aa2f7); }
            </style>
            <window name="UI">
                <button name="Tab" class="tab" activeWhen="tab == 0" activeClass="tab-act" onClick="tab = 0;" />
                <checkbox name="Chk" bind="flag" />
                <slider label="Sld" bind="val" min="0.0f" max="1.0f" />
            </window>
        )CTAG";

        auto tokens = lexer::tokenizer(codigo);
        parser::Parser p(tokens);
        auto arbol = p.parse();
        std::string cpp = ImTag::generarCodigoCpp(arbol, p.getStyleSheet());

        verificar(cpp.find("if (tab == 0)") != std::string::npos, "activeWhen debe emitir condicion if");
        verificar(cpp.find("ChannelsSplit(2)") != std::string::npos, "activeClass con gradiente debe emitir ChannelsSplit(2)");
        verificar(cpp.find("ImGui::InvisibleButton(\"##chk_") != std::string::npos, "widget-style: modern en checkbox debe usar render moderno");
        verificar(cpp.find("ImGui::InvisibleButton(\"##sld_") != std::string::npos, "widget-style: modern en slider debe usar render moderno");
    });

    });




    std::cout << "\nResumen: " << (pruebasTotales - pruebasFallidas) << "/" << pruebasTotales << " pruebas pasaron.\n";
    return pruebasFallidas == 0 ? 0 : 1;
}

