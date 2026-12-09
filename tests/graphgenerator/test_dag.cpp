#include "dag.hpp"
#include <gtest/gtest.h>
#include <vector>

TEST(DAGTest, Initialization_GettersReturnCorrectValues)
{
    graphgenerator::DAG test_graph;

    EXPECT_EQ(test_graph.getNodeCount(), 0);
}

TEST(DAGTest, addNode_AddsNodesCorrectly)
{
    graphgenerator::DAG test_graph;

    test_graph.addNode("main");

    EXPECT_EQ(test_graph.getNodeCount(), 1);
    EXPECT_EQ(test_graph.getNodeInDegree(0), 0);
}

TEST(DAGTest, addNode_DropsDuplicates)
{
    graphgenerator::DAG test_graph;

    test_graph.addNode("main");
    test_graph.addNode("main");

    EXPECT_EQ(test_graph.getNodeCount(), 1);
    EXPECT_EQ(test_graph.getNodeInDegree(0), 0);
}

TEST(DAGTest, addDependency_AddsDependenciesCorrectly)
{
    graphgenerator::DAG test_graph;

    test_graph.addNode("main");
    test_graph.addNode("util");

    test_graph.addDependency("util", "main");
    std::vector<graphgenerator::NodeId> test_dep = {0};

    EXPECT_EQ(test_graph.getNodeCount(), 2);
    EXPECT_EQ(test_graph.getNodeInDegree(0), 1);
    EXPECT_EQ(test_graph.getNodeDependents(1), test_dep);
}

TEST(DAGTest, addDependency_FailesIfNoNode)
{
    graphgenerator::DAG test_graph;

    test_graph.addNode("main");
    test_graph.addNode("util");

    test_graph.addDependency("util", "lib");
    test_graph.addDependency("lib", "main");
    std::vector<graphgenerator::NodeId> test_dep = {};

    EXPECT_EQ(test_graph.getNodeCount(), 2);
    EXPECT_EQ(test_graph.getNodeInDegree(0), 0);
    EXPECT_EQ(test_graph.getNodeDependents(1), test_dep);
}

TEST(DAGTest, addDependency_DropsIfExists)
{
    graphgenerator::DAG test_graph;

    test_graph.addNode("main");
    test_graph.addNode("util");

    test_graph.addDependency("util", "main");
    test_graph.addDependency("util", "main");
    std::vector<graphgenerator::NodeId> test_dep = {0};

    EXPECT_EQ(test_graph.getNodeCount(), 2);
    EXPECT_EQ(test_graph.getNodeInDegree(0), 1);
    EXPECT_EQ(test_graph.getNodeDependents(1), test_dep);
}

TEST(DAGTest, addDependency_DropsIfSelfReference)
{
    graphgenerator::DAG test_graph;

    test_graph.addNode("main");
    test_graph.addNode("util");

    test_graph.addDependency("main", "main");
    test_graph.addDependency("util", "main");
    std::vector<graphgenerator::NodeId> test_dep = {0};

    EXPECT_EQ(test_graph.getNodeCount(), 2);
    EXPECT_EQ(test_graph.getNodeInDegree(0), 1);
    EXPECT_EQ(test_graph.getNodeDependents(1), test_dep);
}
