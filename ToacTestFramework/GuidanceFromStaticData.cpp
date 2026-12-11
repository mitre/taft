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

#include "framework/GuidanceFromStaticData.h"

#include <cmath>
#include <stdexcept>
#include <vector>

#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>
#include "public/AircraftSpeed.h"
#include "public/AircraftState.h"
#include "public/CoreUtils.h"
#include "public/Guidance.h"
#include "public/HorizontalPath.h"
#include "public/HorizontalPathTracker.h"
#include <scalar/Angle.h>
#include <scalar/AngularSpeed.h>
#include <scalar/Length.h>
#include <scalar/Speed.h>
#include <scalar/Time.h>
#include "utility/BoundedValue.h"

namespace mitre::oss::taft {

using mitre::oss::simcore::CoreUtils;
using mitre::oss::simcore::HorizontalPath;
using mitre::oss::simcore::TrajectoryIndexProgressionDirection;

namespace {
const std::vector<HorizontalPath>& RequireHorizontalPath(
    const std::vector<HorizontalPath>& path) {
  if (path.size() < 2) {
    throw std::runtime_error(
        "Guidance requires at least two horizontal path points");
  }
  return path;
}
}  // namespace

log4cplus::Logger GuidanceFromStaticData::logger_ =
    log4cplus::Logger::getInstance("GuidanceFromStaticData");

GuidanceFromStaticData::GuidanceFromStaticData()
    : vertical_data_(),
      horizontal_trajectory_(),
      decrementing_distance_calculator_(),
      decrementing_position_calculator_(),
      estimated_distance_to_go_(Units::infinity()) {}

GuidanceFromStaticData::GuidanceFromStaticData(
    const std::vector<HorizontalPath>& horizontal_path,
    const VerticalData& vertical_path,
    const PlannedDescentParameters& planned_descent_parameters)
    : vertical_data_(vertical_path),
      horizontal_trajectory_(RequireHorizontalPath(horizontal_path)),
      decrementing_distance_calculator_(
          horizontal_trajectory_,
          TrajectoryIndexProgressionDirection::DECREMENTING),
      decrementing_position_calculator_(
          horizontal_trajectory_,
          TrajectoryIndexProgressionDirection::DECREMENTING),
      estimated_distance_to_go_(Units::infinity()),
      planned_descent_parameters_(planned_descent_parameters) {
  const auto count = vertical_data_.m_distance_to_go_meters.size();
  if (count < 2 || vertical_data_.m_altitude_meters.size() != count ||
      vertical_data_.m_ias_mps.size() != count ||
      vertical_data_.m_vertical_speed_mps.size() != count ||
      vertical_data_.m_ground_speed_mps.size() != count) {
    throw std::runtime_error(
        "Guidance requires matching vertical profile columns with at least two samples");
  }
}

mitre::oss::simcore::Guidance GuidanceFromStaticData::Update(
    const mitre::oss::simcore::AircraftState& state) {
  if (horizontal_trajectory_.size() < 2 ||
      vertical_data_.m_distance_to_go_meters.size() < 2) {
    throw std::runtime_error("Guidance has not been initialized");
  }
  Units::UnsignedAngle estimated_course;
  Units::Length estimated_distance_to_go;
  decrementing_distance_calculator_.CalculateAlongPathDistanceFromPosition(
      state.GetPositionEnuX(), state.GetPositionEnuY(),
      estimated_distance_to_go, estimated_course);
  if (estimated_distance_to_go >= estimated_distance_to_go_) {
    LOG4CPLUS_WARN(
        logger_,
        "The distance-to-go parameter is not decreasing. This usually indicates a simulation problem. Check "
        "the horizontal data input file for validity...Trying to continue.");
    return previous_guidance_;
  }

  auto vertical_guidance = CalculateVerticalGuidance(
      state, estimated_distance_to_go, estimated_course);
  auto horizontal_guidance = CalculateHorizontalGuidance(
      state, estimated_distance_to_go, estimated_course);
  auto complete_guidance =
      CombineGuidance(horizontal_guidance, vertical_guidance);
  previous_guidance_ = complete_guidance;
  estimated_distance_to_go_ = estimated_distance_to_go;
  return complete_guidance;
}

mitre::oss::simcore::Guidance GuidanceFromStaticData::CalculateVerticalGuidance(
    const mitre::oss::simcore::AircraftState& state,
    const Units::MetersLength& estimated_distance_to_go,
    const Units::UnsignedAngle& estimated_course) {
  mitre::oss::simcore::Guidance vertical_guidance;
  vertical_guidance.m_reference_altitude = state.GetAltitudeMsl();
  vertical_guidance.m_vertical_speed = Units::ZERO_SPEED;
  vertical_guidance.m_ias_command =
      state.GetDynamicsState().v_indicated_airspeed;
  vertical_guidance.m_ground_speed = state.GetGroundSpeed();
  vertical_guidance.m_active_guidance_phase =
      mitre::oss::simcore::GuidanceFlightPhase::CRUISE_DESCENT;

  if (estimated_distance_to_go.value() <=
      std::fabs(vertical_data_.m_distance_to_go_meters.back())) {
    double altitude_target;
    double ias_target;
    double altitude_rate_target;
    double ground_speed_target;
    int current_trajectory_index =
        CoreUtils::FindNearestIndex(estimated_distance_to_go.value(),
                                    vertical_data_.m_distance_to_go_meters);

    if (current_trajectory_index >=
        vertical_data_.m_distance_to_go_meters.size()) {
      current_trajectory_index =
          static_cast<int>(vertical_data_.m_distance_to_go_meters.size() - 1);
    }
    if (estimated_distance_to_go.value() <=
        vertical_data_.m_distance_to_go_meters.front()) {
      current_trajectory_index = 0;
    }
    if (current_trajectory_index == 0) {
      altitude_target =
          vertical_data_.m_altitude_meters[current_trajectory_index];
      ias_target = vertical_data_.m_ias_mps[current_trajectory_index];
      altitude_rate_target =
          vertical_data_.m_vertical_speed_mps[current_trajectory_index];
      ground_speed_target =
          vertical_data_.m_ground_speed_mps[current_trajectory_index];
    } else {
      altitude_target = CoreUtils::LinearlyInterpolate(
          current_trajectory_index, estimated_distance_to_go.value(),
          vertical_data_.m_distance_to_go_meters,
          vertical_data_.m_altitude_meters);
      ias_target = CoreUtils::LinearlyInterpolate(
          current_trajectory_index, estimated_distance_to_go.value(),
          vertical_data_.m_distance_to_go_meters, vertical_data_.m_ias_mps);
      altitude_rate_target = CoreUtils::LinearlyInterpolate(
          current_trajectory_index, estimated_distance_to_go.value(),
          vertical_data_.m_distance_to_go_meters,
          vertical_data_.m_vertical_speed_mps);
      ground_speed_target = CoreUtils::LinearlyInterpolate(
          current_trajectory_index, estimated_distance_to_go.value(),
          vertical_data_.m_distance_to_go_meters,
          vertical_data_.m_ground_speed_mps);
    }

    vertical_guidance.m_reference_altitude =
        Units::MetersLength(altitude_target);
    vertical_guidance.m_vertical_speed =
        Units::MetersPerSecondSpeed(altitude_rate_target);
    vertical_guidance.m_ias_command = Units::MetersPerSecondSpeed(ias_target);
    vertical_guidance.m_ground_speed =
        Units::MetersPerSecondSpeed(ground_speed_target);
    if (state.GetAltitudeMsl() >=
        planned_descent_parameters_.planned_transition_altitude) {
      vertical_guidance.SetSelectedSpeedType(SpeedValueType::MACH_SPEED);
      vertical_guidance.SetMachCommand(BoundedValue<double, 0, 1>(
          planned_descent_parameters_.planned_cruise_mach));
    } else {
      vertical_guidance.SetSelectedSpeedType(
          SpeedValueType::INDICATED_AIR_SPEED);
    }
  }
  return vertical_guidance;
}

mitre::oss::simcore::Guidance
GuidanceFromStaticData::CalculateHorizontalGuidance(
    const mitre::oss::simcore::AircraftState& state,
    const Units::MetersLength& estimated_distance_to_go,
    const Units::UnsignedAngle& estimated_course) {
  mitre::oss::simcore::Guidance horizontal_guidance;
  horizontal_guidance.m_cross_track_error = Units::ZERO_LENGTH;
  horizontal_guidance.m_use_cross_track = false;
  horizontal_guidance.m_reference_bank_angle = Units::ZERO_ANGLE;
  horizontal_guidance.m_enu_track_angle = Units::ZERO_ANGLE;

  Units::UnsignedAngle course_at_position;
  Units::MetersLength estimated_position_on_path_x,
      estimated_position_on_path_y;
  decrementing_position_calculator_.CalculatePositionFromAlongPathDistance(
      estimated_distance_to_go, estimated_position_on_path_x,
      estimated_position_on_path_y, course_at_position);
  auto trajectory_index =
      decrementing_position_calculator_.GetCurrentTrajectoryIndex();
  if (estimated_distance_to_go <= Units::ZERO_LENGTH) {
    trajectory_index = 0;
  } else if (trajectory_index >= horizontal_trajectory_.size() - 1) {
    trajectory_index = horizontal_trajectory_.size() - 2;
  }

  horizontal_guidance.m_enu_track_angle = course_at_position;
  if (horizontal_guidance.m_ground_speed <= Units::zero())
    horizontal_guidance.m_ground_speed = state.GetGroundSpeed();
  if (horizontal_trajectory_[trajectory_index].m_segment_type ==
      HorizontalPath::SegmentType::TURN) {
    Units::Length unsigned_cross_track = Units::sqrt(
        Units::sqr(state.GetPositionEnuX() - estimated_position_on_path_x) +
        Units::sqr(state.GetPositionEnuY() - estimated_position_on_path_y));

    Units::Length center_distance = Units::sqrt(
        Units::sqr(state.GetPositionEnuX() -
                   Units::MetersLength(horizontal_trajectory_[trajectory_index]
                                           .m_turn_info.x_position_meters)) +
        Units::sqr(state.GetPositionEnuY() -
                   Units::MetersLength(horizontal_trajectory_[trajectory_index]
                                           .m_turn_info.y_position_meters)));

    Units::FeetLength distance_to_waypoint =
        estimated_distance_to_go -
        Units::MetersLength(horizontal_trajectory_[trajectory_index]
                                .m_path_length_cumulative_meters);
    Units::SecondsTime time_to_waypoint =
        distance_to_waypoint / horizontal_guidance.m_ground_speed;

    static const Units::DegreesPerSecondAngularSpeed kRollRate(3.0);
    double dimensionless_roll_factor = 1;
    if (trajectory_index > 0 && (horizontal_trajectory_[trajectory_index - 1]
                                     .m_turn_info.radius.value() < 1)) {
      Units::SecondsTime time_to_bank =
          horizontal_trajectory_[trajectory_index].m_turn_info.bankAngle /
          kRollRate;

      if (time_to_waypoint <= time_to_bank) {
        dimensionless_roll_factor = time_to_waypoint / time_to_bank;
      }
    }

    Units::Angle aircraft_course = Units::UnsignedRadiansAngle(
        Units::RadiansAngle(
            horizontal_trajectory_[trajectory_index].m_path_course) +
        Units::PI_RADIANS_ANGLE);
    Units::SignedRadiansAngle course_change =
        Units::ToSigned(estimated_course - aircraft_course);

    TurnDirection turn_direction = GetTurnDirection(course_change);
    // A positive course change denotes a left turn. Inside the turn radius,
    // the aircraft is left of course in a left turn and right of course in a
    // right turn.
    if (turn_direction == kLeft) {
      horizontal_guidance.m_reference_bank_angle =
          dimensionless_roll_factor *
          horizontal_trajectory_[trajectory_index].m_turn_info.bankAngle;

      if (center_distance <
          Units::MetersLength(
              horizontal_trajectory_[trajectory_index].m_turn_info.radius)) {
        horizontal_guidance.m_cross_track_error =
            Units::MetersLength(unsigned_cross_track);
      } else {
        horizontal_guidance.m_cross_track_error =
            Units::MetersLength(-unsigned_cross_track);
      }
    } else {
      horizontal_guidance.m_reference_bank_angle =
          -dimensionless_roll_factor *
          horizontal_trajectory_[trajectory_index].m_turn_info.bankAngle;

      if (center_distance <
          Units::MetersLength(
              horizontal_trajectory_[trajectory_index].m_turn_info.radius)) {
        horizontal_guidance.m_cross_track_error =
            Units::MetersLength(-unsigned_cross_track);
      } else {
        horizontal_guidance.m_cross_track_error =
            Units::MetersLength(unsigned_cross_track);
      }
    }
  } else {
    horizontal_guidance.m_cross_track_error =
        -(state.GetPositionEnuY() -
          Units::MetersLength(
              horizontal_trajectory_[trajectory_index].GetYPositionMeters())) *
            Units::cos(estimated_course) +
        (state.GetPositionEnuX() -
         Units::MetersLength(
             horizontal_trajectory_[trajectory_index].GetXPositionMeters())) *
            Units::sin(estimated_course);
  }

  horizontal_guidance.m_use_cross_track = true;
  return horizontal_guidance;
}

}  // namespace mitre::oss::taft
