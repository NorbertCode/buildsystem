from buildsystem import BuildSystem, TargetType

bs = BuildSystem()

bs.init_project(cpp_standard="c++20", build_path=".")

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