#pragma once

namespace osweb {

class Fd {
public:
    explicit Fd(int raw_fd);
    ~Fd();

    Fd(const Fd&) = delete;
    Fd& operator=(const Fd&) = delete;

    Fd(Fd&& other) noexcept;
    Fd& operator=(Fd&& other) noexcept;

    int get() const;
    int release();
    void reset(int raw_fd);
    explicit operator bool() const;

private:
    bool is_open() const;

    int fd_;
};

}  // namespace osweb
