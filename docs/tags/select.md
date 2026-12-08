# `<select>` y `<option />`: Listas Desplegables en ImTag

El elemento **`<select>`** crea un menú desplegable (*ComboBox*) de **Dear ImGui** enlazado a una variable entera (`int`) que guarda el índice de la opción elegida (`0`, `1`, `2`, ...). En su interior contiene elementos **`<option />`**.

---

## 💻 Sintaxis

```html
<select label="Calidad Gráfica" bind="indiceCalidad" [onChange="aplicarCalidad()"]>
    <option label="Baja" />
    <option label="Media" />
    <option label="Alta" />
</select>
```

---

## 📋 Atributos de `<select>`

| Atributo | Tipo | Obligatorio | Valor por defecto | Descripción |
| :--- | :--- | :---: | :---: | :--- |
| **`bind`** | Variable `int` C++ | **Sí** | *(ninguno)* | Variable entera que almacena el índice seleccionado (`0..N-1`). |
| **`label`** | Cadena de texto | No | `""` | Etiqueta descriptiva junto al desplegable. |
| **`onChange`** | Expresión C++ | No | *(ninguno)* | Código a ejecutar cuando el usuario elige una opción nueva. |

## 📋 Atributos de `<option />`

| Atributo | Tipo | Obligatorio | Descripción |
| :--- | :--- | :---: | :--- |
| **`label`** | Cadena de texto | **Sí** | Texto visible de esa opción en la lista. |

---

## 🔗 Ver también
* [`<colorpicker />`](colorpicker.md)
* [`<input />`](input.md)
