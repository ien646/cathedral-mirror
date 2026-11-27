#pragma once

#include <cathedral/bits/macros.hpp>
#include <cathedral/bits/move.hpp>

namespace cathedral
{
    template <typename Func>
    class defer_guard
    {
    public:
        explicit defer_guard(Func func)
            : _func(MOVE(func))
        {
        }

        ~defer_guard() { _func(); }

    private:
        Func _func;
    };
} // namespace cathedral

#define CATHEDRAL_DEFER(f)                                                                                                  \
    defer_guard CATHEDRAL_CONCAT(__cathedral__defer_guard_, __COUNTER__)                                                    \
    {                                                                                                                       \
        [&] { f; }                                                                                                          \
    }
