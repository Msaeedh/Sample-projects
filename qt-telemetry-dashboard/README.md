# Qt Telemetry Dashboard

A Qt 6 / C++ desktop sample that reads newline-delimited telemetry from a serial port, displays two live traces and connection status, and exports the latest 120 readings to CSV. The built-in simulator exercises the same decoder as a real device, so the first run needs no hardware.

This is an original, assistant-built portfolio demo for Saeed Nazerian to review. It contains no company code or data.

## Preview

<img src="docs/simulator-live.png" alt="The live simulator plots temperature and signal with sample 119 and zero rejected frames" width="720">

This is the dashboard after 120 simulated readings. The green trace shows temperature and the blue trace shows signal. Select **Export CSV** to save the readings currently on screen. No serial hardware is needed for this view.

## Try it in under a minute

1. Open `CMakeLists.txt` in Qt Creator. Choose a Qt 6.4+ desktop kit with **Qt Serial Port** installed.
2. Build and run **telemetry-dashboard**.
3. Leave the source on **Simulator** and select **Start**. After a few seconds, select **Export CSV** to save the visible sample window.

For a real device, connect it before selecting **Serial**, choose its port, and select **Start**. Refresh the list if the port is missing. The application opens the port read-only at 115200 baud, 8N1 with no flow control. Operating-system serial permissions still apply.

## Build and test

Requirements: a C++17 compiler, CMake 3.16+, and Qt 6.4+ with Widgets and Serial Port available to CMake. If CMake cannot locate Qt, set `CMAKE_PREFIX_PATH` to the Qt kit prefix or use Qt Creator. On Ubuntu 24.04, the development packages are `qt6-base-dev` and `qt6-serialport-dev`.

```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

With a multi-config generator such as Visual Studio, add `--config Release` to the build command and `-C Release` to the test command. On a single-config build, run `./build/telemetry-dashboard`.

To test parsing and deterministic data generation without Qt:

```sh
cmake -S . -B build-core -DBUILD_DASHBOARD=OFF
cmake --build build-core
ctest --test-dir build-core --output-on-failure
```

The desktop smoke test launches the Qt application offscreen and checks that the simulator delivers at least two samples. The core suite covers partial and batched reads, invalid values, integer overflow, and recovery after an oversized frame.

## Wire format

Send one ASCII record per line: unsigned sample sequence, temperature in **hundredths of a degree Celsius**, signal in **millivolts**. Separate fields with commas, with no spaces. The receiver accepts LF and CRLF line endings; for example, `42,2321,2300` means sample 42, 23.21 °C and 2300 mV.

| Field | Accepted range |
| --- | --- |
| Sequence | 0–4294967295 |
| Temperature | −4000–12500 (−40.00–125.00 °C) |
| Signal | 0–5000 mV |

The decoder buffers fragmented input, rejects malformed or oversized lines, and resumes at the next newline. Both axes have fixed ranges tied to the protocol. Starting a new session clears the previous window; exporting saves the newest 120 samples or fewer, not a continuous log. The demo does not detect missing sequence numbers or implement a protocol checksum.

## Project map

- `src/telemetry.*`: bounded framing, validation, and deterministic simulation, without Qt dependencies.
- `src/main.cpp`: Qt Widgets controls, serial input, the dual-axis plot, and CSV export.
- `tests/telemetry_tests.cpp`: tests for the ingestion logic.

In this collection, the workflow under this project’s `.github/workflows` is a standalone-repository example. The collection workflow is defined at the repository root.
