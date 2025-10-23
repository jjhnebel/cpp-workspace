#include "core/composite_event_source.h"

#include <algorithm>
#include <iostream>

Result CompositeEventSource::AddChild(IEventSource& child) {
    // Get the child's poll items
    std::vector<zmq::pollitem_t> child_items = child.GetFds();

    for (const auto& item : child_items) {
        // Check for duplicates
        if (item.socket != nullptr) {
            if (socket_map_.find(item.socket) != socket_map_.end()) {
                std::cerr << "CompositeEventSource: Duplicate socket\n";
                return kResultBad;
            }
            socket_map_[item.socket] = &child;
        } else if (item.fd >= 0) {
            if (fd_map_.find(item.fd) != fd_map_.end()) {
                std::cerr << "CompositeEventSource: Duplicate fd " << item.fd << "\n";
                return kResultBad;
            }
            fd_map_[item.fd] = &child;
        } else {
            std::cerr << "CompositeEventSource: Invalid poll item\n";
            return kResultBad;
        }

        // Add to our collection
        items_.push_back(item);
    }

    return kResultOk;
}

Result CompositeEventSource::RemoveChild(IEventSource& child) {
    std::vector<zmq::pollitem_t> child_items = child.GetFds();

    for (const auto& item : child_items) {
        if (item.socket != nullptr) {
            socket_map_.erase(item.socket);

            // Remove from items_
            items_.erase(std::remove_if(
                             items_.begin(), items_.end(),
                             [&item](const zmq::pollitem_t& i) { return i.socket == item.socket; }),
                         items_.end());
        } else if (item.fd >= 0) {
            fd_map_.erase(item.fd);

            // Remove from items_
            items_.erase(
                std::remove_if(items_.begin(), items_.end(),
                               [&item](const zmq::pollitem_t& i) { return i.fd == item.fd; }),
                items_.end());
        }
    }

    return kResultOk;
}

std::vector<zmq::pollitem_t> CompositeEventSource::GetFds() {
    return items_;
}

Result CompositeEventSource::OnFd(const zmq::pollitem_t& item) {
    // Find which child owns this fd/socket and delegate
    if (item.socket != nullptr) {
        auto it = socket_map_.find(item.socket);
        if (it == socket_map_.end()) {
            std::cerr << "CompositeEventSource: Unknown socket\n";
            return kResultBad;
        }
        return it->second->OnFd(item);
    } else if (item.fd >= 0) {
        auto it = fd_map_.find(item.fd);
        if (it == fd_map_.end()) {
            std::cerr << "CompositeEventSource: Unknown fd " << item.fd << "\n";
            return kResultBad;
        }
        return it->second->OnFd(item);
    }

    return kResultBad;
}
