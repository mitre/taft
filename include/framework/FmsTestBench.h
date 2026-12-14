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

#ifndef TAFT_INCLUDE_FRAMEWORK_FMSTESTBENCH_H_
#define TAFT_INCLUDE_FRAMEWORK_FMSTESTBENCH_H_

#include <memory>

#include "public/AircraftState.h"
#include "public/EarthModel.h"
#include "public/EllipsoidalPositionEstimator.h"
#include "public/Guidance.h"
#include "public/SimulationTime.h"
#include <scalar/Angle.h>
#include <scalar/Length.h>

namespace mitre::oss::taft {

class FmsTestBench {
 public:
  struct InitialConditions {
    mitre::oss::simcore::EarthModel::GeodeticPosition geodetic_position;
    Units::Length altitude_msl;
    double mach_number{0.0};
    Units::Angle ground_course_enu;
    std::shared_ptr<mitre::oss::simcore::EllipsoidalPositionEstimator> position_estimator;
  };

  virtual ~FmsTestBench() = default;

  virtual InitialConditions GetInitialConditions() const = 0;
  virtual mitre::oss::simcore::Guidance Update(const mitre::oss::simcore::SimulationTime& time,
                                               const mitre::oss::simcore::AircraftState& state) = 0;

  virtual Units::Length GetDistanceToGo() const = 0;
  virtual bool IsFinished() const = 0;
};

}  // namespace mitre::oss::taft

#endif  // TAFT_INCLUDE_FRAMEWORK_FMSTESTBENCH_H_
