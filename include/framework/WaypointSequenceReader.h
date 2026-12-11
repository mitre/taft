// ****************************************************************************
// NOTICE
//
// This is the copyright work of The MITRE Corporation, and was produced for the U. S. Government under
// Contract Number 693KA8-22-C-00001, and is subject to Federal Aviation Administration Acquisition
// Management System Clause 3.5-13, Rights In Data-General (Oct. 2014), Alt. III and Alt. IV (Jan.
// 2009).

// No other use other than that granted to the U. S. Government, or to those acting on behalf of
// the U. S. Government, under that Clause is authorized without the express written permission of The
// MITRE Corporation.

// For further information, please contact The MITRE Corporation, Contracts
// Management Office, 7515 Colshire Drive, McLean, VA 22102-7539, (703) 983-6000.
//
// (c) 2026 The MITRE Corporation. All Rights Reserved.
// ****************************************************************************

#ifndef TAFT_INCLUDE_FRAMEWORK_WAYPOINTSEQUENCEREADER_H_
#define TAFT_INCLUDE_FRAMEWORK_WAYPOINTSEQUENCEREADER_H_

#include <string>
#include <vector>

#include <scalar/Angle.h>
#include <scalar/Length.h>
#include "utility/CustomUnits.h"

namespace mitre::oss::taft {
class WaypointSequenceReader final {
 public:
  struct WaypointSequenceRow {
    WaypointSequenceRow()
        : latitude(Units::ZERO_ANGLE),
          longitude(Units::ZERO_ANGLE),
          bank_angle(Units::ZERO_ANGLE),
          turn_radius(Units::ZERO_LENGTH) {}
    Units::Angle latitude;
    Units::Angle longitude;
    Units::Angle bank_angle;
    Units::Length turn_radius;
  };
  explicit WaypointSequenceReader(const std::string& file_name)
      : filename_(file_name) {}
  std::vector<WaypointSequenceRow> ReadFile();

 private:
  std::string filename_;
};
}  // namespace mitre::oss::taft

#endif  // TAFT_INCLUDE_FRAMEWORK_WAYPOINTSEQUENCEREADER_H_
