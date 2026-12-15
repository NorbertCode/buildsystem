# Build System - skeleton

## Project overview

### Main goal

This project's goal is to create a custom build system for C++ that will work similarly to other build tools: `CMake`, `Ninja` or `Cargo`. This system will allow for support of different C++ compilers, different ways of creating dependency graph and different build engines, like `Make` or live execution via `std::system()` with possibility of simulataneous compilation. However, for the scope of the project we only plan to implement building via generating Makefiles using `gcc`. The user will define configuration options via Python interface and with single command build the entire project. Our build system will be compatible with: Linux, MacOS and Windows.

### Current status

Current version of our build system allows for a near standard use case of building given project. For now, we have support for `gcc` compiler and `Make` engine via creation of `Makefiles`. In the case of creating dependency DAG *(Direct Acyclic Graph)*, we have implemented full representation of graph structue and Kahn's topological sorting. There is an orcherstrator, which manages order of execution of each build system components and a simple interface in Python which allows for defining build system configuration for given project and building it. However, for now we simply return generated `Makefile`, but it will be changed later.

Each component of our build system is defined via adequate level of abstraction, which allows for an easier development on new features and adding suopport for other compilers, sorting algorithms and build engines. Most of our components have dedicated unit tests. All of our components are automaticaly documented via `Doxygen`.

### Further development

Our development plan consists of:
- add seamless building --- automatic execution of `Makefile`
- refactoring some parts of components --- simplifying names, data structures, etc.
- improving python interface --- expansion and simplifying use of it.
- adding support for another compiler
- adding support for live compilation via `std::system()`
- adding support for simulataneous compilation
- write more integration and acceptance tests

#### Annotation:
Adding support for simulataneous compilation will mean implementing support for dedicated topological sorting *(e.g. Kahn's with weights)*.

## Building instructions

### Linux (ubuntu-24.04)

1. Download repo from Github.
2. Go to the root of the project in the terminal (*buildsystem* catalog).
3. Update packages list: sudo apt update
4. Install required packages: sudo apt install -y build-essential clang-format cmake python3-pip
 Write this command: cmake -S . -B build && cmake --build build
 Then, write this command to install package: pip install -e
 Next, to build `example` project write this: py build.py > Makefile
 Write to terminal: make.

### Windows (windows-2025)

## Testing instructions

### Linux (ubuntu-24.04)

### Windows (windows-2025)

## Generating documentation instructions