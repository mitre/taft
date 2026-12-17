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

#include "framework/WeatherTruthFromStaticData.h"

#include <filesystem>
#include <stdexcept>
#include <string>

#include "gtest/gtest.h"
#include "public/SimulationTime.h"
#include <scalar/Length.h>
#include <scalar/Speed.h>
#include <scalar/Temperature.h>
#include <scalar/Time.h>

#include "test_support.h"

namespace mitre::oss::taft::test {
class WeatherTruthTest : public TemporaryDirectoryTest {
 protected:
  const std::string weather_header = "time,dtg,wx,wy,dwx,dwy,temperature,Pressure[Pa]\n";
};

TEST_F(WeatherTruthTest, SelectsSampleBySimulationTime) {
  WeatherTruthFromStaticData test_weather = WeatherTruthFromStaticData();
  test_weather.Initialize((std::filesystem::path(TAFT_SOURCE_DIR) / "unittest/resources/test_env_file.csv").string(),
                          Units::zero(), WeatherTruthFromStaticData::DataIndexParameter::SIMULATION_TIME);
  test_weather.Update(mitre::oss::simcore::SimulationTime::Of(Units::SecondsTime(1.0)), Units::zero(), Units::zero());
  Units::KelvinTemperature actual_temp = test_weather.GetTemperature();
  const Units::KelvinTemperature expected_temp(226);
  EXPECT_NEAR(actual_temp.value(), expected_temp.value(), 1e-10);
  constexpr double mach_number = 0.75;
  const Units::MetersPerSecondSpeed expected_tas =
      mach_number * test_weather.getAtmosphere()->SpeedOfSound(expected_temp);
  const Units::MetersPerSecondSpeed actual_tas = test_weather.MachToTAS(mach_number, Units::zero());
  EXPECT_NEAR(actual_tas.value(), expected_tas.value(), 1e-10);
}

TEST_F(WeatherTruthTest, SelectsSampleByDistanceToGo) {
  WeatherTruthFromStaticData test_weather = WeatherTruthFromStaticData();
  test_weather.Initialize((std::filesystem::path(TAFT_SOURCE_DIR) / "unittest/resources/test_env_file.csv").string(),
                          Units::zero(), WeatherTruthFromStaticData::DataIndexParameter::DISTANCE_TO_GO);
  test_weather.Update(mitre::oss::simcore::SimulationTime::Of(Units::ZERO_TIME), Units::MetersLength(900.0),
                      Units::zero());
  Units::KelvinTemperature actual_temp = test_weather.GetTemperature();
  const Units::KelvinTemperature expected_temp(226);
  EXPECT_NEAR(actual_temp.value(), expected_temp.value(), 1e-10);
}

TEST_F(WeatherTruthTest, ReplaysSampledWeatherWithNominalAtmosphere) {
  const auto file = Write("environment.csv", weather_header + "0,100,0,0,0,0,225,24000\n1,0,0,0,0,0,260,90000\n");
  WeatherTruthFromStaticData weather;
  const Units::FeetLength cruise(35000);
  const auto nominal_temperature = weather.getAtmosphere()->GetTemperature(cruise);
  const Units::KelvinTemperature expected_offset = Units::KelvinTemperature(225) - nominal_temperature;
  const auto offset = weather.Initialize(file.string(), cruise, WeatherTruthFromStaticData::SIMULATION_TIME);
  EXPECT_NEAR(offset.value(), expected_offset.value(), 1e-10);
  EXPECT_DOUBLE_EQ(weather.GetTemperature().value(), 225);
  EXPECT_DOUBLE_EQ(weather.getAtmosphere()->GetTemperature(cruise).value(), nominal_temperature.value());
  weather.Update(mitre::oss::simcore::SimulationTime::Of(Units::SecondsTime(1)), Units::zero(), Units::FeetLength(3000));
  EXPECT_DOUBLE_EQ(weather.GetTemperature().value(), 260);
  EXPECT_DOUBLE_EQ(weather.getAtmosphere()->GetTemperature(cruise).value(), nominal_temperature.value());
}

TEST_F(WeatherTruthTest, InitializesZeroWind) {
  WeatherTruthFromStaticData test_weather = WeatherTruthFromStaticData::CreateZeroTruthWind();
  test_weather.Update(mitre::oss::simcore::SimulationTime::Of(Units::ZERO_TIME), Units::zero(), Units::zero());
  Units::KelvinTemperature expected_temp(288.15);
  EXPECT_EQ(test_weather.GetTemperature().value(), expected_temp.value());
}

TEST_F(WeatherTruthTest, UsesSampledPressureAndTemperatureForDensity) {
  const auto file = Write("pressure.csv",
                          "time,dtg,wx,wy,dwx,dwy,temperature,Pressure[Pa]\r\n"
                          "0,100,0,0,0,0,225,22800\r\n1,0,0,0,0,0,230,23100\r\n");
  WeatherTruthFromStaticData weather;
  const Units::FeetLength cruise(38000);
  weather.Initialize(file.string(), cruise, WeatherTruthFromStaticData::SIMULATION_TIME);
  EXPECT_DOUBLE_EQ(Units::PascalsPressure(weather.GetPressure()).value(), 22800);
  EXPECT_NEAR(Units::KilogramsMeterDensity(weather.GetDensity()).value(), 22800 / (225 * 287.05287), 1e-12);
  const auto initial_tas = weather.MachToTAS(0.74, cruise);
  const auto initial_cas = weather.TAS2CAS(initial_tas, cruise);
  EXPECT_GT(initial_cas, weather.getAtmosphere()->TAS2CAS(initial_tas, cruise));

  weather.Update(mitre::oss::simcore::SimulationTime::Of(Units::SecondsTime(1)), Units::ZERO_LENGTH, cruise);
  EXPECT_DOUBLE_EQ(Units::PascalsPressure(weather.GetPressure()).value(), 23100);
  EXPECT_NEAR(Units::KilogramsMeterDensity(weather.GetDensity()).value(), 23100 / (230 * 287.05287), 1e-12);
}

TEST_F(WeatherTruthTest, RejectsInvalidPressure) {
  for (const auto* pressure : {"", "0", "-1", "nan", "22800Pa"}) {
    SCOPED_TRACE(pressure);
    const auto file = Write("pressure.csv", weather_header + "0,0,0,0,0,0,225," + pressure + "\n");
    WeatherTruthFromStaticData weather;
    EXPECT_THROW(weather.Initialize(file.string(), Units::FeetLength(38000), WeatherTruthFromStaticData::SIMULATION_TIME),
                 std::runtime_error);
  }
}

TEST_F(WeatherTruthTest, ZeroWindTemperatureTracksAltitude) {
  auto weather = WeatherTruthFromStaticData::CreateZeroTruthWind();
  const Units::FeetLength cruise(35000);
  weather.Update({}, Units::ZERO_LENGTH, cruise);
  EXPECT_DOUBLE_EQ(weather.GetTemperature().value(), weather.getAtmosphere()->GetTemperature(cruise).value());

  const Units::FeetLength approach(3000);
  weather.LoadConditionsAt(Units::ZERO_ANGLE, Units::ZERO_ANGLE, approach);
  EXPECT_DOUBLE_EQ(weather.GetTemperature().value(), weather.getAtmosphere()->GetTemperature(approach).value());
}

TEST_F(WeatherTruthTest, ReloadRemovesPreviousDistanceSamples) {
  WeatherTruthFromStaticData weather;
  const auto first = Write("weather-a.csv", weather_header + "0,0,0,0,0,0,250,22800\n1,500,0,0,0,0,255,23000\n"
                                                              "2,1000,0,0,0,0,260,23200\n");
  const auto second = Write("weather-b.csv", weather_header + "0,0,0,0,0,0,270,23500\n1,1000,0,0,0,0,280,24000\n");
  weather.Initialize(first.string(), Units::MetersLength(0), WeatherTruthFromStaticData::DISTANCE_TO_GO);
  weather.Initialize(second.string(), Units::MetersLength(0), WeatherTruthFromStaticData::DISTANCE_TO_GO);
  weather.Update(mitre::oss::simcore::SimulationTime(), Units::MetersLength(400), Units::MetersLength(0));
  EXPECT_DOUBLE_EQ(weather.GetTemperature().value(), 280);
}

TEST_F(WeatherTruthTest, RejectsMissingFile) {
  WeatherTruthFromStaticData weather;
  EXPECT_THROW(weather.Initialize((directory / "missing.csv").string(), Units::MetersLength(0),
                                  WeatherTruthFromStaticData::SIMULATION_TIME),
               std::runtime_error);
}

TEST_F(WeatherTruthTest, RejectsHeaderOnlyAndMalformedData) {
  for (const auto& data : {weather_header, weather_header + "0,0,bad,0,0,0,280,22800\n",
                           weather_header + "0,0,0,0,0,0,nan,22800\n", weather_header + "0,0,0,0,0,0,0,22800\n",
                           weather_header + "0,0,0,0,0,0,280\n", weather_header + "0,0,0,0,0,0,280,22800,\n",
                           weather_header + "0,0,0,0,0,0,280,22800\n\n1,0,0,0,0,0,280,22800\n",
                           std::string("time,dtg,wx,wy,dwx,dwy,temperature\n0,0,0,0,0,0,280\n"),
                           std::string("time,dtg,wx,wy,dwx,dwy,temperature,\n0,0,0,0,0,0,280,22800\n")}) {
    SCOPED_TRACE(data);
    WeatherTruthFromStaticData weather;
    const auto filename = Write("weather.csv", data);
    EXPECT_THROW(
        weather.Initialize(filename.string(), Units::MetersLength(0), WeatherTruthFromStaticData::SIMULATION_TIME),
        std::runtime_error);
  }
}

TEST_F(WeatherTruthTest, HandlesUninitializedAndOutOfRangeSamples) {
  WeatherTruthFromStaticData weather;
  EXPECT_THROW(weather.Update({}, Units::MetersLength(0), Units::MetersLength(0)), std::runtime_error);
  const auto file = Write("weather.csv", weather_header + "10,1000,0,0,0,0,250,22800\n20,0,0,0,0,0,260,23000");
  weather.Initialize(file.string(), Units::MetersLength(0), WeatherTruthFromStaticData::SIMULATION_TIME);
  weather.Update(mitre::oss::simcore::SimulationTime::Of(Units::SecondsTime(0)), Units::MetersLength(0),
                 Units::MetersLength(0));
  EXPECT_DOUBLE_EQ(weather.GetTemperature().value(), 250);
  weather.Update(mitre::oss::simcore::SimulationTime::Of(Units::SecondsTime(100)), Units::MetersLength(0),
                 Units::MetersLength(0));
  EXPECT_DOUBLE_EQ(weather.GetTemperature().value(), 260);
}

}  // namespace mitre::oss::taft::test
