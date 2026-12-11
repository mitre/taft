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

#ifndef TAFT_INCLUDE_FRAMEWORK_WEATHERTRUTHFROMSTATICDATA_H_
#define TAFT_INCLUDE_FRAMEWORK_WEATHERTRUTHFROMSTATICDATA_H_

#include <algorithm>
#include <cctype>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>

#include "public/NullAtmosphere.h"
#include "public/SimulationTime.h"
#include "public/WeatherTruth.h"
#include <scalar/Angle.h>
#include <scalar/Length.h>
#include <scalar/Speed.h>
#include <scalar/Temperature.h>
#include <scalar/Time.h>

#include "framework/WindInterpolator.h"

#ifdef MITRE_BADA3_LIBRARY
#include "bada/BadaAtmosphere37.h"
#define ATMOSPHERE_IMPL aaesim::bada::BadaAtmosphere37
#else
#include "public/USStandardAtmosphere1976.h"
#define ATMOSPHERE_IMPL mitre::oss::simcore::USStandardAtmosphere1976
#endif

namespace mitre::oss::taft {
class WeatherTruthFromStaticData : public mitre::oss::simcore::WeatherTruth {
 public:
  enum DataIndexParameter { SIMULATION_TIME, DISTANCE_TO_GO };
  static DataIndexParameter DataIndexFromString(std::string data_index) {
    std::transform(data_index.cbegin(), data_index.cend(), data_index.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    if (data_index == "time") return DataIndexParameter::SIMULATION_TIME;
    if (data_index == "dtg") return DataIndexParameter::DISTANCE_TO_GO;
    const std::string message = "Invalid DataIndexParameter string: '" +
                                data_index + "'. Must be 'dtg' or 'time'.";
    throw std::runtime_error(message);
  }

  static WeatherTruthFromStaticData CreateZeroTruthWind();
  WeatherTruthFromStaticData();

  Units::KelvinTemperature Initialize(const std::string& env_csv_file,
                                      const Units::Length& altitude,
                                      DataIndexParameter primary_index);

  void Update(const mitre::oss::simcore::SimulationTime& simulation_time,
              const Units::Length& current_distance_to_go,
              const Units::Length& altitude_msl);

  void LoadConditionsAt(const Units::Angle latitude,
                        const Units::Angle longitude,
                        const Units::Length altitude) override;

 private:
  void InitializeWithZeros();
  void LoadEnvFile(const std::string& env_csv_file);
  std::map<Units::Time, WindInterpolator::WeatherDataPoint>
      weather_data_points_by_time_;
  std::map<Units::Length, WindInterpolator::WeatherDataPoint>
      weather_data_points_by_dtg_;
  WindInterpolator::WeatherDataPoint weather_data_point_;
  std::shared_ptr<WindInterpolator> wind_interpolator_;
  DataIndexParameter data_index_;
};

inline void WeatherTruthFromStaticData::InitializeWithZeros() {
  data_index_ = DataIndexParameter::SIMULATION_TIME;
  const auto zero_offset_atmosphere = ATMOSPHERE_IMPL(Units::zero());
  WindInterpolator::WeatherDataPoint data_point;
  data_point.temperature = Units::AbsKelvinTemperature(
      zero_offset_atmosphere.GetTemperature(Units::ZERO_LENGTH).value());
  weather_data_points_by_dtg_[Units::ZERO_LENGTH] = data_point;
  weather_data_points_by_time_[Units::ZERO_TIME] = data_point;
  weather_data_points_by_dtg_[Units::Infinity()] = data_point;
  weather_data_points_by_time_[Units::Infinity()] = data_point;

  Update(mitre::oss::simcore::SimulationTime::Of(Units::ZERO_TIME),
         Units::Infinity(), Units::ZERO_LENGTH);
}

inline WeatherTruthFromStaticData
WeatherTruthFromStaticData::CreateZeroTruthWind() {
  WeatherTruthFromStaticData zero;
  zero.InitializeWithZeros();
  return zero;
}
}  // namespace mitre::oss::taft

#endif  // TAFT_INCLUDE_FRAMEWORK_WEATHERTRUTHFROMSTATICDATA_H_
