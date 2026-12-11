# Project Coding Guidelines

## General Principles

- If a function/method is not actually reused or expected to be reusable, inline it.
- Strongly confine generated code by **ODR** (One Definition Rule) and **DRY** (Don't Repeat Yourself).
- Whenever a constant number or string is reused more than once, name it instead of repeating the literal everywhere.
- Use the newest C++ standard features whenever relevant.
- Keep code platform-independent whenever possible.
- If it doesn't matter logically, generate less indented code.

## C++ Naming Conventions

Applies to generated new names.

### Type-name prefixes

Typename bodies following the prefix are in **PascalCase**.

| Prefix | Used for |
|--------|----------|
| `C_`   | Concrete class/struct |
| `I_`   | Interface class/struct (only virtual dtor and pure virtual methods) |
| `F_`   | `std::function<>` typedefs |
| `FO_`  | Concrete classes that fit the function-object profile |
| `E_`   | Enumeration types |
| `T_`   | Builtin types (decorated or primitive), and template type arguments that may potentially be builtin types |

Template type argument prefixes:
- If the argument **must** be a class — use `C_`.
- Otherwise — use `T_`.

### Other name styles

| Kind | Style |
|------|-------|
| Method names, external function names | `lowerCamelCase` |
| In-module function names, local variables | `snake_case` |
| Non-static member data | `m_` + `lowerCamelCase` |
| Static member data, global data | `g_` + `lowerCamelCase` |

## `#include` Rules

- Only `#include` what the current source file uses. Do not add extra `#include`s for the convenience of other source files that include this file.
- Inline-comment every `#include` with the major symbols used in the current source file.
- Order `#include` lines by the categories below (top → bottom). Within a category, sort alphabetically.

### Include categories (in order)

1. `<Windows.h>` or `<Winsock2.h>`
2. The `*.h` with the same name as the current `*.cpp` file
3. `*.h` belonging to the current project
4. Non-standard third-party library headers (e.g., from vcpkg)
5. OS-specific header files
6. Standard C++ header files

## Module-local Definitions

In-module types, variables, and functions are always declared/defined inside an **anonymous namespace**, not qualified with the keyword `static`.

## Local Variable Declaration

1. **auto** is preferred over explicit type name.
2. Prefix **auto** with **const** whenever seen fit.
3. **auto&** for variable initialized with reference type.
4. **auto** for any other cases, including pointer types, scaler types, ...etc.

## Target Platforms

Keep code platform-independent whenever possible. Primary targets:

| Platform | Compiler   |
|----------|------------|
| Windows  | MSVC 2026+ |
| macOS    | AppleClang |
| iOS      | AppleClang |
| Android  | Clang      |

## File Encoding

C++ source on Windows is subject to several encoding pitfalls — be especially careful:

1. In Windows MSVC, a string literal `"字串"` is interpreted in local encoding (Big-5 on Traditional-Chinese Windows). To force UTF-8, always write `(const char*)u8"字串"`.
2. A source file that originally contains only ASCII may later gain non-ASCII characters. MSVC on Traditional-Chinese Windows will implicitly save such files as Big-5. A later tool (e.g., Cursor) may silently re-read the file as UTF-8 — and this misinterpretation compounds until the output is completely garbled.
3. Even when a source file has ideal encoding (**UTF-8 with BOM**), if an editor modifies and saves it, the new file may be **UTF-8 without BOM**. Always preserve the BOM.

## Whitespace

- Trim trailing spaces on every generated line.
- Never use TAB characters in C++ source files — convert each TAB to 4 spaces.

## Reading Prompts

- When prompt is taking about UI layout and written in Mandarin, 列 is translated as row, 行 is translated as column.
