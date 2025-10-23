#include "core/event_loop.h"

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <iostream>

#include "core/ievent_source.h"

EventLoop::EventLoop() : stop_(false) {}

void EventLoop::Stop() {
    stop_ = true;
}

Result EventLoop::AddEventSource(IEventSource& source) {
    std::vector<zmq::pollitem_t> items = source.GetFds();

    for (const auto& item : items) {
        if (item.socket) {
            if (socket_map_.find(item.socket) != socket_map_.end()) {
                std::cerr << "Warning: duplicate socket\n";
                return kResultBad;
            }
            socket_map_[item.socket] = &source;
        } else if (item.fd != -1) {
            if (fd_map_.find(item.fd) != fd_map_.end()) {
                std::cerr << "Warning: duplicate fd " << item.fd << "\n";
                return kResultBad;
            }
            fd_map_[item.fd] = &source;
        } else {
            std::cerr << "Warning: neither socket nor fd set\n";
            return kResultBad;
        }

        poll_items_.push_back(item);
    }
    return kResultOk;
}

Result EventLoop::RemoveEventSource(IEventSource& source) {
    std::vector<zmq::pollitem_t> items = source.GetFds();

    for (const auto& item : items) {
        if (item.socket) {
            socket_map_.erase(item.socket);
            void* socket = item.socket;
            auto new_end =
                std::remove_if(poll_items_.begin(), poll_items_.end(),
                               [&socket](const auto& item) { return item.socket == socket; });
            poll_items_.erase(new_end, poll_items_.end());
        } else if (item.fd != -1) {
            fd_map_.erase(item.fd);
            int fd = item.fd;
            auto new_end = std::remove_if(poll_items_.begin(), poll_items_.end(),
                                          [&fd](const auto& item) { return item.fd == fd; });
            poll_items_.erase(new_end, poll_items_.end());
        }
    }
    return kResultOk;
}

Result EventLoop::Run() {
    stop_ = false;
    while (!stop_) {
        Result res = Poll(true);
        if (res != kResultOk) {
            std::cerr << "Poll failed with code: " << res << "\n";
            break;
        }
    }
    return kResultOk;
}

Result EventLoop::Poll(bool wait) {
    if (poll_items_.empty()) {
        return kResultOk;
    }

    std::cout << "Polling " << poll_items_.size() << " items\n";

    int timeout = wait ? -1 : 0;
    int r = zmq::poll(poll_items_.data(), poll_items_.size(), timeout);

    if (r < 0) {
        std::cerr << "zmq::poll() failed: " << std::strerror(errno) << "\n";
        return kResultBad;
    }

    if (r > 0) {
        std::cout << r << " items ready\n";  // Debug
    }

    if (r == 0 && wait) {
        // Timeout (shouldn't happen with -1 timeout)
        return kResultOk;
    }

    for (const auto& item : poll_items_) {
        if (item.revents) {
            if (item.socket) {
                auto it = socket_map_.find(item.socket);
                if (it != socket_map_.end()) {
                    Result res = it->second->OnFd(item);
                    if (res != kResultOk) {
                        return res;
                    }
                }
            } else if (item.fd >= 0) {
                auto it = fd_map_.find(item.fd);
                if (it != fd_map_.end()) {
                    Result res = it->second->OnFd(item);
                    if (res != kResultOk) {
                        return res;
                    }
                }
            }
        }
    }

    return kResultOk;
}