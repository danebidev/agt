#pragma once

#include <sys/epoll.h>

#include <memory>
#include <vector>
#include <functional>
#include <type_traits>

namespace agt::utils {

template <typename ...Args>
struct Signal {
public:
    using Callback = std::function<void(Args...)>;
    using CallbackWithUnsub = std::function<void(std::function<void()>, Args...)>;

    template <typename F>
    void subscribe(F&& f) {
        if constexpr (std::is_invocable_v<F, Args...>) {
            subscribers.push_back({std::move(f), std::make_shared<bool>(true)});
        } else if constexpr (std::is_invocable_v<F, std::function<void()>, Args...>) {
            auto active = std::make_shared<bool>(true);
            auto unsub = [active]() {
                *active = false;
            };
            subscribers.push_back({[f = std::move(f), unsub](Args... args) {
                f(unsub, args...);
            }, active});
        } else {
            static_assert(std::is_invocable_v<F, Args...>, "Invalid callback signature");
        }
    }

    void operator()(Args... args) {
        ++depth;
        for(auto &s : subscribers) {
            if(*s.active)
                s.f(args...);
        }
        --depth;

        if(depth == 0) {
            subscribers.erase(std::remove_if(subscribers.begin(), subscribers.end(),
                                             [](const Slot& s) {
                                                return !*s.active;
                                             }), subscribers.end());
        }
    }

private:
    struct Slot {
        Callback f;
        std::shared_ptr<bool> active;
    };
    std::vector<Slot> subscribers;
    int depth = 0;
};

struct EventLoop {
    using cb = std::function<void(uint32_t events)>;
public:
    EventLoop();
    ~EventLoop();

    void start();
    void stop() { running = false; }

    void add(int fd, uint32_t ev, cb&& callback);
    void mod(int fd, uint32_t ev, cb&& callback);
    void remove(int fd);

    Signal<> pre_poll;
    Signal<> post_poll;

private:
    int epoll_fd = -1;
    bool running = false;

    std::vector<epoll_event> events;
    std::unordered_map<int, cb> callbacks;
};

} // namespace agt::utils
