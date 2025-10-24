# Building From Source

This document guides the reader through how to build the project from source. We primarily use **CMake** to generate the build system for this project and we only target Windows for now.

## Getting Third-Party Libraries

- **UHD**: Provides API and device drivers for Etuss B210 SDR.
- **Boost**: A dependency needed for working with the UHD API.

### UHD

Getting UHD API and device drivers is straightforward. Simply follow the instructions [here](https://files.ettus.com/manual/page_install.html).

### Boost

- You can get a install binary or zipped Boost from [here](https://www.boost.org/releases/latest/).

### Build

Once UHD and Boost are locally install, run the CMake commands below from the root directory:

```bash
cmake -B .\build\
cmake --build .\build\ --config Release
```
