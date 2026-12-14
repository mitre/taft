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

#ifndef TAFT_INCLUDE_FRAMEWORK_NULLFMSTESTBENCH_H_
#define TAFT_INCLUDE_FRAMEWORK_NULLFMSTESTBENCH_H_

#include <stdexcept>

#include "public/AircraftState.h"
#include "public/Guidance.h"
#include "public/SimulationTime.h"
#include <scalar/Length.h>

#include "framework/FmsTestBench.h"

namespace mitre::oss::taft {

class NullFmsTestBench final : public FmsTestBench {
 public:
  InitialConditions GetInitialConditions() const override { throw std::runtime_error("No FMS test bench configured."); }

  mitre::oss::simcore::Guidance Update(const mitre::oss::simcore::SimulationTime&,
                                       const mitre::oss::simcore::AircraftState&) override {
    throw std::runtime_error("No FMS test bench configured.");
  }

  Units::Length GetDistanceToGo() const override { return Units::infinity(); }
  bool IsFinished() const override { return false; }
};

}  // namespace mitre::oss::taft

#endif  // TAFT_INCLUDE_FRAMEWORK_NULLFMSTESTBENCH_H_
