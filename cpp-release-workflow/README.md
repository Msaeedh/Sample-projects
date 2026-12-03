# Log Tally | C++ release workflow

A small C++17 command-line tool that counts log records by severity, with a Windows/Linux pipeline that builds, runs end-to-end CLI tests, and packages versioned binaries with SHA-256 checksums. The C++ tool needs no third-party libraries.

## Try it locally

Install CMake 3.20+ and a C++17 compiler (such as GCC, Clang, or Visual Studio Build Tools). From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
cpack --config build/CPackConfig.cmake -C Release -B packages
```

With a single-config generator, run `./build/log-tally tests/sample.log`. With Visual Studio, run `.\build\Release\log-tally.exe tests\sample.log`.

```json
{"INFO":3,"WARN":1,"ERROR":1,"DEBUG":1,"OTHER":2,"total":8}
```

Pass a file path or pipe input to the CLI. Blank lines are ignored, and an unrecognized first token counts as `OTHER`. Use `--help` for usage or `--version` to print the build version.

## Build and artifact flow

1. Configure and compile in Release mode on Windows and Linux.
2. Run CLI tests for file and stdin input, blank records, version output, and invalid input.
3. Package an install tree as ZIP on Windows or tar.gz on Linux. CPack adds the application version and target platform to the filename and generates a SHA-256 sidecar.
4. Download the package and checksum from a successful GitHub Actions run. Compare the digest with `Get-FileHash` in PowerShell or `sha256sum` on Linux.

To cut a version, update the version in `CMakeLists.txt` and tag the commit with that value prefixed by `v` (for example, `v1.0.0`). Tagged builds reject mismatches. The workflow uploads Actions artifacts; it does not create GitHub Releases automatically.

---

Original assistant-built portfolio demo for Saeed Nazerian to review. It contains no company code or data.

In this collection, the workflow under this project’s `.github/workflows` is a standalone-repository example. The collection workflow is defined at the repository root.
