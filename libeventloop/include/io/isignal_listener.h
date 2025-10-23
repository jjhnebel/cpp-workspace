#ifndef EVENTLOOP_STUDY_INCLUDE_IO_ISIGNAL_LISTENER_H_
#define EVENTLOOP_STUDY_INCLUDE_IO_ISIGNAL_LISTENER_H_

#include "core/result.h"

class IEventSource;

class ISignalListener {
   public:
    virtual ~ISignalListener() = default;
    virtual Result OnSignal(IEventSource* source, int signal) = 0;
};

#endif  // EVENTLOOP_STUDY_INCLUDE_IO_ISIGNAL_LISTENER_H_
