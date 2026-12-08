#pragma once

#include <string>

#include "common/fd.hpp"
#include "common/result.hpp"

namespace osweb {

enum class ListenerError {
    kSocket,
};

class Listener {
public:
    static Result<Listener, ListenerError> bind_listen(const std::string& host, int port);

    Fd accept_client();

    int fd() const;

    Listener(Listener&&) = default;
    Listener& operator=(Listener&&) = default;

    Listener(const Listener&) = delete;
    Listener& operator=(const Listener&) = delete;

private:
    explicit Listener(Fd socket);

    Fd socket_;
};

}  // namespace osweb