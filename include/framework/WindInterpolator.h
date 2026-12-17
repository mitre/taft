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

#ifndef TAFT_INCLUDE_FRAMEWORK_WINDINTERPOLATOR_H_
#define TAFT_INCLUDE_FRAMEWORK_WINDINTERPOLATOR_H_

#include "public/Wind.h"
#include "public/WindStack.h"
#include <scalar/Angle.h>
#include <scalar/Frequency.h>
#include <scalar/Length.h>
#include <scalar/Pressure.h>
#include <scalar/Speed.h>
#include <scalar/Temperature.h>

namespace mitre::oss::taft {
class WindInterpolator final : public mitre::oss::simcore::Wind {
 public:
  struct WeatherDataPoint {
    Units::Speed Vwx, Vwy;
    Units::Frequency dVwx_dh, dVwy_dh;
    Units::AbsKelvinTemperature temperature;
    Units::Pressure pressure;
  };
  WindInterpolator() = default;
  void UpdateWindDataPoint(const WeatherDataPoint& data_point);
  void InterpolateWindScalar(Units::Angle lat_in, Units::Angle lon_in, Units::Length altitude, Units::Speed& east_west,
                             Units::Speed& north_south) override;

  Units::KelvinTemperature InterpolateTemperature(const Units::Angle latitude_in, const Units::Angle longitude_in,
                                                  const Units::Length altitude) override;

  Units::Pressure InterpolatePressure(const Units::Angle latitude_in, const Units::Angle longitude_in,
                                      const Units::Length altitude) override;
  void InterpolateWind(Units::Angle latitude_in, Units::Angle longitude_in, Units::Length altitude, Units::Speed& u,
                       Units::Speed& v) override;

  void InterpolateWindMatrix(Units::Angle lat_in, Units::Angle lon_in, Units::Length alt_in,
                             mitre::oss::simcore::WindStack& east_west,
                             mitre::oss::simcore::WindStack& north_south) override;

 private:
  WeatherDataPoint weather_data_point_;
};
}  // namespace mitre::oss::taft

#endif  // TAFT_INCLUDE_FRAMEWORK_WINDINTERPOLATOR_H_
