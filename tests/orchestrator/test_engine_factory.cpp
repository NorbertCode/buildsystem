#include "compiler/gnu_style_compiler.hpp"
#include "engine/abstract_engine.hpp"
#include "engine/makefile_engine.hpp"
#include "engine_factory.hpp"
#include <gtest/gtest.h>
#include <memory>
#include <stdexcept>
#include <utility>

using namespace buildengine;
using namespace orchestrator;

template <typename T> bool isInstanceOf(AbstractEngine const& engine)
{
    return dynamic_cast<T const*>(&engine) != nullptr;
}

class EngineFactoryTest : public testing::Test
{
  protected:
    void SetUp() override
    {
        compiler = std::make_unique<GnuStyleCompiler>("g++", getDefaultCompilerConfig());
    }

    static CompilerConfig getDefaultCompilerConfig()
    {
        return CompilerConfig{"c++17"};
    }

    static EngineConfig getDefaultEngineConfig()
    {
        return EngineConfig{"build"};
    }

    std::unique_ptr<AbstractCompiler> compiler; // NOLINT
};

TEST_F(EngineFactoryTest, create_MakefileEngineType_ReturnsMakefileEngine)
{
    auto const type = EngineType::Makefile;

    auto const engine = EngineFactory::create(type, getDefaultEngineConfig(), std::move(compiler));

    EXPECT_TRUE(isInstanceOf<MakefileEngine>(*engine));
}

TEST_F(EngineFactoryTest, create_InvalidType_ThrowsError)
{
    auto const type = (EngineType)100; // NOLINT

    EXPECT_THROW(auto const engine = EngineFactory::create(type, getDefaultEngineConfig(), std::move(compiler)),
                 std::runtime_error);
}