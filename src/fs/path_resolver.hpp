#pragma once

#include <cstdint>
#include <ctime>
#include <string>

#include "common/fd.hpp"
#include "common/result.hpp"

namespace osweb {

enum class PathError {
    kInvalid,
    kNotFound,
    kForbidden,
    kSyscall,
};

struct OpenedFile {
    Fd fd;
    std::string rel_path;
    std::time_t last_modified;
    std::uint64_t size;
};

using OpenResult = Result<OpenedFile, PathError>;

class PathResolver {
public:
    static Result<PathResolver, PathError> create(const std::string& document_root);

    OpenResult open_path(const std::string& request_path) const;

    PathResolver(PathResolver&&) = default;
    PathResolver& operator=(PathResolver&&) = default;

    PathResolver(const PathResolver&) = delete;
    PathResolver& operator=(const PathResolver&) = delete;

private:
    PathResolver(std::string root_path, Fd root_fd);

    std::string root_path_;
    Fd root_fd_;
};

}  // namespace osweb