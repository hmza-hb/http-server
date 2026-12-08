#pragma once

#include <cassert>
#include <cstdlib>
#include <utility>
#include <variant>

namespace osweb {

template <class T, class E>
class Result {
public:
    static Result success(T value) {
        return Result(OkTag{}, std::move(value));
    }

    static Result failure(E error) {
        return Result(ErrTag{}, std::move(error));
    }

    bool ok() const {
        return std::holds_alternative<OkBox>(storage_);
    }

    const T& value() const {
        const OkBox* box = std::get_if<OkBox>(&storage_);
        if (box == nullptr) {
            fail_access();
        }
        return box->held;
    }

    const E& error() const {
        const ErrBox* box = std::get_if<ErrBox>(&storage_);
        if (box == nullptr) {
            fail_access();
        }
        return box->held;
    }

private:
    struct OkTag {};
    struct ErrTag {};
    struct OkBox {
        T held;
    };
    struct ErrBox {
        E held;
    };

    Result(OkTag, T value) : storage_(OkBox{std::move(value)}) {}

    Result(ErrTag, E error) : storage_(ErrBox{std::move(error)}) {}

    [[noreturn]] static void fail_access() {
        assert(false);
        std::abort();
    }

    std::variant<OkBox, ErrBox> storage_;
};

}  // namespace osweb
