# `<box>`: El contenedor de Tarjetas y Layout de ImTag

El elemento **`<box>`** es un contenedor genérico (equivalente a `<div>` en HTML) diseñado para agrupar elementos en tarjetas visuales, barras horizontales (`display: flex; flex-direction: row;`) o paneles con scroll.

El compilador de ImTag lo traduce a `ImGui::BeginChild(...)` / `ImGui::EndChild()`, ajustando su altura automáticamente al contenido si no se especifica `height`.

---

## 💻 Sintaxis

```html
<box class="tarjeta" [name="id_unico"] [scroll="true"]>
    <!-- Elementos hijos aquí -->
</box>
```

---

## 📋 Atributos

| Atributo | Tipo | Obligatorio | Valor por defecto | Descripción |
| :--- | :--- | :---: | :---: | :--- |
| **`name`** | Cadena de texto | No | *(auto generado)* | Identificador interno único para Dear ImGui (también puedes usar `id`). |
| **`scroll`** | Booleano (`"true"`/`"false"`) | No | `"false"` | Permite desplazamiento interno si la altura supera el espacio. |
| **`id` / `class` / `style`** | Globales | No | *(ninguno)* | Atributos estándar para aplicar estilos de `.cstyle`. |

---

## 🛠️ Ejemplos

### 1. Tarjeta estilizada con borde y fondo
```css
.tarjeta {
    background-color: #24283b;
    border: 2px solid #7aa2f7;
    border-radius: 12px;
    padding: 16px;
}
```
```html
<box class="tarjeta">
    <text value="Estado del Sistema" />
    <text value="Todo funcionando al 100%" />
</box>
```

---

### 2. Barra de botones en fila automática (`display: flex; flex-direction: row;`)
Sin necesidad de escribir `<sameline />` manualmente entre botones:

```css
.barra-botones {
    display: flex;
    flex-direction: row;
    gap: 12px;
}
```
```html
<box class="barra-botones">
    <button name="Guardar" onClick="guardar()" />
    <button name="Exportar" onClick="exportar()" />
    <button name="Cancelar" onClick="cancelar()" />
</box>
```

---

## 🔗 Ver también
* [Estilos avanzados (`.cstyle`)](../styling.md)
* [`<window>`](window.md)
