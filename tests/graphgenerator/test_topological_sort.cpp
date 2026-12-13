#include "dependency_graph.hpp"
#include "topologicalsort/topological_sort.hpp"
#include <gtest/gtest.h>
#include <stdexcept>
#include <unordered_set>
#include <vector>

namespace
{

using graphgenerator::DependencyGraph;
using graphgenerator::NodeId;
using graphgenerator::SortAlgorithm;

std::vector<std::size_t> mapNodePositions(std::size_t node_count, std::vector<NodeId> const& order)
{
    std::vector<std::size_t> position(node_count, node_count);
    std::unordered_set<NodeId> seen;

    for (std::size_t idx = 0; idx < order.size(); ++idx)
    {
        NodeId const target_index = order[idx];
        if (target_index >= node_count)
        {
            ADD_FAILURE();
            continue;
        }
        if (!seen.insert(target_index).second)
        {
            ADD_FAILURE();
            continue;
        }
        position[target_index] = idx;
    }

    return position;
}

void expectDependentsAfter(DependencyGraph const& graph, NodeId prerequisite, std::vector<std::size_t> const& position)
{
    for (NodeId const dependent : graph.getNodeDependents(prerequisite))
    {
        EXPECT_LT(position[prerequisite], position[dependent]);
    }
}

void expectValidTopologicalOrder(DependencyGraph const& graph, std::vector<NodeId> const& order)
{
    std::size_t const node_count = graph.getNodeCount();
    ASSERT_EQ(order.size(), node_count);

    std::vector<std::size_t> const position = mapNodePositions(node_count, order);
    if (::testing::Test::HasFailure())
    {
        return;
    }

    for (NodeId target_node = 0; target_node < node_count; ++target_node)
    {
        expectDependentsAfter(graph, target_node, position);
    }
}

TEST(TopologicalSortTest, sortNodes_InvalidSortAlgorithm)
{
    DependencyGraph const graph;
    auto const invalid_alg = static_cast<SortAlgorithm>(37); // NOLINT

    EXPECT_THROW((void)sortNodes(graph, invalid_alg), std::invalid_argument);
}

TEST(TopologicalSortTest, kahnSort_EmptyGraph_ReturnsEmptyOrder)
{
    DependencyGraph const graph;

    graphgenerator::SortResult const result = graphgenerator::kahnSort(graph);

    EXPECT_TRUE(result.sorted_nodes.empty());
}

TEST(TopologicalSortTest, kahnSort_DisconnectedNodes_ReturnsAllNodes)
{
    DependencyGraph graph;
    graph.addNode("a.cpp");
    graph.addNode("b.cpp");
    graph.addNode("c.cpp");

    graphgenerator::SortResult const result = graphgenerator::kahnSort(graph);

    EXPECT_FALSE(result.has_cycle);
    expectValidTopologicalOrder(graph, result.sorted_nodes);
}

TEST(TopologicalSortTest, kahnSort_LinearChain_ReturnStrictDependencyOrder)
{
    DependencyGraph graph;
    graph.addNode("base.cpp");   // NodeId = 0
    graph.addNode("middle.cpp"); // NodeId = 1
    graph.addNode("app.cpp");    // NodeId = 2

    graph.addDependency("base.cpp", "middle.cpp");
    graph.addDependency("middle.cpp", "app.cpp");

    graphgenerator::SortResult const result = graphgenerator::kahnSort(graph);

    EXPECT_FALSE(result.has_cycle);
    EXPECT_EQ(result.sorted_nodes, (std::vector<NodeId>{0, 1, 2}));
}

TEST(TopologicalSortTest, kahnSort_DiamondGraph_RespectsAllDependencies)
{
    DependencyGraph graph;
    graph.addNode("base.cpp");    // NodeId = 0
    graph.addNode("middle1.cpp"); // NodeId = 1
    graph.addNode("middle2.cpp"); // NodeId = 2
    graph.addNode("app.cpp");     // NodeId = 3

    graph.addDependency("base.cpp", "middle1.cpp");
    graph.addDependency("base.cpp", "middle2.cpp");
    graph.addDependency("middle1.cpp", "app.cpp");
    graph.addDependency("middle2.cpp", "app.cpp");

    graphgenerator::SortResult const result = graphgenerator::kahnSort(graph);

    EXPECT_FALSE(result.has_cycle);
    expectValidTopologicalOrder(graph, result.sorted_nodes);
    EXPECT_EQ(result.sorted_nodes.front(), 0);
    EXPECT_EQ(result.sorted_nodes.back(), 3);
}

TEST(TopologicalSortTest, kahnSort_MultipleRootsAndSharedDependencies_ReturnsValidOrder)
{
    DependencyGraph graph;
    graph.addNode("t0"); // NodeId = 0
    graph.addNode("t1"); // NodeId = 1
    graph.addNode("t2"); // NodeId = 2
    graph.addNode("t3"); // NodeId = 3
    graph.addNode("t4"); // NodeId = 4
    graph.addNode("t5"); // NodeId = 5

    graph.addDependency("t0", "t2");
    graph.addDependency("t1", "t2");
    graph.addDependency("t1", "t3");
    graph.addDependency("t5", "t4");
    graph.addDependency("t2", "t4");
    graph.addDependency("t3", "t4");

    graphgenerator::SortResult const result = graphgenerator::kahnSort(graph);

    EXPECT_FALSE(result.has_cycle);
    expectValidTopologicalOrder(graph, result.sorted_nodes);
}

TEST(TopologicalSortTest, kahnSort_TwoNodeCycle_HasCycleSetToTrue)
{
    DependencyGraph graph;
    graph.addNode("t0");
    graph.addNode("t1");

    graph.addDependency("t0", "t1");
    graph.addDependency("t1", "t0");

    graphgenerator::SortResult const result = graphgenerator::kahnSort(graph);

    EXPECT_TRUE(result.has_cycle);
}

TEST(TopologicalSortTest, kahnSort_CycleInDisconnectedSubgraph_HasCycleSetToTrue)
{
    DependencyGraph graph;
    graph.addNode("t0");
    graph.addNode("t1");

    graph.addDependency("t0", "t1");

    graph.addNode("f0");
    graph.addNode("f1");
    graph.addNode("f2");

    graph.addDependency("f0", "f1");
    graph.addDependency("f1", "f2");
    graph.addDependency("f2", "f0");

    graphgenerator::SortResult const result = graphgenerator::kahnSort(graph);

    EXPECT_TRUE(result.has_cycle);
}

TEST(TopologicalSortTest, sortNodes_DispatchesKahnAlgorithm)
{
    DependencyGraph graph;
    graph.addNode("t0"); // NodeId = 0
    graph.addNode("t1"); // NodeId = 1

    graph.addDependency("t0", "t1");

    graphgenerator::SortResult const result = graphgenerator::sortNodes(graph, SortAlgorithm::Kahn);

    EXPECT_FALSE(result.has_cycle);
    EXPECT_EQ(result.sorted_nodes, (std::vector<NodeId>{0, 1}));
}

TEST(TopologicalSortTest, sortNodes_UnknownAlgorithm_ThrowsInvalidArgument)
{
    DependencyGraph const graph;
    auto const invalid_algorithm = static_cast<SortAlgorithm>(255); // NOLINT

    EXPECT_THROW((void)graphgenerator::sortNodes(graph, invalid_algorithm), std::invalid_argument);
}

} // namespace
