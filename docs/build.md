# Building the Project

This document guides the reader through how to build the project from source. We primarily use **CMake** to generate the build system for this project and we only target Windows for now.

> **NOTE:** This document is subject to change. More so because we have not localized the building and installation of third-party libs which this project links against.

## Getting Third-Party Libraries

- **UHD**: Provides API and device drivers for Etuss' B200 SDR.
- **Boost**: A dependency needed for working with the UHD API
- **KFR**: Used as the DSP framework (subject to change).

### UHD

Getting UHD API and device drivers is straightforward. Simply follow the instructions [here](https://files.ettus.com/manual/page_install.html).

### Boost

- You can get a install binary or zipped Boost from [here](https://www.boost.org/releases/latest/). The minimum version of boost required, to work with UHD, is 1.66 as [stated here](https://www.boost.org/releases/latest/)
- Please make sure to update `BOOST_ROOT` in the root CMakeLists.txt
- Modify Boost source ([described here](https://github.com/boostorg/mpl/issues/84#issuecomment-2668626973)) if you get &&.hpp error at compile time
