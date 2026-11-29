#include "qupa_encoder_default_sensor.h"
#include "qupa_entity.h"
#include <argos3/core/simulator/physics_engine/physics_engine.h>

namespace argos {
void CQupaEncoderDefaultSensor::SetRobot(CComposableEntity& entity) {
   auto& robot = dynamic_cast<CQupaEntity&>(entity);
   m_pcWheels = &robot.GetWheeledEntity();
   m_pcWheels->Enable();
   m_sReading.WheelAxisLength = robot.GetInterwheelDistance();
}
void CQupaEncoderDefaultSensor::Init(TConfigurationNode& tree) {
   CCI_QupaEncoderSensor::Init(tree);
   Enable();
}
void CQupaEncoderDefaultSensor::Update() {
   if(IsDisabled()) return;
   const Real dt = CPhysicsEngine::GetSimulationClockTick();
   m_sReading.CoveredDistanceLeftWheel = m_pcWheels->GetWheelVelocity(0) * dt;
   m_sReading.CoveredDistanceRightWheel = m_pcWheels->GetWheelVelocity(1) * dt;
}
void CQupaEncoderDefaultSensor::Reset() {
   m_sReading.CoveredDistanceLeftWheel = 0.0f;
   m_sReading.CoveredDistanceRightWheel = 0.0f;
}
REGISTER_SENSOR(CQupaEncoderDefaultSensor, "qupa_encoder", "default",
                "CoRAL ESPOL", "1.0", "QUPA wheel encoders.",
                "Ideal signed wheel travel in metres per control step.\n"
                "Lua: robot.wheels.encoder.distance_left/right and axis_length (metres).\n"
                "XML: <qupa_encoder implementation=\"default\" />\n", "Usable");
}
