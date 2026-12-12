#include "dependency_graph.hpp"
#include <algorithm>
#include <gtest/gtest.h>
#include <vector>

TEST(DependencyGraphTest, Initialization_GettersReturnCorrectValues)
{
    graphgenerator::DependencyGraph test_graph;

    EXPECT_EQ(test_graph.getNodeCount(), 0);
}

TEST(DependencyGraphTest, addNode_AddsNodesCorrectly)
{
    graphgenerator::DependencyGraph test_graph;

    test_graph.addNode("main");

    EXPECT_EQ(test_graph.getNodeCount(), 1);
    EXPECT_EQ(test_graph.getNodeInDegree(0), 0);
}

TEST(DependencyGraphTest, addNode_DropsDuplicates)
{
    graphgenerator::DependencyGraph test_graph;

    test_graph.addNode("main");
    test_graph.addNode("main");

    EXPECT_EQ(test_graph.getNodeCount(), 1);
    EXPECT_EQ(test_graph.getNodeInDegree(0), 0);
}

TEST(DependencyGraphTest, addDependency_AddsDependenciesCorrectly)
{
    graphgenerator::DependencyGraph test_graph;

    test_graph.addNode("main");
    test_graph.addNode("util");

    test_graph.addDependency("util", "main");
    std::vector<graphgenerator::NodeId> test_dep = {0};

    EXPECT_EQ(test_graph.getNodeCount(), 2);
    EXPECT_EQ(test_graph.getNodeInDegree(0), 1);
    EXPECT_TRUE(std::ranges::equal(test_graph.getNodeDependents(1), test_dep));
}

TEST(DependencyGraphTest, addDependency_FailesIfNoNode)
{
    graphgenerator::DependencyGraph test_graph;

    test_graph.addNode("main");
    test_graph.addNode("util");

    test_graph.addDependency("util", "lib");
    test_graph.addDependency("lib", "main");
    std::vector<graphgenerator::NodeId> test_dep = {};

    EXPECT_EQ(test_graph.getNodeCount(), 2);
    EXPECT_EQ(test_graph.getNodeInDegree(0), 0);
    EXPECT_TRUE(std::ranges::equal(test_graph.getNodeDependents(1), test_dep));
}

TEST(DependencyGraphTest, addDependency_DropsIfExists)
{
    graphgenerator::DependencyGraph test_graph;

    test_graph.addNode("main");
    test_graph.addNode("util");

    test_graph.addDependency("util", "main");
    test_graph.addDependency("util", "main");
    std::vector<graphgenerator::NodeId> test_dep = {0};

    EXPECT_EQ(test_graph.getNodeCount(), 2);
    EXPECT_EQ(test_graph.getNodeInDegree(0), 1);
    EXPECT_TRUE(std::ranges::equal(test_graph.getNodeDependents(1), test_dep));
}

TEST(DependencyGraphTest, addDependency_DropsIfSelfReference)
{
    graphgenerator::DependencyGraph test_graph;

    test_graph.addNode("main");
    test_graph.addNode("util");

    test_graph.addDependency("main", "main");
    test_graph.addDependency("util", "main");
    std::vector<graphgenerator::NodeId> test_dep = {0};

    EXPECT_EQ(test_graph.getNodeCount(), 2);
    EXPECT_EQ(test_graph.getNodeInDegree(0), 1);
    EXPECT_TRUE(std::ranges::equal(test_graph.getNodeDependents(1), test_dep));
}
