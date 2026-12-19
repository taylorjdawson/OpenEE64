// Synchronous request from EEGraphicObject's first media user. The owner
// borrows the name and frame map for the duration of this call only.
#ifndef EE_EEMEDIAMODEL_H
#define EE_EEMEDIAMODEL_H

#include <map>

class UString;
class GEModel;

struct EEMediaModel {
    enum { kRoot = 14, kShadow = 15 };
    const UString& mName;
    std::map<unsigned long, long>& mFrames;
    unsigned long mPart;

    // Optional private preparation before registration. No nested loads,
    // world access, retained pointers or changes to already cached models.
    bool (*mPrepare)(GEModel*, void*) = nullptr;
    void* mContext = nullptr;
};

#endif
