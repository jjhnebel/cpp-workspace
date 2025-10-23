#ifndef COMMON_RESULT_H_
#define COMMON_RESULT_H_

#include <cstdint>

namespace common {

using Result = int32_t;
inline constexpr Result kResultOk = 0;
inline constexpr Result kResultBad = -1;

}  // namespace common

#endif  // COMMON_RESULT_H_
