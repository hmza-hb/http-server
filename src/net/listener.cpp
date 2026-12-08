#include "net/listener.hpp"

#include "common/limits.hpp"
#include "platform/socket_ops.hpp"

namespace osweb {

Result<Listener, ListenerError> Listener::bind_listen(const std::string& host, int port) {
    FdResult created = create_listener(host, port);
    if (!created.ok()) {
        return Result<Listener, ListenerError>::failure(ListenerError::kSocket);
    }
    return Result<Listener, ListenerError>::success(Listener(std::move(created).take_value()));
}

Listener::Listener(Fd socket) : socket_(std::move(socket)) {}

Fd Listener::accept_client() {
    FdResult accepted = accept_connection(socket_);
    if (!accepted.ok()) {
        return Fd(kInvalidFd);
    }
    return accepted.take_value();
}

int Listener::fd() const {
    return socket_.get();
}

}  // namespace osweb