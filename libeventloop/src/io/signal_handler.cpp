#include "io/signal_handler.h"

#include <signal.h>
#include <sys/signalfd.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <iostream>

#include "io/isignal_listener.h"

SignalHandler::SignalHandler() : fd_(-1) {}

SignalHandler::~SignalHandler() {
    if (fd_ != -1) {
        ::close(fd_);
    }
}

Result SignalHandler::Init(const std::vector<int>& signals) {
    sigset_t mask;
    ::sigemptyset(&mask);

    for (int sig : signals) {
        ::sigaddset(&mask, sig);
    }

    // Block normal signal handling
    if (::sigprocmask(SIG_BLOCK, &mask, nullptr) == -1) {
        std::cerr << "sigprocmask failed: " << std::strerror(errno) << "\n";
        return kResultBad;
    }

    // Create signalfd
    fd_ = ::signalfd(-1, &mask, SFD_NONBLOCK | SFD_CLOEXEC);
    if (fd_ == -1) {
        std::cerr << "signalfd failed: " << std::strerror(errno) << "\n";
        return kResultBad;
    }

    std::cout << "SignalHandler: fd = " << fd_ << "\n";
    return kResultOk;
}

void SignalHandler::AddListener(ISignalListener* listener) {
    listeners_.push_back(listener);
}

std::vector<zmq::pollitem_t> SignalHandler::GetFds() {
    return {{nullptr, fd_, ZMQ_POLLIN, 0}};
}

Result SignalHandler::OnFd(const zmq::pollitem_t& item) {
    if (item.fd != fd_) {
        return kResultBad;
    }

    if (item.revents & ZMQ_POLLIN) {
        struct signalfd_siginfo siginfo;
        ssize_t s = ::read(fd_, &siginfo, sizeof(siginfo));

        if (s != sizeof(siginfo)) {
            if (errno == EAGAIN) {
                return kResultOk;
            }
            std::cerr << "Error reading signalfd: " << std::strerror(errno) << "\n";
            return kResultBad;
        }

        return NotifyListeners(siginfo.ssi_signo);
    }

    return kResultOk;
}

Result SignalHandler::NotifyListeners(int signal) {
    for (auto* listener : listeners_) {
        Result res = listener->OnSignal(this, signal);
        if (res != kResultOk) {
            return res;
        }
    }
    return kResultOk;
}
