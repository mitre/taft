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

#include "framework/SpeedCommandsFromStaticData.h"

#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "gtest/gtest.h"
#include "public/AircraftSpeed.h"
#include "public/AircraftState.h"
#include "public/DynamicsState.h"
#include "public/FlightDeckApplication.h"
#include "public/Guidance.h"
#include "public/SimulationTime.h"
#include <scalar/Speed.h>
#include <scalar/Time.h>

namespace mitre::oss::taft::test {
namespace {
SpeedCommandsFromStaticData::SpeedRecord Record(double time, double speed) {
  SpeedCommandsFromStaticData::SpeedRecord record;
  record.simtime = Units::SecondsTime(time);
  record.speed_command = Units::MetersPerSecondSpeed(speed);
  return record;
}

mitre::oss::simcore::Guidance Update(
    mitre::oss::simcore::FlightDeckApplication& application, double time) {
  mitre::oss::simcore::Guidance planned;
  planned.SetValid(true);
  planned.SetSelectedSpeedType(SpeedValueType::MACH_SPEED);
  planned.SetMachCommand(0.78);
  return application.Update(
      mitre::oss::simcore::SimulationTime::Of(Units::SecondsTime(time)),
      planned, mitre::oss::simcore::DynamicsState{},
      mitre::oss::simcore::AircraftState{});
}
}  // namespace

TEST(SpeedReplayTest, InterpolatesAndIncludesBothEndpoints) {
  SpeedCommandsFromStaticData replay(
      {Record(10, 100), Record(20, 120), Record(30, 160)},
      Units::SecondsTime(0));
  for (const auto& sample : std::vector<std::pair<double, double>>{
           {10, 100}, {15, 110}, {20, 120}, {25, 140}, {30, 160}}) {
    SCOPED_TRACE(sample.first);
    const auto command = Update(replay, sample.first);
    EXPECT_TRUE(command.IsValid());
    EXPECT_EQ(command.GetSelectedSpeedType(),
              SpeedValueType::INDICATED_AIR_SPEED);
    EXPECT_NEAR(Units::MetersPerSecondSpeed(command.m_ias_command).value(),
                sample.second, 1e-9);
  }
  EXPECT_FALSE(Update(replay, 9).IsValid());
  EXPECT_FALSE(Update(replay, 31).IsValid());
}

TEST(SpeedReplayTest, UsesDelayedTimeForLookupAndInterpolation) {
  SpeedCommandsFromStaticData replay(
      {Record(10, 100), Record(20, 120), Record(30, 160)},
      Units::SecondsTime(2));
  EXPECT_FALSE(Update(replay, 11).IsValid());
  EXPECT_NEAR(
      Units::MetersPerSecondSpeed(Update(replay, 12).m_ias_command).value(),
      100, 1e-9);
  EXPECT_NEAR(
      Units::MetersPerSecondSpeed(Update(replay, 17).m_ias_command).value(),
      110, 1e-9);
  EXPECT_NEAR(
      Units::MetersPerSecondSpeed(Update(replay, 22).m_ias_command).value(),
      120, 1e-9);
  EXPECT_NEAR(
      Units::MetersPerSecondSpeed(Update(replay, 32).m_ias_command).value(),
      160, 1e-9);
  EXPECT_FALSE(Update(replay, 33).IsValid());
}

TEST(SpeedReplayTest, DefaultApplicationIsInactive) {
  SpeedCommandsFromStaticData empty;
  EXPECT_FALSE(empty.IsActive());
  EXPECT_FALSE(Update(empty, 0).IsValid());
}

TEST(SpeedReplayTest, RejectsInvalidSamplesAndDelay) {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const std::vector<std::pair<
      const char*, std::vector<SpeedCommandsFromStaticData::SpeedRecord>>>
      invalid = {{"empty", {}},
                 {"single sample", {Record(0, 100)}},
                 {"duplicate times", {Record(0, 100), Record(0, 120)}},
                 {"decreasing times", {Record(1, 100), Record(0, 120)}},
                 {"NaN time", {Record(nan, 100), Record(1, 120)}},
                 {"infinite time", {Record(0, 100), Record(inf, 120)}},
                 {"negative speed", {Record(0, -1), Record(1, 120)}},
                 {"zero speed", {Record(0, 0), Record(1, 120)}},
                 {"NaN speed", {Record(0, 100), Record(1, nan)}},
                 {"infinite speed", {Record(0, inf), Record(1, 120)}}};
  for (const auto& [label, records] : invalid) {
    SCOPED_TRACE(label);
    EXPECT_THROW(SpeedCommandsFromStaticData(records, Units::SecondsTime(0)),
                 std::invalid_argument);
  }
  for (double delay : {-1.0, nan, inf}) {
    SCOPED_TRACE(delay);
    EXPECT_THROW((SpeedCommandsFromStaticData({Record(0, 100), Record(1, 120)},
                                              Units::SecondsTime(delay))),
                 std::invalid_argument);
  }
}
}  // namespace mitre::oss::taft::test
