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

To build the project itself you must run at the root of the repository:

```bash
cmake -S . -B build
cmake --build build
```

To install the project as a Python package, assuming you already have a virtual environment set up (or are using the global environment), you can simply run:

```bash
pip install -e .
```

## Testing instructions

If you have compiled the project you can run:

```bash
ctest --test-dir build
```

If you wish to try out how the build system works, you can try it out on our example project:

```bash
cd example
py build.py > Makefile
make
./main
```

## Generating documentation instructions

Before installing make sure you have `doxygen` installed:

```bash
sudo apt install doxygen graphviz
```

Then you can build the documentation like this:
```bash
doxygen Doxyfile
```