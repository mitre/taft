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

#include "framework/TestFrameworkScenario.h"

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string>

#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>
#include "public/SimulationTime.h"

#include "framework/AircraftStateWriter.h"
#include "framework/Configuration.h"
#include "framework/FrameworkAircraftLoader.h"
#include "framework/NullFmsTestBench.h"
#include "framework/TestFrameworkAircraft.h"

#ifdef MITRE_BADA3_LIBRARY
#include "bada/Bada3Factory.h"
#include "public/Atmosphere.h"
#endif

namespace mitre::oss::taft {

log4cplus::Logger TestFrameworkScenario::logger_ =
    log4cplus::Logger::getInstance("TestFrameworkScenario");

TestFrameworkScenario::TestFrameworkScenario(
    const ScenarioConfiguration& configuration,
    const FmsTestBenchFactory& bench_factory) {
  SetScenarioName(configuration.GetScenarioName());
#ifdef MITRE_BADA3_LIBRARY
  if (configuration.bada_data_path.empty()) {
    throw std::runtime_error(configuration.source_file.string() +
                             ": bada_data_path: required by the BADA provider");
  }
  aaesim::bada::Bada3Factory::SetBadaDataPath(
      configuration.bada_data_path.string(),
      mitre::oss::simcore::Atmosphere::AtmosphereType::BADA37);
#endif
  int aircraft_id = 1;
  for (const auto& aircraft : configuration.aircraft) {
    auto bench = bench_factory ? bench_factory(aircraft, aircraft_id)
                               : std::make_shared<NullFmsTestBench>();
    aircraft_in_scenario_.push_back(
        FrameworkAircraftLoader(aircraft, aircraft_id, bench).BuildAircraft());
    ++aircraft_id;
  }
}

void TestFrameworkScenario::SimulateAllIterations() {
  LOG4CPLUS_INFO(logger_, "Running TAFT scenario " << GetScenarioName());
  mitre::oss::simcore::SimulationTime time;
  bool scenario_complete = false;
  while (!scenario_complete) {
    scenario_complete = AdvanceAllAircraft(time);
    time.Increment();
  }
  LOG4CPLUS_INFO(logger_, "TAFT scenario complete; writing data files.");
  AircraftStateWriter writer(aircraft_in_scenario_.size() > 1);
  writer.SetScenarioName(GetScenarioName());
  for (const auto& aircraft : aircraft_in_scenario_) {
    writer.Gather(aircraft->GetAircraftStates());
  }
  writer.Finish();
}

bool TestFrameworkScenario::AdvanceAllAircraft(
    mitre::oss::simcore::SimulationTime& time) {
  bool all_aircraft_complete = true;
  auto advance_aircraft =
      [&all_aircraft_complete,
       &time](std::shared_ptr<TestFrameworkAircraft>& aircraft) {
        bool aircraft_finished = aircraft->Update(time);

        all_aircraft_complete = all_aircraft_complete && aircraft_finished;
      };
  std::for_each(aircraft_in_scenario_.begin(), aircraft_in_scenario_.end(),
                advance_aircraft);
  return all_aircraft_complete;
}

}  // namespace mitre::oss::taft
