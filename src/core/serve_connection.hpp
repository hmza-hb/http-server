#pragma once

#include "common/fd.hpp"
#include "core/serve_context.hpp"
#include "http/status.hpp"

namespace osweb {

void serve_connection(Fd client, ServeContext& ctx);
bool send_http_error(Fd& client, ServeContext& ctx, StatusCode code);

}  // namespace osweb