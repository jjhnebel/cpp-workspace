#ifndef EVENTLOOP_STUDY_INCLUDE_ISTOPPABLE_H_
#define EVENTLOOP_STUDY_INCLUDE_ISTOPPABLE_H_

class IStoppable {
   public:
    virtual ~IStoppable() = default;
    virtual void Stop() = 0;
};

#endif  // EVENTLOOP_STUDY_INCLUDE_ISTOPPABLE_H_