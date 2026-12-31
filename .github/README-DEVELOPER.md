# Build Seamly2D

## General

Read [.github\CONTRIBUTING.md](.github\CONTRIBUTING.md) to get started on GitFlow, Issues, Branches, etc.

### Basic Software Prerequisites

* [Qt 6.11.3](https://www.qt.io/download-open-source) (includes Qt, QtCreator, QtChooser, and Qt Maintenance Tool)
* [Visual Studio](https://visualstudio.microsoft.com/downloads/) Qt Visual Studio Tools extension - needed to build with MSVC.
* [Git](https://git-scm.com/downloads) or [Github Desktop for Windows and MacOS](https://desktop.github.com)
* Compiler :
  * gcc, and g++ are included with QtCreator, and you can add or update them using the Qt Maintenance Tool (Maintenance.exe).
  * Checking MSVC 2022 64-bit in the Qt Maintenance Tool only installs the prebuilt Qt libraries for MSVC 2022. The Microsoft C++ compiler (cl.exe) itself has to be installed separately via Microsoft's official installer.
* Pdftops (from XpdfReader or poppler) - Required to create PS or EPS layout files.
* Check the sections below for your operating system to find additional installation requirements.

### Development methods and styles

* [GitHub Flow workflow](https://githubflow.github.io)
* [Gibhub commit message style guide](https://www.conventionalcommits.org/en/v1.0.0/).
* [Github issue description style guide](https://guides.github.com/features/issues/)
* Read more about code styles and developer items of interest on our [Developer wiki](https://github.com/FashionFreedom/Seamly2D/wiki).

### Tools for improved Code reviews, Pull Requests, and Commits

* [Google Blocks](https://blocks.githubnext.com/fashionfreedom/seamly2d/blob/develop?blockKey=githubnext__blocks-examples__minimap), drill-down tool to visually organize and analyze the code base.
* [What the Diff](https://github.com/apps/what-the-diff), an AI-powered assistant that adds expanded comments to commits.

---

## Code

### Code Style

Applies to new and edited cpp source code going forward (as of 2026/06/09)

* Follow JSF code styling for readability and maintainability:

  * JSF Formatting & Naming Style

    * Line length and indentation. Keep lines at 120 characters or fewer (AV Rule 41), avoid tabs (AV Rule 43), and indent with at least 2 spaces (AV Rule 44).
    * Braces and pointers. Always enclose if, else, while, do-while, and for bodies in aligned braces (AV Rules 59–60). Attach pointer (*) and reference (&) symbols directly to the type specifier rather than the variable name (AV Rule 62).

    * Naming conventions. (See Exceptions below)
      * Class, namespace, enum, and typedef names begin with an uppercase letter (AV Rule 50).
      * Function, variable, constant, and enumerator names are lowercase (AV Rules 51–52).
      * Acronyms are all uppercase.

    * Comments and file extensions
      * Use .h and .cpp extensions for source files (AV Rules 53–54).
      * Use C++ single-line // comments exclusively in .cpp and .h source files to prevent accidental comment nesting (AV Rule 126).

  * JSF Language & Memory Restrictions

    * No post-initialization dynamic memory. Heap allocation and deallocation (such as new and malloc) are prohibited after program initialization to guarantee deterministic execution times and prevent fragmentation.
    * No recursion or variable arguments. Functions must not call themselves directly or indirectly (AV Rule 119) or accept variable argument lists (AV Rule 108).
    * Restricted control flow. 
      * Avoid goto (AV Rule 189), continue (AV Rule 190), and break outside of switch statements (AV Rule 191). 
      * Functions should maintain a single exit point (AV Rule 113).
    * Prohibited libraries and preprocessor directives.
      * Standard C libraries like <stdio.h>, <signal.h>, <time.h> are banned. --> We discourage their use although they are currently utilized in our code.
      * Functions like atoi, malloc, and exit are banned (AV Rules 17–25). --> We discourage their use although they are currently utilized in our code.
      * Only #ifndef, #define, #endif, and #include preprocessor directives are permitted (AV Rule 26). --> We discourage usage of other directives although they may be currently utilized in our code

  * JSF Architecture & Class Design

    * Complexity limits. Limit functions to a maximum of 200 logical source lines of code (AV Rule 1) and a cyclomatic complexity of 20 or less (AV Rule 3).
    * Class member ordering.
      * Declare class sections strictly in public, protected, and private order (AV Rule 57).
      * Keep all data members private in classes; use struct only for passive data structures without invariants (AV Rules 65–67).
    * Type safety. Use C++-style casts (static_cast, const_cast, reinterpret_cast) instead of C-style casts (AV Rule 185).
    * Avoid unions (AV Rule 153).
    * Never mix signed and unsigned types in arithmetic (AV Rule 162).

  * Exceptions:

    * variables: snake_case
    * functions: lowerCamelCase
    * classes: UpperCamelCase
    * pointers: int* correct_pointer (bind the asterisk to the type not the name)
    * braces: sit on a new line, can't be omitted
    * line limit: 120 chars max
    * indents: spaces, no tabs, for uniformity in rendering
    * comments: single line // only, not /*...*/ multiline to prevent accidental nesting

### Code Documentation

* [Doxygen Docs](https://fashionfreedom.github.io/Seamly2D/)
* Inline comments should be terse and highlight the workflow.
* All functions, methods, etc. require a terse, doxygen-compatible brief containing description, input parameters, and output parameters.
* All classes require a terse description of what it is and how it should be utilized

### Fonts, Icons, Images

* Seamly uses the user's system font by default.
* Application preferences allow the user to select from installed fonts for use in pattern labels.
* For icons and pixmaps use an svg, unless the svg contains text, in which case use a png to avoid missing font issues for the user.
* Images imported into a pattern can be in either png, jpg, or bmp format, and are stored in the pattern file as a bytearray.

## Translations

* Use `QCoreApplication::translate()` instead of `tr()`, where the first argument is the exact class name, as a string literal. Example: `QCoreApplication::translate("MoveOperationLabel", "text")`

* `Q_OBJECT` rule: keep `Q_OBJECT` only if the class needs it for signals, slots, `Q_PROPERTY`, `Q_INVOKABLE`, or `qobject_cast`. Remove it if only `tr()` needed it.

* Run `lupdate-pro` before pushing your branch to origin and before building locally.

  * Windows example

    ```powershell
    # Qt bin directory should be in PATH
    lupdate-pro.exe -noobsolete -locations none share\translations\translations.pro
    lupdate-pro.exe -noobsolete share\translations\measurements.pro
    ```

  * Run the commands from the repository root. The `.pro` paths are relative to it.
  * Run from "x64 Native Tools Command Prompt for VS", or run `vcvars64.bat` first. `lupdate-pro` needs `cl.exe` on `PATH`.

---

## Install Build tools

### QtCreator

#### ... on all platforms (Linux, MacOSX, Windows)

* Install Qt 6.11.3, eg via [Qt unified installer](https://www.qt.io/download-qt-installer). Create a Qt account for open source Community Edition if you don't have one.
  * Download & run the [Qt unified installer](https://www.qt.io/download-qt-installer).
  * Select:
    * Custom Installation
    * Qt -- Minimize your options, otherwise your download size could be in Gs
      * Qt 6.11.3
        * MSVC 2022
        * Additional Librairies
          * Qt Multimedia
          * Qt Image Formats
    * Build Tools
      * Qt Creator
      * Qt Creator CDB Debugger Support
      * Debugging Tools for Windows
      * (Qt Maintenance Tool is always installed with Developer & Designer Tools - this will be highlighted)

#### ... on Linux

* Install Qt/QtCreator from Qt unified installer (see above), Or install Qt from https://github.com/miurahr/aqtinstallor and QtCreator from https://wiki.qt.io/VendorPackages.

* Install Additional libraries

  * gnu compiler
  * poppler (pdftops) - required to create PS or EPS layout files
  * xerces-c - required to build the `ifc` library
  * OpenGL and xkbcommon headers - required to build against Qt GUI
  * libxcb-cursor0 - required at runtime by the Qt xcb platform plugin (Qt 6.5 and later)
  * Example for Ubuntu 22.04 and 24.04:

```bash
sudo apt install -y build-essential git poppler-utils \
    libxerces-c-dev libgl1-mesa-dev libxkbcommon-dev libxcb-cursor0
```

* Build and install:

(Remember to run lupdate-pro before building)

```bash
qmake
make -j$(nproc)
sudo make install
```

Note: The default prefix for command `make install` is `/usr`.  To define another prefix, install with an INSTALL_ROOT specified. This example sets `/usr/local` as the new prefix for Seamly's installation binary files:

```bash
sudo make INSTALL_ROOT=/usr/local install
```

Note: For distributions where `qmake` default is not Qt 6

On some Linux distributions (e.g. Arch Linux), the `qmake` binary still points to Qt 5. In this case, create the Makefile with `qmake6`, `make`, and `make install`.  If you accidentally invoke the Qt 5 `qmake` and generate the makefile with it, run `make distclean` to remove all generated files, then re-run with Qt 6 `qmake6`.

```bash
qmake6
make -j$(nproc)
sudo make install
```

#### ... on MacOSX and Windows 10/11

##### MacOS only

* Read about Qt for [macOS](https://doc.qt.io/qt-5/macos.html)
* Ensure you have Xcode Command Line Tools installed by running `xcode-select --install` in your terminal. Then, download the installer directly from your Qt Account Portal or the Qt Downloads page.
* Install [Xcode 15](https://developer.apple.com/download/all/) - Qt has been validated against Xcode SDK 15
* Setup/validate build environment. [Read more](https://doc.qt.io/qt-5/macos.html#build-environment).
* Switch to Xcode: `sudo xcode-select --switch /Applications/Xcode.app`
* Validate clang compiler points to Xcode: `xcrun -sdk macosx -find clang`
* Validate SDK version (macOS 10.15): `xcrun -sdk macosx --show-sdk-path`
* Install Xpdf: `sudo port install xpdf`

##### Windows only

* Read about [Qt for Windows](https://doc.qt.io/qt-5/windows.html).
* Add Qt and QtCreator directories to the Windows PATH environment variable through Control Panel:
  `[Control Panel | System And Security | System | Advanced Tab | Environment Variables button]`

##### Final install step for both MacOS and Windows

* Copy `Program Files\Xpdf\bin64\pdftops.exe` in Windows, or `bin32/pdftops.exe` in MacOS, to the Seamly build directory to enable creation of post script (.ps and .eps) pattern piece layouts.

---

## Building

### Build method

* Review [README_WORKFLOWS.md](workflows\README_WORKFLOWS.md) and [GitHub Action CI script](workflows/ci.yml).

### with Qt's *QtCreator* IDE

* Create your compiler kit.  Read more about adding compilers [on the Qt website](https://doc.qt.io/qtcreator/creator-tool-chains.html).
* Complete your build settings.  Read more about [build settings](https://doc.qt.io/qtcreator/creator-build-settings.html).
* Open the Seamly2D project with `File > Open File or Project`. * Navigate to the 'seamly2d/src' directory and select `Seamly2D.pro`.
* Open the Configure Project tab and select your compiler kit. [Read more](https://doc.qt.io/qtcreator/creator-project-opening.html).
* Build with the `Build and Run Kit Selector` icon, or use `Build` and `Run` from the Tools menu. [Read more](https://doc.qt.io/qtcreator/creator-building-targets.html).

### with Qt's *qmake* from a terminal window

* Read more about [jom](https://wiki.qt.io/Jom)
* Read more about [nmake](https://learn.microsoft.com/en-us/cpp/build/reference/nmake-reference?view=msvc-170)

```bash
cd $SOURCE_DIRECTORY\build
qmake ..\Seamly2D.pro
nmake      # (or use jom and assign multiple CPUs to speed up compilation time but don't use all - leave at least one CPU for your OS.)
```

### Additional build option for MacOSX

* Enable signing and notarizing at qmake step

```bash
qmake Seamly2D.pro CONFIG+=macSign
```
