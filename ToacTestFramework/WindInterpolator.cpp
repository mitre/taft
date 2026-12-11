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

#include "framework/WindInterpolator.h"

#include <stdexcept>

#include "public/WindStack.h"
#include <scalar/Angle.h>
#include <scalar/Length.h>
#include <scalar/Pressure.h>
#include <scalar/Speed.h>
#include <scalar/Temperature.h>

namespace mitre::oss::taft {

Units::KelvinTemperature WindInterpolator::InterpolateTemperature(
    const Units::Angle latitude_in, const Units::Angle longitude_in,
    const Units::Length altitude) {
  /** Ignore parameters, return temp from set weather */
  return Units::KelvinTemperature(weather_data_point_.temperature.value());
}

Units::Pressure WindInterpolator::InterpolatePressure(
    const Units::Angle latitude_in, const Units::Angle longitude_in,
    const Units::Length altitude) {
  throw std::logic_error(
      "WindInterpolator::InterpolatePressure is not implemented.");
}

void WindInterpolator::InterpolateWind(Units::Angle latitude_in,
                                       Units::Angle longitude_in,
                                       Units::Length altitude, Units::Speed& u,
                                       Units::Speed& v) {
  /** Ignore parameters, return wind components from set weather */
  u = weather_data_point_.Vwx;
  v = weather_data_point_.Vwy;
}

void WindInterpolator::InterpolateWindScalar(Units::Angle lat_in,
                                             Units::Angle lon_in,
                                             Units::Length altitude,
                                             Units::Speed& east_west,
                                             Units::Speed& north_south) {
  /** Ignore parameters, return wind components from set weather */
  east_west = weather_data_point_.Vwx;
  north_south = weather_data_point_.Vwy;
}

void WindInterpolator::InterpolateWindMatrix(
    Units::Angle lat_in, Units::Angle lon_in, Units::Length alt_in,
    mitre::oss::simcore::WindStack& east_west,
    mitre::oss::simcore::WindStack& north_south) {
  /** Ignore lat/lon, return wind matrix from set weather, centered on alt_in */
  east_west.SetBounds(1, 5);
  north_south.SetBounds(1, 5);
  const Units::FeetLength alt_step(1);
  for (int i = 1; i <= 5; i++) {
    double offset = 3 - i;  // zero at center, descending
    Units::Length altitude = alt_in + offset * alt_step;
    Units::Speed u = weather_data_point_.Vwx +
                     offset * alt_step * -weather_data_point_.dVwx_dh;
    Units::Speed v = weather_data_point_.Vwy +
                     offset * alt_step * -weather_data_point_.dVwy_dh;
    east_west.Insert(i, altitude, u);
    north_south.Insert(i, altitude, v);
  }

  east_west.SortAltitudesAscending();
  north_south.SortAltitudesAscending();
}

void WindInterpolator::UpdateWindDataPoint(
    const WindInterpolator::WeatherDataPoint& data_point) {
  weather_data_point_ = data_point;
}

}  // namespace mitre::oss::taft
