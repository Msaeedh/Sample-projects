# Engineering Calculator

A Qt 6/C++ desktop calculator with a full-width editable expression and two switchable layouts. **Simple** covers arithmetic, signed decimals, and parentheses. **Engineering** adds powers, trigonometry, square root, logarithms, exponentials, constants, and an optional engineering notation display.

## Preview

| Simple mode | Engineering mode |
| --- | --- |
| <img src="docs/simple-mode.png" alt="Simple calculator showing (48 + 12) / 5 = 12" width="240"> | <img src="docs/engineering-mode.png" alt="Engineering calculator showing sin(30) + sqrt(225) = 15.5 in degree mode" width="240"> |
| The compact keypad keeps everyday arithmetic close at hand. Try `(48 + 12) / 5` to get `12`. | Switch to **Engineering** for functions and angle units. With **Degrees** selected, `sin(30) + sqrt(225)` gives `15.5`. |

## Run it

Open `CMakeLists.txt` in Qt Creator with a desktop Qt 6.4+ kit, then build and run **engineering-calculator**. Alternatively, use CMake 3.16+, a C++17 compiler, and an installed Qt 6 Widgets development kit:

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Set `CMAKE_PREFIX_PATH` to your Qt kit if CMake cannot find Qt. To build just the expression engine and its tests without Qt, configure with `-DBUILD_DESKTOP=OFF`.

Type or click the keypad and press **Enter** or **=**. Press **Esc** to clear. Engineering examples: `sin(30)` gives `0.5` in Degrees, `sin(pi/2)` gives `1` in Radians, and `12345` displays as `12.345e+3` with ENG notation. Multiplication must be explicit, e.g. `2*(3+4)`; powers bind right-to-left. Results use real double precision and domain errors appear below the display.

The evaluator is a bounded recursive-descent parser with no script execution. CTest checks arithmetic, precedence, input errors, and a real offscreen Qt smoke test through the keypad and mode controls.

This assistant-built portfolio demo contains no company code or data.
