#include "compiler/abstract_compiler.hpp"
#include "compiler/gnu_style_compiler.hpp"
#include "compiler_factory.hpp"
#include <gtest/gtest.h>
#include <stdexcept>

using namespace buildengine;
using namespace orchestrator;

template <typename T> bool isInstanceOf(AbstractCompiler const& compiler)
{
    return dynamic_cast<T const*>(&compiler) != nullptr;
}

TEST(CompilerFactoryTest, create_GccType_ReturnsGccCompiler)
{
    auto const type = CompilerType::Gcc;
    CompilerConfig const config{""};

    auto const compiler = CompilerFactory::create(type, config);

    EXPECT_TRUE(isInstanceOf<GnuStyleCompiler>(*compiler));
    EXPECT_EQ(compiler->getName(), "g++");
}

TEST(CompilerFactoryTest, create_InvalidType_ThrowsError)
{
    auto const type = (CompilerType)100; // NOLINT
    CompilerConfig const config{""};

    EXPECT_THROW(auto const compiler = CompilerFactory::create(type, config), std::runtime_error);
}