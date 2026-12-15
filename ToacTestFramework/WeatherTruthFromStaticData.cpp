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

#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>

#include "public/Atmosphere.h"
#include "public/SimulationTime.h"
#include "public/Wind.h"
#include <scalar/Angle.h>
#include <scalar/Frequency.h>
#include <scalar/Length.h>
#include <scalar/Speed.h>
#include <scalar/Temperature.h>
#include <scalar/Time.h>

#include "framework/NumericCsv.h"
#include "framework/WindInterpolator.h"

namespace mitre::oss::taft {

WeatherTruthFromStaticData::WeatherTruthFromStaticData()
    : weather_data_points_by_time_(),
      weather_data_points_by_dtg_(),
      weather_data_point_(),
      wind_interpolator_(std::make_shared<WindInterpolator>()),
      data_index_(DataIndexParameter::SIMULATION_TIME) {
  m_wind = std::static_pointer_cast<mitre::oss::simcore::Wind>(wind_interpolator_);
  SetAtmosphere(std::make_shared<ATMOSPHERE_IMPL>());
}

void WeatherTruthFromStaticData::Update(const mitre::oss::simcore::SimulationTime& simulation_time,
                                        const Units::Length& current_distance_to_go,
                                        const Units::Length& altitude_msl) {
  if (weather_data_points_by_time_.empty() || weather_data_points_by_dtg_.empty()) {
    throw std::runtime_error("Weather data has not been initialized");
  }
  if (data_index_ == DataIndexParameter::SIMULATION_TIME) {
    auto it = weather_data_points_by_time_.lower_bound(simulation_time.GetCurrentSimulationTime());
    Units::Time sample_time;
    if (it == weather_data_points_by_time_.end()) {
      auto rit = weather_data_points_by_time_.rbegin();
      sample_time = rit->first;
    } else {
      sample_time = it->first;
    }
    weather_data_point_ = weather_data_points_by_time_[sample_time];
  } else {
    auto it = weather_data_points_by_dtg_.lower_bound(current_distance_to_go);
    Units::Length sample_distance_to_go;
    if (it == weather_data_points_by_dtg_.end()) {
      auto rit = weather_data_points_by_dtg_.rbegin();
      sample_distance_to_go = rit->first;
    } else {
      sample_distance_to_go = it->first;
    }
    weather_data_point_ = weather_data_points_by_dtg_[sample_distance_to_go];
  }
  wind_interpolator_->UpdateWindDataPoint(weather_data_point_);
  LoadConditionsAt(Units::ZERO_ANGLE, Units::ZERO_ANGLE, altitude_msl);
}

Units::KelvinTemperature WeatherTruthFromStaticData::Initialize(const std::string& env_csv_file,
                                                                const Units::Length& altitude,
                                                                DataIndexParameter primary_index) {
  data_index_ = primary_index;
  LoadEnvFile(env_csv_file);
  // use the selected CSV temperature for conversions
  m_temperature_available = true;
  Update(mitre::oss::simcore::SimulationTime::Of(Units::ZERO_TIME), Units::Infinity(), altitude);

  const ATMOSPHERE_IMPL basic_atm;
  Units::Temperature offset_difference = GetTemperature() - basic_atm.GetTemperature(altitude);
  Units::Temperature offset = basic_atm.GetTemperatureOffset() + offset_difference;
  std::shared_ptr<mitre::oss::simcore::Atmosphere> atmosphere_with_offset = std::make_shared<ATMOSPHERE_IMPL>(offset);
  SetAtmosphere(atmosphere_with_offset);

  Update(mitre::oss::simcore::SimulationTime::Of(Units::ZERO_TIME), Units::Infinity(), altitude);
  return offset;
}

void WeatherTruthFromStaticData::LoadEnvFile(const std::string& env_csv_file) {
  weather_data_points_by_time_.clear();
  weather_data_points_by_dtg_.clear();
  for (const auto& row : loader::ReadNumericCsv(env_csv_file, 7, 1)) {
    if (row[6] <= 0) {
      throw std::runtime_error(env_csv_file + ": Kelvin temperature must be positive");
    }
    WindInterpolator::WeatherDataPoint point;
    point.Vwx = Units::MetersPerSecondSpeed(row[2]);
    point.Vwy = Units::MetersPerSecondSpeed(row[3]);
    point.dVwx_dh = Units::HertzFrequency(row[4]);
    point.dVwy_dh = Units::HertzFrequency(row[5]);
    point.temperature = Units::AbsKelvinTemperature(row[6]);
    weather_data_points_by_time_[Units::SecondsTime(row[0])] = point;
    weather_data_points_by_dtg_[Units::MetersLength(row[1])] = point;
  }
}

void WeatherTruthFromStaticData::LoadConditionsAt(const Units::Angle latitude, const Units::Angle longitude,
                                                  const Units::Length altitude) {
  m_temperature = m_temperature_available ? Units::KelvinTemperature(weather_data_point_.temperature.value())
                                          : getAtmosphere()->GetTemperature(altitude);
  getAtmosphere()->AirDensity(altitude, m_density, m_pressure);

  const double kMetersPerThousandFeet(Units::MetersLength(Units::FeetLength(1000)).value());

  // set the WindStack bounds based on altitude
  int middle_thousand = round(altitude / Units::FeetLength(1000));
  middle_thousand = std::max(middle_thousand, 2);

  east_west().SetBounds(middle_thousand - 1, middle_thousand + 3);
  north_south().SetBounds(middle_thousand - 1, middle_thousand + 3);

  for (int i = east_west().GetMinRow(); i <= east_west().GetMaxRow(); i++) {
    double alt_meters = (i - 1) * kMetersPerThousandFeet;
    // Using the same wind vector for every altitude
    east_west().Insert(i, Units::MetersLength(alt_meters), weather_data_point_.Vwx);
    north_south().Insert(i, Units::MetersLength(alt_meters), weather_data_point_.Vwy);
  }
}

}  // namespace mitre::oss::taft
