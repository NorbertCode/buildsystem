#include "build_target.hpp"
#include <algorithm>
#include <filesystem>
#include <gtest/gtest.h>
#include <vector>

bool checkContainsSource(const std::vector<std::reference_wrapper<const std::filesystem::path>>& sources,
                         const std::filesystem::path& source)
{
    return std::any_of(
        sources.begin(), sources.end(),
        [&source](const std::reference_wrapper<const std::filesystem::path>& src) { return src.get() == source; });
}

TEST(BuildTargetTest, Initialization_GettersReturnCorrectValues)
{
    std::string name = "test_target";
    buildengine::BuildTargetType type = buildengine::BuildTargetType::Executable;
    std::vector<std::filesystem::path> sources = {"main.cpp", "utils.cpp"};
    std::vector<std::filesystem::path> includes = {"include"};
    std::vector<std::string> system_libraries = {"pthread"};
    std::vector<std::string> compile_flags = {"-O2"};
    std::vector<std::string> link_flags = {"-lm"};

    buildengine::BuildTarget target(name, type, sources, includes, system_libraries, compile_flags, link_flags);

    EXPECT_EQ(target.getName(), name);
    EXPECT_EQ(target.getType(), type);
    EXPECT_EQ(target.getSources().size(), sources.size());
    EXPECT_EQ(target.getIncludes().size(), includes.size());
    EXPECT_EQ(target.getSystemLibraries().size(), system_libraries.size());
    EXPECT_EQ(target.getCompileFlags().size(), compile_flags.size());
    EXPECT_EQ(target.getLinkFlags().size(), link_flags.size());
}

TEST(BuildTargetTest, addDependency_FlatStructure_AddsDependenciesCorrectly)
{
    buildengine::BuildTarget target1("target1", buildengine::BuildTargetType::Executable, {}, {}, {}, {}, {});
    buildengine::BuildTarget target2("target2", buildengine::BuildTargetType::Library, {}, {}, {}, {}, {});

    target1.addDependency(target2);

    auto dependencies = target1.getDependencies();

    ASSERT_EQ(dependencies.size(), 1);
    EXPECT_EQ(dependencies[0].get().getName(), "target2");
}

TEST(BuildTargetTest, addDependency_NestedStructure_AddsDependenciesCorrectly)
{
    buildengine::BuildTarget target1("target1", buildengine::BuildTargetType::Executable, {}, {}, {}, {}, {});
    buildengine::BuildTarget target2("target2", buildengine::BuildTargetType::Library, {}, {}, {}, {}, {});
    buildengine::BuildTarget target3("target3", buildengine::BuildTargetType::Library, {}, {}, {}, {}, {});

    target1.addDependency(target2);
    target2.addDependency(target3);

    auto dependencies = target1.getDependencies();
    auto nested_dependencies = dependencies[0].get().getDependencies();

    ASSERT_EQ(dependencies.size(), 1);
    EXPECT_EQ(dependencies[0].get().getName(), "target2");
    ASSERT_EQ(nested_dependencies.size(), 1);
    EXPECT_EQ(nested_dependencies[0].get().getName(), "target3");
}

TEST(BuildTargetTest, getSourcesRecursively_FlatStructure_ReturnsAllSources)
{
    std::vector<std::filesystem::path> sources1 = {"main.cpp", "utils.cpp"};
    std::vector<std::filesystem::path> sources2 = {"lib.cpp"};

    buildengine::BuildTarget target1("target1", buildengine::BuildTargetType::Executable, sources1, {}, {}, {}, {});
    buildengine::BuildTarget target2("target2", buildengine::BuildTargetType::Library, sources2, {}, {}, {}, {});

    target1.addDependency(target2);

    auto all_sources = target1.getSourcesRecursively();

    ASSERT_EQ(all_sources.size(), 3);
    EXPECT_TRUE(checkContainsSource(all_sources, "main.cpp"));
    EXPECT_TRUE(checkContainsSource(all_sources, "utils.cpp"));
    EXPECT_TRUE(checkContainsSource(all_sources, "lib.cpp"));
}

TEST(BuildTargetTest, getSourcesRecursively_NestedStructure_ReturnsAllSources)
{
    std::vector<std::filesystem::path> sources1 = {"main.cpp"};
    std::vector<std::filesystem::path> sources2 = {"lib1.cpp"};
    std::vector<std::filesystem::path> sources3 = {"lib2.cpp"};

    buildengine::BuildTarget target1("target1", buildengine::BuildTargetType::Executable, sources1, {}, {}, {}, {});
    buildengine::BuildTarget target2("target2", buildengine::BuildTargetType::Library, sources2, {}, {}, {}, {});
    buildengine::BuildTarget target3("target3", buildengine::BuildTargetType::Library, sources3, {}, {}, {}, {});

    target1.addDependency(target2);
    target2.addDependency(target3);

    auto all_sources = target1.getSourcesRecursively();

    ASSERT_EQ(all_sources.size(), 3);
    EXPECT_TRUE(checkContainsSource(all_sources, "main.cpp"));
    EXPECT_TRUE(checkContainsSource(all_sources, "lib1.cpp"));
    EXPECT_TRUE(checkContainsSource(all_sources, "lib2.cpp"));
}

