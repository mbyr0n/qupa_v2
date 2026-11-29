/** QUPA ideal wheel odometry.
 * Signed wheel travel in metres during the last control step.
 * Axis length is the distance between wheel centres, in metres.
 * These readings model wheel rotation; they do not measure slip or ground truth.
 */

#ifndef CCI_QUPA_ENCODER_SENSOR_H
#define CCI_QUPA_ENCODER_SENSOR_H

/* To avoid dependency problems when including */
namespace argos {
   class CCI_QupaEncoderSensor;
}

#include <argos3/core/control_interface/ci_sensor.h>

namespace argos {

   class CCI_QupaEncoderSensor : public CCI_Sensor {

   public:

      /** Distance per control step and fixed wheel-centre separation, in metres. */
      struct SReading {
         Real CoveredDistanceLeftWheel;
         Real CoveredDistanceRightWheel;
         Real WheelAxisLength;
         
         SReading() :
            CoveredDistanceLeftWheel(0.0f),
            CoveredDistanceRightWheel(0.0f),
            WheelAxisLength(0.0f) {}
         
         SReading(Real f_covered_distance_left_wheel,
                  Real f_covered_distance_right_wheel,
                  Real f_wheel_axis_length) :
            CoveredDistanceLeftWheel(f_covered_distance_left_wheel),
            CoveredDistanceRightWheel(f_covered_distance_right_wheel),
            WheelAxisLength(f_wheel_axis_length) {
         }

      };

      /**
       * Destructor
       */
      virtual ~CCI_QupaEncoderSensor() {}

      /**
       * @brief Returns the reading of the encoder sensor
       * Returns the reading of the encoder sensor
       */
      const SReading& GetReading() const;

#ifdef ARGOS_WITH_LUA
      virtual void CreateLuaState(lua_State* pt_lua_state);

      virtual void ReadingsToLuaState(lua_State* pt_lua_state);
#endif

   protected:

      SReading m_sReading;
   };

}

#endif
