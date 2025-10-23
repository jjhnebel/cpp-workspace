#ifndef EVENTLOOP_STUDY_INCLUDE_IO_SIGNAL_HANDLER_H_
#define EVENTLOOP_STUDY_INCLUDE_IO_SIGNAL_HANDLER_H_

#include <vector>
#include <zmq.hpp>

#include "core/ievent_source.h"
#include "core/result.h"

class ISignalListener;

class SignalHandler : public IEventSource {
   public:
    SignalHandler();
    ~SignalHandler() override;

    Result Init(const std::vector<int>& signals);
    void AddListener(ISignalListener* listener);

    std::vector<zmq::pollitem_t> GetFds() override;
    Result OnFd(const zmq::pollitem_t& item) override;

   private:
    int fd_;
    std::vector<ISignalListener*> listeners_;

    Result NotifyListeners(int signal);
};

#endif  // EVENTLOOP_STUDY_INCLUDE_IO_SIGNAL_HANDLER_H_