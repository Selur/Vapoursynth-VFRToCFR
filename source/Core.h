#ifndef VFRTOCFR_CORE_H_
#define VFRTOCFR_CORE_H_

#include <cstdint>
#include <string>
#include <vector>

namespace vfrtocfr {

// Maps every CFR output frame to a source frame; returns an error message, empty on success.
std::string buildFrameMap(const std::string &timecodes, int64_t fpsNum, int64_t fpsDen, bool allowDrop, std::vector<unsigned int> &frameMap);

}

#endif