TEST(BuildTargetTest, getSourcesRecursively_DuplicateSources_ReturnsUniqueSources)
{
    std::vector<std::filesystem::path> sources1 = {"main.cpp", "utils.cpp"};
    std::vector<std::filesystem::path> sources2 = {"utils.cpp", "lib.cpp"};

    buildengine::BuildTarget target1("target1", buildengine::BuildTargetType::Executable, sources1, {}, {}, {}, {});
    buildengine::BuildTarget target2("target2", buildengine::BuildTargetType::Library, sources2, {}, {}, {}, {});

    target1.addDependency(target2);

    auto all_sources = target1.getSourcesRecursively();

    ASSERT_EQ(all_sources.size(), 3);
    EXPECT_TRUE(checkContainsSource(all_sources, "main.cpp"));
    EXPECT_TRUE(checkContainsSource(all_sources, "utils.cpp"));
    EXPECT_TRUE(checkContainsSource(all_sources, "lib.cpp"));
}

TEST(BuildTargetTest, getSourcesRecursively_DiamondStructure_ReturnsUniqueSources)
{
    std::vector<std::filesystem::path> sources1 = {"main.cpp"};
    std::vector<std::filesystem::path> sources2 = {"lib1.cpp"};
    std::vector<std::filesystem::path> sources3 = {"lib2.cpp"};
    std::vector<std::filesystem::path> sources4 = {"lib3.cpp"};

    buildengine::BuildTarget target1("target1", buildengine::BuildTargetType::Executable, sources1, {}, {}, {}, {});
    buildengine::BuildTarget target2("target2", buildengine::BuildTargetType::Library, sources2, {}, {}, {}, {});
    buildengine::BuildTarget target3("target3", buildengine::BuildTargetType::Library, sources3, {}, {}, {}, {});
    buildengine::BuildTarget target4("target4", buildengine::BuildTargetType::Library, sources4, {}, {}, {}, {});

    target1.addDependency(target2);
    target1.addDependency(target3);
    target2.addDependency(target4);
    target3.addDependency(target4);

    auto all_sources = target1.getSourcesRecursively();

    ASSERT_EQ(all_sources.size(), 4);
    EXPECT_TRUE(checkContainsSource(all_sources, "main.cpp"));
    EXPECT_TRUE(checkContainsSource(all_sources, "lib1.cpp"));
    EXPECT_TRUE(checkContainsSource(all_sources, "lib2.cpp"));
    EXPECT_TRUE(checkContainsSource(all_sources, "lib3.cpp"));
}

TEST(BuildTargetTest, getSourcesRecursively_CyclicDependencies_ReturnsUniqueSources)
{
    std::vector<std::filesystem::path> sources1 = {"main.cpp"};
    std::vector<std::filesystem::path> sources2 = {"lib1.cpp"};

    buildengine::BuildTarget target1("target1", buildengine::BuildTargetType::Executable, sources1, {}, {}, {}, {});
    buildengine::BuildTarget target2("target2", buildengine::BuildTargetType::Library, sources2, {}, {}, {}, {});

    target1.addDependency(target2);
    target2.addDependency(target1); // Create a cyclic dependency

    auto all_sources = target1.getSourcesRecursively();

    ASSERT_EQ(all_sources.size(), 2);
    EXPECT_TRUE(checkContainsSource(all_sources, "main.cpp"));
    EXPECT_TRUE(checkContainsSource(all_sources, "lib1.cpp"));
}

TEST(BuildTargetTest, getSourcesRecursively_EmptyStructure_ReturnsEmptyVector)
{
    buildengine::BuildTarget target("target", buildengine::BuildTargetType::Executable, {}, {}, {}, {}, {});

    auto all_sources = target.getSourcesRecursively();
    EXPECT_TRUE(all_sources.empty());
}

TEST(BuildTargetTest, getSystemLibrariesRecursively_FlatStructure_ReturnsAllLibraries)
{
    std::vector<std::string> libraries1 = {"lib1"};
    std::vector<std::string> libraries2 = {"lib2"};

    buildengine::BuildTarget target1("target1", buildengine::BuildTargetType::Executable, {}, {}, libraries1, {}, {});
    buildengine::BuildTarget target2("target2", buildengine::BuildTargetType::Library, {}, {}, libraries2, {}, {});

    target1.addDependency(target2);

    auto all_libraries = target1.getSystemLibrariesRecursively();
    ASSERT_EQ(all_libraries.size(), 2);
    EXPECT_NE(std::find(all_libraries.begin(), all_libraries.end(), "lib1"), all_libraries.end());
    EXPECT_NE(std::find(all_libraries.begin(), all_libraries.end(), "lib2"), all_libraries.end());
}

