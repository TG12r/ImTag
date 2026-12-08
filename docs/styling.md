# Estilos en ImTag (Motor CSS / ImStyle)

ImTag incluye un motor de personalización completo inspirado en **CSS** que compila directamente a llamadas nativas de pila de estilos de **Dear ImGui** (`PushStyleColor` / `PushStyleVar`), equilibrando automáticamente cada `Pop` para evitar cierres inesperados.

---

## 💻 Cómo aplicar estilos

Tienes **dos formas** (que se pueden combinar entre sí):

### 1. Bloque `<style> ... </style>`
Define reglas reutilizables, variables en `:root` y estados `:hover` / `:active`:

```html
<style>
    :root {
        --primario: #3b82f6;
        --primario-hover: #2563eb;
    }

    window {
        background-color: #16161e;
        padding: 16px;
        gap: 10px;
    }

    .btn {
        background-color: var(--primario);
        color: #ffffff;
        border-radius: 8px;
        padding: 10px 20px;
    }

    .btn:hover {
        background-color: var(--primario-hover);
    }
</style>

<window name="Panel">
    <button name="Guardar" class="btn" onClick="guardar()" />
</window>
```

### 2. Atributo global `style="..."` (Inline)
### 2. Hoja de estilos externa (`<link href="..." />`)
También puedes guardar tus estilos en un archivo externo (`.css`, `.cstyle`, o cualquier extensión) y enlazarlo desde tu `.ctag`. La ruta se resuelve de forma relativa al archivo `.ctag` actual:

```html
<link href="estilos.css" />
<!-- O con cualquier extensión: -->
<link href="tema.cstyle" />
```

Las variables `:root` definidas en un archivo enlazado también estarán disponibles en `<style>` o en otros `<link />` declarados debajo.


Cualquier etiqueta acepta los atributos globales **`id`**, **`class`** y **`style`**:

```html
<text value="Aviso importante" style="color: #f7768e; font-size: 1.4;" />
```

---

## 🎯 Selectores y Cascada (Prioridad)

Si dos reglas modifican la misma propiedad sobre un elemento, gana la más específica (igual que en CSS):

1. **Etiqueta:** `button { ... }`
2. **Clase(s):** `.btn { ... }` (admite varias: `class="btn btn-grande"`)
3. **ID:** `#guardar { ... }`
4. **Inline:** `style="..."` *(prioridad máxima)*

También puedes agrupar selectores con coma:
```css
.campo, .boton {
    border-radius: 6px;
}
```

---

## 🎨 Propiedades Soportadas

| Propiedad | Valores válidos | Efecto en Dear ImGui |
| :--- | :--- | :--- |
| **`background`** / **`background-color`** | Colores CSS o `linear-gradient(to right, #c1, #c2)` | Color sólido o degradado GPU (`AddRectFilledMultiColor`) en `<window>`, `<box>` y `<button>`. |
| **`color`** | Colores CSS | Color del texto (`ImGuiCol_Text`). |
| **`border-color`** | Colores CSS | Color del borde (`ImGuiCol_Border`). |
| **`border-radius`** | `8px`, `8` | Redondeo de esquinas (`WindowRounding` / `FrameRounding`). |
| **`border-width`** | `2px`, `2` | Grosor del borde (`WindowBorderSize` / `FrameBorderSize`). |
| **`padding`** | `10px` o `8px 16px` *(vertical horizontal)* | Relleno interior (`WindowPadding` / `FramePadding`). |
| **`gap`** | `10px` o `8px 12px` | Espaciado entre elementos dentro de una ventana (`ItemSpacing`). |
| **`width` / `height`** | `px`, `vw`, `vh`, `%` | Tamaño en `<window>`, `<box>`, `<button>`, o ancho en `<input>` / `<slider>` (`SetNextItemWidth`). |
| **`opacity`** | `0.0` a `1.0` | Transparencia del elemento (`ImGuiStyleVar_Alpha`). |
| **`font-size`** | `1.5` o `150%` | Escala de fuente nítida (`ImGui::PushFont` en ImGui 1.92+, o `SetWindowFontScale`). |
| **`border`** | `2px solid #7aa2f7` o `none` | Shorthand que asigna `border-width` y `border-color` en una línea. |
| **`margin`** | `12px`, `12px auto`, `0 auto` | Espaciado vertical (`margin-top`/`margin-bottom`) y centrado (`auto`). |
| **`text-align` / `align-self`** | `left`, `center`, `right` | Alineación horizontal (en `<window>`/`<box>` se hereda a `<text />` hijos). |
| **`accent-color`** | Colores CSS | Color de acento en la bolita del `<slider />` (`SliderGrab`) y tick del `<checkbox />`. |
| **`title-bg` / `title-bg-active`** | Colores CSS | Color de la barra de título en ventanas flotantes (`<window>`). |
| **`display` + `flex-direction`** | `display: flex; flex-direction: row;` | En `<box>` coloca todos sus hijos en fila horizontal automáticamente con `gap`. |
| **`widget-style`** | `modern` | Render moderno con etiqueta a la izquierda, checkboxes redondeados a la derecha, sliders finos y combos compactos (se hereda a hijos). |


---

## ✨ Pseudo-clases y Anidación (Nesting con `&`)

Puedes escribir las reglas de `:hover` y `:active` por separado o anidadas con `&`:

```css
.btn-peligro {
    background-color: #ef4444;
    border-radius: 8px;

    &:hover {
        background-color: #dc2626;
    }
    &:active {
        background-color: #b91c1c;
    }
}
```
Se traducen de forma nativa a `ImGuiCol_ButtonHovered` / `ImGuiCol_ButtonActive` (y `FrameBgHovered` / `FrameBgActive` en campos).

---

## 🚫 Estado deshabilitado (`disabled="true"`)

Cualquier etiqueta acepta el atributo global `disabled="true"` para atenuarla y bloquear la interacción:

```html
<button name="Eliminar" class="btn-peligro" disabled="true" onClick="borrar()" />
```

## ⚡ Clases Dinámicas (`activeWhen` + `activeClass`)

Permite cambiar la clase de un `<button>`, `<box>` o `<window>` en tiempo real según cualquier expresión de C++ (ideal para pestañas activas o alternar entre modo Oscuro y Claro):

```html
<button name="Basicos" class="pill-btn" activeWhen="tab == 0" activeClass="pill-btn-active" onClick="tab = 0;" />

<window name="App" fullscreen="true" activeWhen="!modoOscuro" activeClass="theme-light">
    <!-- ... -->
</window>
```

---


---

## 🔗 Ver también
* [Unidades de Medida (`vw`, `vh`, `%`, `px`)](unidades-de-medida.md)
* [`<box>`](tags/box.md)
* [`<window>`](tags/window.md)
* [`<button />`](tags/button.md)
