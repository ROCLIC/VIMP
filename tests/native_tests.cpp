// ROCLIC
#include "engine/natives/registry.hpp"
#include <gtest/gtest.h>

namespace {
using namespace vimp::natives;

void register_example(Registry &registry) {
    registry.add({900, "example", [](Args) -> Value { return true; }});
}

// ROCLIC
TEST(NativeRegistry, ExtendsCoreWithoutChangingExistingModules) {
    Registry registry;
    register_core(registry);
    register_example(registry);
    EXPECT_EQ(registry.entries().size(), 2U);
    EXPECT_EQ(std::get<std::string>(registry.invoke(1, {})), "VIMP");
    EXPECT_TRUE(std::get<bool>(registry.invoke(900, {})));
    EXPECT_THROW(register_example(registry), std::invalid_argument);
    EXPECT_THROW(registry.add({901, "example", [](Args) -> Value { return false; }}),
                 std::invalid_argument);
}

TEST(NativeRegistry, StableIdsSurviveModuleOrderAndImplementationChanges) {
    Registry first, next;
    register_core(first);
    register_example(first);
    next.add({900, "example", [](Args) -> Value { return false; }});
    next.add({3, "added", [](Args) -> Value { return true; }});
    register_core(next);
    for (const auto &[id, entry] : first.entries())
        EXPECT_EQ(next.entries().at(id).name, entry.name);
    EXPECT_EQ(next.entries().at(1).name, "runtime_name");
    EXPECT_TRUE(std::get<bool>(first.invoke(900, {})));
    EXPECT_FALSE(std::get<bool>(next.invoke(900, {})));
    EXPECT_THROW(next.add({1, "different", [](Args) -> Value { return true; }}),
                 std::invalid_argument);
}


TEST(NativeRegistry, ValidatesEveryArgumentBeforeDispatch) {
    Registry registry;
    unsigned calls = 0;
    registry.add({10, "check", [&](Args) -> Value { ++calls; return true; },
                  {Type::Number, Type::Text}});
    for (const auto &args : std::vector<std::vector<Value>>{
             {}, {1.0}, {true, std::string("x")}, {1.0, false},
             {1.0, std::string(129, 'x')}, {std::numeric_limits<double>::infinity(), std::string("x")}})
        EXPECT_THROW(registry.invoke(10, args), std::invalid_argument);
    EXPECT_EQ(calls, 0U);
    const std::vector<Value> valid{42.0, std::string(128, 'x')};
    EXPECT_TRUE(std::get<bool>(registry.invoke(10, valid)));
    EXPECT_EQ(calls, 1U);
}


TEST(NativeRegistry, RejectsInvalidReturns) {
    Registry registry;
    registry.add({1, "wrong", [](Args) -> Value { return 1.0; }});
    registry.add({2, "nan", [](Args) -> Value { return std::numeric_limits<double>::quiet_NaN(); },
                  {}, Type::Number});
    registry.add({3, "large", [](Args) -> Value { return std::string(129, 'a'); }, {}, Type::Text});
    for (Id id = 1; id <= 3; ++id)
        EXPECT_THROW(registry.invoke(id, {}), std::runtime_error);
}


TEST(NativeRegistry, ExposesCheckedContractTypes) {
    auto registry = catalog();
    const auto &length = registry.entries().at(2);
    ASSERT_EQ(length.arguments.size(), 2U);
    EXPECT_EQ(type_name(length.arguments[0]), "number");
    EXPECT_EQ(type_name(length.result), "number");
    EXPECT_EQ(type_name(registry.entries().at(1).result), "text");
    EXPECT_EQ(type_name(Type::Flag), "flag");
    const std::vector<Value> args{3.0, 4.0};
    EXPECT_EQ(std::get<double>(registry.invoke(2, args)), 5.0);
    EXPECT_THROW(registry.add({77, "invalid", [](Args) -> Value { return true; },
                               {static_cast<Type>(99)}}), std::invalid_argument);
}

} // namespace
// ROCLIC
