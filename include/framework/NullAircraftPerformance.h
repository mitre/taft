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

#ifndef TAFT_INCLUDE_FRAMEWORK_NULLAIRCRAFTPERFORMANCE_H_
#define TAFT_INCLUDE_FRAMEWORK_NULLAIRCRAFTPERFORMANCE_H_

#include <stdexcept>
#include <string>

#include "public/BadaUtils.h"
#include "public/FixedMassAircraftPerformance.h"
#include <scalar/Force.h>
#include <scalar/Length.h>
#include <scalar/Mass.h>
#include <scalar/Speed.h>
#include <scalar/Temperature.h>
#include "utility/BoundedValue.h"

namespace mitre::oss::taft {
class NullAircraftPerformance final
    : public mitre::oss::simcore::FixedMassAircraftPerformance {
 public:
  NullAircraftPerformance() = default;
  ~NullAircraftPerformance() = default;
  void GetDragCoefficients(
      const Units::Speed& calibrated_airspeed,
      const Units::Length& altitude_msl,
      const mitre::oss::simcore::bada_utils::FlapConfiguration&
          current_flap_configuration,
      double& cd0, double& cd2, double& gear,
      mitre::oss::simcore::bada_utils::FlapConfiguration& flap_configuration)
      const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  void GetCurrentDragCoefficients(
      double& cd0, /** [out] parasitic drag coefficient */
      double& cd2, /** [out] induced drag coefficient */
      double& gear /** [out] landing gear drag coefficient */
  ) const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  void GetDragCoefficientsAndIncrementFlapConfiguration(
      const Units::Speed& calibrated_airspeed,
      const Units::Length& altitude_msl, double& cd0, double& cd2, double& gear,
      mitre::oss::simcore::bada_utils::FlapConfiguration& updated_flap_setting)
      override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  void GetConfigurationForIncreasedDrag(
      const Units::Speed& calibrated_airspeed,
      const Units::Length& altitude_msl,
      mitre::oss::simcore::bada_utils::FlapConfiguration& updated_flap_setting)
      override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  Units::NewtonsForce GetMaxThrust(
      const Units::Length& altitude_msl,
      mitre::oss::simcore::bada_utils::FlapConfiguration flap_configuration,
      mitre::oss::simcore::bada_utils::EngineThrustMode engine_thrust_mode,
      Units::AbsCelsiusTemperature temperature_offset) const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  void GetCoefficientsForFlapConfiguration(
      mitre::oss::simcore::bada_utils::FlapConfiguration flap_configuration,
      double& cd0, double& cd2, double& gear) const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  mitre::oss::simcore::bada_utils::FlapConfiguration
  GetFlapConfigurationForState(
      const Units::Speed& calibrated_airspeed,
      const Units::Length& altitude_msl,
      const mitre::oss::simcore::bada_utils::FlapConfiguration&
          current_flap_configuration) const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  Units::Mass GetAircraftMass() const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  double GetAircraftMassPercentile() const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  mitre::oss::simcore::bada_utils::FlapSpeeds GetFlapSpeeds() const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  mitre::oss::simcore::bada_utils::FlapConfiguration
  GetCurrentFlapConfiguration() const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  void UpdateMassFraction(BoundedValue<double, 0, 1> mass_fraction) override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  mitre::oss::simcore::bada_utils::AircraftType GetAircraftTypeInformation()
      const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  mitre::oss::simcore::bada_utils::Mass GetAircraftMassInformation()
      const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  mitre::oss::simcore::bada_utils::FlightEnvelope GetFlightEnvelopeInformation()
      const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  mitre::oss::simcore::bada_utils::Aerodynamics GetAerodynamicsInformation()
      const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  mitre::oss::simcore::bada_utils::EngineThrust GetEngineThrustInformation()
      const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  mitre::oss::simcore::bada_utils::FuelFlow GetFuelFlowInformation()
      const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  mitre::oss::simcore::bada_utils::GroundMovement GetGroundMovementInformation()
      const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  mitre::oss::simcore::bada_utils::Procedure GetProcedureInformation(
      unsigned int index) const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  mitre::oss::simcore::bada_utils::AircraftPerformance
  GetAircraftPerformanceInformation() const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }

  std::string GetAircraftTypeIdentifier() const override {
    throw std::runtime_error(
        "intentionally unimplemented code: please implement BADA v3.7");
  }
};
}  // namespace mitre::oss::taft

#endif  // TAFT_INCLUDE_FRAMEWORK_NULLAIRCRAFTPERFORMANCE_H_