TEST(BuildTargetTest, getSystemLibrariesRecursively_NestedStructure_ReturnsAllLibraries)
{
    std::vector<std::string> libraries1 = {"lib1"};
    std::vector<std::string> libraries2 = {"lib2"};
    std::vector<std::string> libraries3 = {"lib3"};

    buildengine::BuildTarget target1("target1", buildengine::BuildTargetType::Executable, {}, {}, libraries1, {}, {});
    buildengine::BuildTarget target2("target2", buildengine::BuildTargetType::Library, {}, {}, libraries2, {}, {});
    buildengine::BuildTarget target3("target3", buildengine::BuildTargetType::Library, {}, {}, libraries3, {}, {});

    target1.addDependency(target2);
    target2.addDependency(target3);

    auto all_libraries = target1.getSystemLibrariesRecursively();

    ASSERT_EQ(all_libraries.size(), 3);
    EXPECT_NE(std::find(all_libraries.begin(), all_libraries.end(), "lib1"), all_libraries.end());
    EXPECT_NE(std::find(all_libraries.begin(), all_libraries.end(), "lib2"), all_libraries.end());
    EXPECT_NE(std::find(all_libraries.begin(), all_libraries.end(), "lib3"), all_libraries.end());
}

TEST(BuildTargetTest, getSystemLibrariesRecursively_DuplicateLibraries_ReturnsUniqueLibraries)
{
    std::vector<std::string> libraries1 = {"lib1", "lib2"};
    std::vector<std::string> libraries2 = {"lib2", "lib3"};

    buildengine::BuildTarget target1("target1", buildengine::BuildTargetType::Executable, {}, {}, libraries1, {}, {});
    buildengine::BuildTarget target2("target2", buildengine::BuildTargetType::Library, {}, {}, libraries2, {}, {});

    target1.addDependency(target2);

    auto all_libraries = target1.getSystemLibrariesRecursively();

    ASSERT_EQ(all_libraries.size(), 3);
    EXPECT_NE(std::find(all_libraries.begin(), all_libraries.end(), "lib1"), all_libraries.end());
    EXPECT_NE(std::find(all_libraries.begin(), all_libraries.end(), "lib2"), all_libraries.end());
    EXPECT_NE(std::find(all_libraries.begin(), all_libraries.end(), "lib3"), all_libraries.end());
}

TEST(BuildTargetTest, getSystemLibrariesRecursively_DiamondStructure_ReturnsUniqueLibraries)
{
    std::vector<std::string> libraries1 = {"lib1"};
    std::vector<std::string> libraries2 = {"lib2"};
    std::vector<std::string> libraries3 = {"lib3"};
    std::vector<std::string> libraries4 = {"lib4"};

    buildengine::BuildTarget target1("target1", buildengine::BuildTargetType::Executable, {}, {}, libraries1, {}, {});
    buildengine::BuildTarget target2("target2", buildengine::BuildTargetType::Library, {}, {}, libraries2, {}, {});
    buildengine::BuildTarget target3("target3", buildengine::BuildTargetType::Library, {}, {}, libraries3, {}, {});
    buildengine::BuildTarget target4("target4", buildengine::BuildTargetType::Library, {}, {}, libraries4, {}, {});

    target1.addDependency(target2);
    target1.addDependency(target3);
    target2.addDependency(target4);
    target3.addDependency(target4);

    auto all_libraries = target1.getSystemLibrariesRecursively();

    ASSERT_EQ(all_libraries.size(), 4);
    EXPECT_NE(std::find(all_libraries.begin(), all_libraries.end(), "lib1"), all_libraries.end());
    EXPECT_NE(std::find(all_libraries.begin(), all_libraries.end(), "lib2"), all_libraries.end());
    EXPECT_NE(std::find(all_libraries.begin(), all_libraries.end(), "lib3"), all_libraries.end());
    EXPECT_NE(std::find(all_libraries.begin(), all_libraries.end(), "lib4"), all_libraries.end());
}

TEST(BuildTargetTest, getSystemLibrariesRecursively_CyclicDependencies_ReturnsUniqueLibraries)
{
    std::vector<std::string> libraries1 = {"lib1"};
    std::vector<std::string> libraries2 = {"lib2"};

    buildengine::BuildTarget target1("target1", buildengine::BuildTargetType::Executable, {}, {}, libraries1, {}, {});
    buildengine::BuildTarget target2("target2", buildengine::BuildTargetType::Library, {}, {}, libraries2, {}, {});

    target1.addDependency(target2);
    target2.addDependency(target1); // Create a cyclic dependency

    auto all_libraries = target1.getSystemLibrariesRecursively();

    ASSERT_EQ(all_libraries.size(), 2);
    EXPECT_NE(std::find(all_libraries.begin(), all_libraries.end(), "lib1"), all_libraries.end());
    EXPECT_NE(std::find(all_libraries.begin(), all_libraries.end(), "lib2"), all_libraries.end());
}

TEST(BuildTargetTest, getSystemLibrariesRecursively_EmptyStructure_ReturnsEmptyVector)
{
    buildengine::BuildTarget target("target", buildengine::BuildTargetType::Executable, {}, {}, {}, {}, {});

    auto all_libraries = target.getSystemLibrariesRecursively();
    EXPECT_TRUE(all_libraries.empty());
}