#include "common/fd.hpp"

#include <doctest/doctest.h>
#include <fcntl.h>
#include <unistd.h>

#include <array>
#include <cerrno>

#include "common/limits.hpp"

namespace {

int flags_of(int raw_fd) {
    return ::fcntl(raw_fd, F_GETFD);
}

void abandon(int raw_fd) {
    osweb::Fd owned(raw_fd);
}

}  // namespace

TEST_CASE("destructor closes the descriptor") {
    std::array<int, 2> ends{};
    REQUIRE(::pipe(ends.data()) == 0);
    osweb::Fd reader(ends[0]);
    const int write_fd = ends[1];
    abandon(write_fd);
    const int flags = flags_of(write_fd);
    const int error = errno;
    CHECK(flags == -1);
    CHECK(error == EBADF);
}

TEST_CASE("move leaves the source closed and the owner open") {
    std::array<int, 2> ends{};
    REQUIRE(::pipe(ends.data()) == 0);
    osweb::Fd reader(ends[0]);
    osweb::Fd original(ends[1]);
    osweb::Fd owner(std::move(original));
    // The assertion reads the moved-from wrapper to prove it no longer owns the descriptor.
    CHECK_FALSE(static_cast<bool>(original));  // NOLINT(bugprone-use-after-move)
    CHECK(owner.get() == ends[1]);
    CHECK(flags_of(ends[1]) != -1);
}

TEST_CASE("move assignment closes the previous descriptor") {
    std::array<int, 2> first{};
    std::array<int, 2> second{};
    REQUIRE(::pipe(first.data()) == 0);
    REQUIRE(::pipe(second.data()) == 0);
    osweb::Fd keep_first_read(first[0]);
    osweb::Fd keep_second_read(second[0]);
    osweb::Fd destination(first[1]);
    osweb::Fd source(second[1]);
    destination = std::move(source);
    const int flags = flags_of(first[1]);
    const int error = errno;
    CHECK(flags == -1);
    CHECK(error == EBADF);
    CHECK(destination.get() == second[1]);
    // The assertion reads the moved-from wrapper to prove it no longer owns the descriptor.
    CHECK_FALSE(static_cast<bool>(source));  // NOLINT(bugprone-use-after-move)
}

TEST_CASE("release transfers ownership out of the wrapper") {
    std::array<int, 2> ends{};
    REQUIRE(::pipe(ends.data()) == 0);
    osweb::Fd reader(ends[0]);
    osweb::Fd writer(ends[1]);
    const int released = writer.release();
    CHECK(released == ends[1]);
    CHECK_FALSE(static_cast<bool>(writer));
    CHECK(flags_of(released) != -1);
    osweb::Fd adopted(released);
    CHECK(static_cast<bool>(adopted));
}

TEST_CASE("reset of a moved-from fd does not close a reused descriptor") {
    std::array<int, 2> ends{};
    REQUIRE(::pipe(ends.data()) == 0);
    osweb::Fd keep_read(ends[0]);
    osweb::Fd outer(ends[1]);
    osweb::Fd inner(std::move(outer));
    inner.reset(osweb::kInvalidFd);
    const int closed_flags = flags_of(ends[1]);
    const int closed_error = errno;
    CHECK(closed_flags == -1);
    CHECK(closed_error == EBADF);
    std::array<int, 2> reused{};
    REQUIRE(::pipe(reused.data()) == 0);
    const bool is_number_reused = reused[0] == ends[1] || reused[1] == ends[1];
    REQUIRE(is_number_reused);
    // Reset the moved-from wrapper. It must not close the descriptor number the new pipe reused.
    outer.reset(osweb::kInvalidFd);  // NOLINT(bugprone-use-after-move)
    CHECK(flags_of(reused[0]) != -1);
    CHECK(flags_of(reused[1]) != -1);
    osweb::Fd reused_read(reused[0]);
    osweb::Fd reused_write(reused[1]);
}
