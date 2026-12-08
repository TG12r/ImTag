# `<colorpicker />`: Selector de Color en ImTag

El elemento **`<colorpicker />`** crea un selector de color interactivo de **Dear ImGui** (`ImGui::ColorEdit4` o `ImGui::ColorEdit3`) enlazado a un array `float[4]` o `float[3]`.

---

## 💻 Sintaxis

```html
<colorpicker label="Color de Acento" bind="miColor" [alpha="true|false"] [noInputs="true"] [onChange="actualizar()"] />
```

---

## 📋 Atributos

| Atributo | Tipo | Obligatorio | Valor por defecto | Descripción |
| :--- | :--- | :---: | :---: | :--- |
| **`bind`** | Array `float[4]` / `float[3]` | **Sí** | *(ninguno)* | Variable de color RGBA (`float[4]`) o RGB (`float[3]`). |
| **`label`** | Cadena de texto | No | `""` | Texto mostrado al lado del selector. |
| **`alpha`** | `"true"` \| `"false"` | No | `"true"` | Si es `"false"`, usa `ColorEdit3` (sin canal de transparencia). |
| **`noInputs`** | `"true"` \| `"false"` | No | `"false"` | Oculta los números RGB dejando solo el cuadrito de color clickable. |
| **`onChange`** | Expresión C++ | No | *(ninguno)* | Código a ejecutar cuando cambie el color. |

---

## 🔗 Ver también
* [`<select>`](select.md)
* [Estilos avanzados (`.cstyle`)](../styling.md)
