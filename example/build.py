from pathlib import Path
from buildsystem import BuildSystem, TargetType

Path("./build/").mkdir(parents=True, exist_ok=True) # Later this will be handled by our build system

bs = BuildSystem()

bs.init_project(cpp_standard="c++20")

bs.create_target(
    name="bubble_sort", 
    type=TargetType.Library,
    sources=["bubble_sort.cpp"]
)

bs.create_target(
    name="main",
    type=TargetType.Executable,
    sources=["main.cpp"],
    dependencies=["bubble_sort"]
)

bs.build()