#include "ImTag/generator/generator.hpp"
#include "ImTag/runtime/inter_font.hpp"
#include "ImTag/style/style_resolver.hpp"
#include "ImTag/tags/specificTags/cpptag.hpp"
#include "ImTag/tags/specificTags/fonttag.hpp"
#include <cstdio>

namespace ImTag {

namespace {

bool requiereFuenteEmbebida(const std::vector<std::shared_ptr<Tag>>& tags) {
    for (const auto& tag : tags) {
        if (!tag) continue;
        if (std::dynamic_pointer_cast<fontTag>(tag) != nullptr) {
            return true;
        }
        if (!tag->hijos.empty() && requiereFuenteEmbebida(tag->hijos)) {
            return true;
        }
    }
    return false;
}

std::string emitirFuenteInterEmbebida() {
    const unsigned int total = Runtime::detail::InterRegular_compressed_size;
    std::string out;
    out.reserve(total * 4 + 256);

    out += "// [ImTag] Fuente Inter embebida automaticamente (SIL OFL)\n";
    out += "static const unsigned int __imtag_inter_size = " + std::to_string(total) + ";\n";
    out += "static const unsigned char __imtag_inter_data[" + std::to_string(total) + "] = {\n    ";

    char buf[8];
    for (unsigned int i = 0; i < total; ++i) {
        int len = std::snprintf(buf, sizeof(buf), "%u", static_cast<unsigned int>(Runtime::detail::InterRegular_compressed_data[i]));
        out.append(buf, static_cast<size_t>(len));
        if (i + 1 < total) {
            out += ((i + 1) % 32 == 0) ? ",\n    " : ",";
        }
    }

    out += "\n};\n\n";
    return out;
}

} // namespace

std::string generarCodigoCpp(
    const std::vector<std::shared_ptr<Tag>>& tags,
    const StyleSheet& styleSheet
) {
    StyleResolver::aplicarEstilos(tags, styleSheet);

    std::string codigoCppFinal;
    if (requiereFuenteEmbebida(tags)) {
        codigoCppFinal += emitirFuenteInterEmbebida();
    }

    bool contextoInyectado = false;

    for (const auto& tag : tags) {
        if (!contextoInyectado && tag->requiereContextoViewport()) {
            codigoCppFinal += "\n    // [ImTag] Contexto de viewport para unidades de medida\n";
            codigoCppFinal += "    const ImGuiViewport* __imtag_vp = ImGui::GetMainViewport();\n";
            codigoCppFinal += "    const float __imtag_vw = __imtag_vp->WorkSize.x;\n";
            codigoCppFinal += "    const float __imtag_vh = __imtag_vp->WorkSize.y;\n\n";
            contextoInyectado = true;
        }
        codigoCppFinal += tag->traducirACpp();
    }

    return codigoCppFinal;
}

} // namespace ImTag
