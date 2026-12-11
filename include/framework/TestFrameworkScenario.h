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

#ifndef TAFT_INCLUDE_FRAMEWORK_TESTFRAMEWORKSCENARIO_H_
#define TAFT_INCLUDE_FRAMEWORK_TESTFRAMEWORKSCENARIO_H_

#include <functional>
#include <memory>
#include <vector>

#include <log4cplus/logger.h>
#include "public/Scenario.h"
#include "public/SimulationTime.h"

#include "framework/Configuration.h"
#include "framework/FmsTestBench.h"
#include "framework/TestFrameworkAircraft.h"

namespace mitre::oss::taft {
class TestFrameworkScenario final : public mitre::oss::simcore::Scenario {
 public:
  using FmsTestBenchFactory = std::function<std::shared_ptr<FmsTestBench>(
      const AircraftConfiguration&, int)>;

  explicit TestFrameworkScenario(const ScenarioConfiguration& configuration,
                                 const FmsTestBenchFactory& bench_factory = {});
  void SimulateAllIterations() override;

 private:
  static log4cplus::Logger logger_;
  bool AdvanceAllAircraft(mitre::oss::simcore::SimulationTime& time);
  std::vector<std::shared_ptr<TestFrameworkAircraft>> aircraft_in_scenario_;
};
}  // namespace mitre::oss::taft

#endif  // TAFT_INCLUDE_FRAMEWORK_TESTFRAMEWORKSCENARIO_H_
