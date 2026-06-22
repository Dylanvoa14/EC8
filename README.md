# EC #2: Patrones de diseño en C++20

Proyecto de consola para revisar gastos personales del mes. Cada gasto contiene fecha, categoría, descripción y monto. El programa permite ordenar la lista con estrategias intercambiables y exportarla en distintos formatos.

## Estructura

```text
.
├── CMakeLists.txt
├── include/
│   └── expenses.h
├── src/
│   └── main.cpp
├── tests/
│   └── test_expenses.cpp
└── .github/
    └── workflows/
        └── tests.yml
```

## Cómo compilar y probar

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
ctest --test-dir build --output-on-failure
```

## Patrones aplicados

### Factory Method

`make_exporter<E>()` desacopla al cliente de la creación concreta de exportadores. El cliente solicita un exportador mediante el tipo `E`, siempre que cumpla el concepto `ExpenseExporter`, y recibe un `ExportFunction` uniforme.

Esto evita tener `if/else` repetidos para crear exportadores CSV, JSON o texto.

### Decorator

`AuditedExporter<Inner>` y `SummaryExporter<Inner>` envuelven cualquier exportador que cumpla `ExpenseExporter`.

Este patrón desacopla los pasos adicionales de salida, como auditoría y resumen, del exportador base. Por eso se pueden encadenar así:

```cpp
auto exporter =
    AuditedExporter{
        SummaryExporter{
            CsvExporter{}
        }
    };
```

### Strategy

`sort_with` recibe cualquier callable compatible con `std::ranges::sort`. Esto desacopla el criterio de ordenamiento del flujo principal.

Se puede ordenar por monto, fecha, categoría o cualquier otro criterio nuevo sin modificar la función de ordenamiento.

## Uso idiomático de C++20

- `concept ExpenseExporter` valida que un exportador tenga `export_expenses` y retorne `std::string`.
- `concept SortStrategy` valida que el rango sea ordenable con el comparador indicado.
- `sort_with` usa `std::ranges::sort`.
- No se usa `new` ni `delete`; el diseño usa valores, RAII, `std::vector`, `std::function` y objetos estándar.

## Pruebas

El archivo `tests/test_expenses.cpp` ejecuta pruebas para:

- Ordenamiento por monto.
- Ordenamiento por categoría y fecha.
- Creación de exportadores con Factory Method.
- Exportación CSV y JSON.
- Decoradores de auditoría y resumen.
- Composición completa de Strategy + Decorator + Exporter.

El workflow `.github/workflows/tests.yml` compila y ejecuta las pruebas automáticamente en GitHub Actions.
