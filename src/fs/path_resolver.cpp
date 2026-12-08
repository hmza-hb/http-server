#include "fs/path_resolver.hpp"

#include <fcntl.h>
#include <limits.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <sstream>
#include <vector>

namespace osweb {
namespace {

constexpr int kSyscallError = -1;

std::string normalize_lexical(const std::string& raw) {
    std::stringstream input(raw);
    std::string segment;
    std::vector<std::string> parts;
    while (std::getline(input, segment, '/')) {
        if (segment.empty() || segment == ".") {
            continue;
        }
        if (segment == "..") {
            if (!parts.empty()) {
                parts.pop_back();
            }
            continue;
        }
        parts.push_back(segment);
    }
    std::ostringstream out;
    for (const std::string& part : parts) {
        out << '/' << part;
    }
    const std::string built = out.str();
    if (built.empty()) {
        return "/";
    }
    return built;
}

bool read_proc_fd_link(int fd, std::string* out_path) {
    std::ostringstream proc_path;
    proc_path << "/proc/self/fd/" << fd;
    char buffer[PATH_MAX + 1];
    const ssize_t length = ::readlink(proc_path.str().c_str(), buffer, PATH_MAX);
    if (length < 0) {
        return false;
    }
    buffer[length] = '\0';
    *out_path = buffer;
    return !out_path->empty();
}

bool path_within_root(const std::string& root, const std::string& resolved) {
    if (resolved.size() < root.size()) {
        return false;
    }
    if (resolved.compare(0, root.size(), root) != 0) {
        return false;
    }
    if (resolved.size() == root.size()) {
        return true;
    }
    return resolved[root.size()] == '/';
}

OpenResult map_errno_open() {
    if (errno == ENOENT) {
        return OpenResult::failure(PathError::kNotFound);
    }
    if (errno == EACCES) {
        return OpenResult::failure(PathError::kForbidden);
    }
    return OpenResult::failure(PathError::kSyscall);
}

}  // namespace

Result<PathResolver, PathError> PathResolver::create(const std::string& document_root) {
    const int root_raw = open(document_root.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (root_raw == kSyscallError) {
        return Result<PathResolver, PathError>::failure(PathError::kSyscall);
    }
    char resolved_root[PATH_MAX];
    char* real = realpath(document_root.c_str(), resolved_root);
    if (real == nullptr) {
        return Result<PathResolver, PathError>::failure(PathError::kSyscall);
    }
    const std::string root_real = resolved_root;
    return Result<PathResolver, PathError>::success(PathResolver(root_real, Fd(root_raw)));
}

PathResolver::PathResolver(std::string root_path, Fd root_fd)
    : root_path_(std::move(root_path)), root_fd_(std::move(root_fd)) {}

OpenResult PathResolver::open_path(const std::string& request_path) const {
    const std::string normalized = normalize_lexical(request_path);
    std::string rel = normalized;
    if (!rel.empty() && rel.front() == '/') {
        rel.erase(rel.begin());
    }
    if (rel.empty()) {
        rel = "index.html";
    }
    const int file_raw =
        openat(root_fd_.get(), rel.empty() ? "." : rel.c_str(), O_RDONLY | O_CLOEXEC);
    if (file_raw == kSyscallError) {
        return map_errno_open();
    }
    Fd file_fd(file_raw);
    struct stat st{};
    if (fstat(file_fd.get(), &st) != 0) {
        return OpenResult::failure(PathError::kSyscall);
    }
    if (!S_ISREG(st.st_mode)) {
        return OpenResult::failure(PathError::kNotFound);
    }
    std::string link_path;
    if (!read_proc_fd_link(file_fd.get(), &link_path)) {
        return OpenResult::failure(PathError::kSyscall);
    }
    if (!path_within_root(root_path_, link_path)) {
        return OpenResult::failure(PathError::kForbidden);
    }
    OpenedFile opened{std::move(file_fd), normalized, st.st_mtime,
                      static_cast<std::uint64_t>(st.st_size)};
    return OpenResult::success(std::move(opened));
}

}  // namespace osweb