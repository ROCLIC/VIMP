// ROCLIC
#pragma once
#include <memory>
#include <span>

namespace vimp {
class ConsoleInput {
  public:
    ConsoleInput();
    ~ConsoleInput();
    // ROCLIC
    ConsoleInput(const ConsoleInput &) = delete;
    ConsoleInput &operator=(const ConsoleInput &) = delete;
    std::size_t read(std::span<char> keys);
    bool closed() const;
    bool terminal() const;

  private:
    struct State;
    std::unique_ptr<State> state_;
};
} // namespace vimp
// ROCLIC
