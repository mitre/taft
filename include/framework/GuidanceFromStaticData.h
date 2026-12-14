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

#ifndef TAFT_INCLUDE_FRAMEWORK_GUIDANCEFROMSTATICDATA_H_
#define TAFT_INCLUDE_FRAMEWORK_GUIDANCEFROMSTATICDATA_H_

#include <vector>

#include <log4cplus/logger.h>
#include "public/AircraftState.h"
#include "public/AlongPathDistanceCalculator.h"
#include "public/Guidance.h"
#include "public/GuidanceCalculator.h"
#include "public/HorizontalPath.h"
#include "public/PositionCalculator.h"
#include "public/PrecalcWaypoint.h"
#include <scalar/Angle.h>
#include <scalar/Length.h>
#include "utility/BoundedValue.h"

namespace mitre::oss::taft {
class GuidanceFromStaticData final : mitre::oss::simcore::GuidanceCalculator {
 public:
  struct VerticalData {
    VerticalData()
        : m_time_to_go_sec(),
          m_distance_to_go_meters(),
          m_altitude_meters(),
          m_ias_mps(),
          m_vertical_speed_mps(),
          m_ground_speed_mps() {}

    std::vector<double> m_time_to_go_sec;
    std::vector<double> m_distance_to_go_meters;
    std::vector<double> m_altitude_meters;
    std::vector<double> m_ias_mps;
    std::vector<double> m_vertical_speed_mps;
    std::vector<double> m_ground_speed_mps;
  };
  struct PlannedDescentParameters {
    PlannedDescentParameters() : planned_transition_altitude(Units::Infinity()), planned_cruise_mach(0) {}
    Units::Length planned_transition_altitude;
    double planned_cruise_mach;
  };

  GuidanceFromStaticData();

  GuidanceFromStaticData(const std::vector<mitre::oss::simcore::HorizontalPath>& horizontal_path,
                         const VerticalData& vertical_path, const PlannedDescentParameters& planned_descent_parameters);

  mitre::oss::simcore::Guidance Update(const mitre::oss::simcore::AircraftState& state) override;

  const VerticalData& GetVerticalData() const;

  const Units::MetersLength GetEstimatedDistanceAlongPath() const;

  const std::vector<mitre::oss::simcore::HorizontalPath>& GetHorizontalTrajectory() const;

 private:
  static log4cplus::Logger logger_;
  enum TurnDirection { kLeft, kRight };

  TurnDirection GetTurnDirection(const Units::Angle course_change);
  mitre::oss::simcore::Guidance CalculateVerticalGuidance(const mitre::oss::simcore::AircraftState& state,
                                                          const Units::MetersLength& estimated_distance_to_go,
                                                          const Units::UnsignedAngle& estimated_course);
  mitre::oss::simcore::Guidance CalculateHorizontalGuidance(const mitre::oss::simcore::AircraftState& state,
                                                            const Units::MetersLength& estimated_distance_to_go,
                                                            const Units::UnsignedAngle& estimated_course);

  VerticalData vertical_data_;
  std::vector<mitre::oss::simcore::HorizontalPath> horizontal_trajectory_;
  mitre::oss::simcore::AlongPathDistanceCalculator decrementing_distance_calculator_;
  mitre::oss::simcore::PositionCalculator decrementing_position_calculator_;
  Units::Length estimated_distance_to_go_;
  mitre::oss::simcore::Guidance previous_guidance_;
  PlannedDescentParameters planned_descent_parameters_;
};

inline const Units::MetersLength GuidanceFromStaticData::GetEstimatedDistanceAlongPath() const {
  return estimated_distance_to_go_;
}

inline const std::vector<mitre::oss::simcore::HorizontalPath>& GuidanceFromStaticData::GetHorizontalTrajectory() const {
  return horizontal_trajectory_;
}

inline const GuidanceFromStaticData::VerticalData& GuidanceFromStaticData::GetVerticalData() const {
  return vertical_data_;
}

inline GuidanceFromStaticData::TurnDirection GuidanceFromStaticData::GetTurnDirection(
    const Units::Angle course_change) {
  if (course_change > Units::ZERO_ANGLE) {
    return kLeft;
  } else {
    return kRight;
  }
}
}  // namespace mitre::oss::taft

#endif  // TAFT_INCLUDE_FRAMEWORK_GUIDANCEFROMSTATICDATA_H_
