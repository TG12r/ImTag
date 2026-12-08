# `<font />`: Tipografía por defecto y fuentes personalizadas

El elemento **`<font />`** carga la fuente integrada de **ImTag** (**Inter** comprimida en memoria, con *oversampling* 3x2 y ajuste a píxeles) o una fuente `.ttf` externa personalizada. Es un elemento **autocerrado** (`/>`) pensado para usarse una sola vez al inicializar Dear ImGui (justo después de `ImGui::CreateContext()`).

---

## 💻 Sintaxis

```html
<!-- Carga la fuente integrada Inter a 18px -->
<font />

<!-- Cambia el tamaño base de Inter -->
<font size="20px" />

<!-- Carga un archivo .ttf personalizado (si falla, usa Inter como respaldo) -->
<font src="assets/Roboto.ttf" size="18px" />
```

---

## 📋 Atributos

| Atributo | Tipo | Obligatorio | Valor por defecto | Descripción |
| :--- | :--- | :---: | :---: | :--- |
| **`size`** | Tamaño (`px` o número) | No | `"18.0f"` | Tamaño base de la fuente en píxeles. |
| **`src`** | Ruta a archivo `.ttf` | No | *(Inter integrada)* | Ruta a una fuente `.ttf` personalizada en disco. |

---

## 🛠️ Ejemplo completo de inicialización

```cpp
ImGui::CreateContext();
ImGui::StyleColorsDark();

<font size="18px" />

ImGui_ImplGlfw_InitForOpenGL(window, true);
ImGui_ImplOpenGL3_Init("#version 460");
```

ImTag embebe la tipografía directamente dentro del `.cpp` generado, por lo que **no necesitas configurar rutas de `#include` ni distribuir archivos `.ttf`** junto a tu aplicación: solo necesitas `ImTag.exe`.

---

## 🔗 Ver también
* [Estilos estilo CSS](../styling.md)
* [Guía de primeros pasos](../getting-started.md)
