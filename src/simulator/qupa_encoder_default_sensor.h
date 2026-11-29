#ifndef QUPA_ENCODER_DEFAULT_SENSOR_H
#define QUPA_ENCODER_DEFAULT_SENSOR_H

#include "../control_interface/ci_qupa_encoder_sensor.h"
#include <argos3/core/simulator/sensor.h>
#include <argos3/plugins/simulator/entities/wheeled_entity.h>

namespace argos {
/** Ideal wheel odometry in metres per control step; not ground-truth displacement. */
class CQupaEncoderDefaultSensor : public CSimulatedSensor, public CCI_QupaEncoderSensor {
public:
   void SetRobot(CComposableEntity& entity) override;
   void Init(TConfigurationNode& tree) override;
   void Update() override;
   void Reset() override;
private:
   CWheeledEntity* m_pcWheels = nullptr;
};
}
#endif
