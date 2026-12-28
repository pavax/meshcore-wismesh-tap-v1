#include "GpsCourse.h"
#include "target.h"
#include <helpers/sensors/RakI2cGpsDriver.h>

extern RakI2cGpsDriver gps_driver;   // defined in the variant's target.cpp

namespace {
// An explicit instantiation may name a private member, so the submodule stays unchanged.
struct GnssMember {
  typedef SFE_UBLOX_GNSS RakI2cGpsDriver::*type;
  friend type memberOf(GnssMember);
};
template <typename Tag, typename Tag::type M> struct Expose {
  friend typename Tag::type memberOf(Tag) { return M; }
};
template struct Expose<GnssMember, &RakI2cGpsDriver::_gnss>;
}

bool gpsCourseOverGroundDeg(float& deg_out) {
  if (!gps_driver.hasFix()) return false;
  SFE_UBLOX_GNSS& gnss = gps_driver.*memberOf(GnssMember());
  if (gnss.getGroundSpeed(2) < 500) return false;          // mm/s
  if (gnss.getHeadingAccEst(2) > 2500000UL) return false;  // 25 deg
  float deg = gnss.getHeading(2) / 100000.0f;
  while (deg < 0.0f) deg += 360.0f;
  while (deg >= 360.0f) deg -= 360.0f;
  deg_out = deg;
  return true;
}
