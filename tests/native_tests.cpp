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


TEST(NativeRegistry, ReportsChangesAndRejectsUnversionedContracts) {
    auto registry = catalog();
    const auto &entry = registry.entries().at(2);
    EXPECT_EQ(entry.version.major, 1U);
    EXPECT_EQ(entry.version.minor, 1U);
    EXPECT_EQ(entry.change, "finite_result");
    Entry invalid{90, "bad", [](Args) -> Value { return true; }};
    invalid.version.major = 0;
    EXPECT_THROW(registry.add(invalid), std::invalid_argument);
    invalid.version.major = 2;
    invalid.change.clear();
    EXPECT_THROW(registry.add(invalid), std::invalid_argument);
}


TEST(NativeRegistry, DeniesPrivilegedCallsBeforeExecution) {
    Registry registry;
    unsigned calls = 0;
    Entry entry{80, "restricted", [&](Args) -> Value { ++calls; return true; }};
    entry.permission = Permission::World;
    registry.add(entry);
    EXPECT_THROW(registry.invoke(80, {}), std::runtime_error);
    EXPECT_EQ(calls, 0U);
    EXPECT_TRUE(std::get<bool>(registry.invoke(80, {}, Access{true})));
    EXPECT_EQ(calls, 1U);
}


TEST(NativeRegistry, ReportsBoundedFailuresAndKeepsServing) {
    auto registry = catalog();
    registry.add({44, "broken", [](Args) -> Value { throw std::runtime_error("private info"); }});
    EXPECT_EQ(std::get<Failure>(registry.call(44, {})).reason, "handler_failed");
    EXPECT_EQ(std::get<Failure>(registry.call(99, {})).reason, "unknown_native");
    EXPECT_EQ(std::get<Failure>(registry.call(2, {})).reason, "invalid_arguments");
    EXPECT_EQ(std::get<Failure>(registry.call(2, {})).id, 2U);
    EXPECT_EQ(std::get<std::string>(std::get<Value>(registry.call(1, {}))), "VIMP");
}


TEST(NativeRegistry, RequiresSameMajorAndSufficientMinorVersion) {
    const auto registry = catalog();
    const std::vector<Value> args{3.0, 4.0};
    for (const auto request : {Version{1,0}, Version{1,1}})
        EXPECT_EQ(std::get<double>(std::get<Value>(registry.call(2, args, {}, request))), 5.0);
    for (const auto request : {Version{0,0}, Version{2,0}, Version{1,2}})
        EXPECT_EQ(std::get<Failure>(registry.call(2, args, {}, request)).reason, "incompatible_version");
}


TEST(NativeRegistry, ChecksSideEvenForPrivilegedCallers) {
    auto registry = catalog([](double id) { return id == 7; });
    Entry local{30, "local_only", [](Args) -> Value { return true; }};
    local.side = Side::Client;
    registry.add(local);
    const Access client{true, Side::Client}, server{true, Side::Server};
    const std::vector<Value> args{7.0};
    EXPECT_EQ(std::get<Failure>(registry.call(3, args, client)).reason, "wrong_context");
    EXPECT_EQ(std::get<Failure>(registry.call(30, {}, server)).reason, "wrong_context");
    EXPECT_TRUE(std::get<bool>(std::get<Value>(registry.call(3, args, server))));
    EXPECT_TRUE(std::get<bool>(std::get<Value>(registry.call(30, {}, client))));
}


TEST(NativeRegistry, SeparatesCoreFromAdapterContracts) {
    unsigned calls = 0;
    const auto registry = catalog([&](double handle) { ++calls; return handle == 1; });
    for (Id id : {1U, 2U})
        EXPECT_EQ(registry.entries().at(id).origin, Origin::Core);
    EXPECT_EQ(registry.entries().at(3).origin, Origin::Adapter);
    EXPECT_TRUE(std::holds_alternative<Value>(registry.call(1, {})));
    EXPECT_EQ(calls, 0U);
    const std::vector<Value> args{1.0};
    EXPECT_TRUE(std::get<bool>(std::get<Value>(registry.call(3, args, Access{true}))));
    EXPECT_EQ(calls, 1U);
    EXPECT_EQ(std::get<Failure>(catalog().call(3, args, Access{true})).reason, "handler_failed");
}


TEST(NativeRegistry, RejectsUnverifiedOriginsAndUnrestrictedAdapters) {
    Registry registry;
    Entry entry{41, "unsupported", [](Args) -> Value { return true; }};
    entry.origin = static_cast<Origin>(99);
    EXPECT_THROW(registry.add(entry), std::invalid_argument);
    entry.origin = Origin::Adapter;
    EXPECT_THROW(registry.add(entry), std::invalid_argument);
    entry.permission = Permission::World;
    EXPECT_THROW(registry.add(entry), std::invalid_argument);
    EXPECT_TRUE(registry.entries().empty());
}

} // namespace
// ROCLIC
