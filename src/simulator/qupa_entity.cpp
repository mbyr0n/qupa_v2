/**
 * @file <argos3/plugins/robots/qupa/simulator/qupa_entity.cpp>
 *
 * @author Jose Santos
 * Gabriel Madroñero 
 * - <emails >
 */

#include "qupa_entity.h"
#include <cmath>
#include <argos3/plugins/simulator/entities/simple_radio_equipped_entity.h>
#include <argos3/plugins/simulator/media/simple_radio_medium.h>

#include <argos3/core/utility/math/matrix/rotationmatrix3.h>
#include <argos3/core/utility/logging/argos_log.h>
#include <argos3/core/simulator/space/space.h>
#include <argos3/core/simulator/entity/controllable_entity.h>
#include <argos3/core/simulator/entity/embodied_entity.h>
#include <argos3/plugins/simulator/entities/battery_equipped_entity.h>
#include <argos3/plugins/simulator/entities/rab_equipped_entity.h>
#include <argos3/plugins/simulator/entities/gripper_equipped_entity.h>
#include <argos3/plugins/simulator/entities/ground_sensor_equipped_entity.h>
#include <argos3/plugins/simulator/entities/led_equipped_entity.h>
#include <argos3/plugins/simulator/entities/light_sensor_equipped_entity.h>
#include <argos3/plugins/simulator/entities/omnidirectional_camera_equipped_entity.h>
#include <argos3/plugins/simulator/entities/perspective_camera_equipped_entity.h>
#include <argos3/plugins/simulator/entities/proximity_sensor_equipped_entity.h>
#include "qupa_distance_scanner_equipped_entity.h"
#include "qupa_turret_entity.h"
#include <argos3/plugins/simulator/entities/tag_equipped_entity.h>
#include <argos3/plugins/simulator/media/tag_medium.h>
#include <argos3/core/simulator/simulator.h>

namespace argos {

   /****************************************/
   /****************************************/

   static UInt32 GetMarkerIdFromEntityId(const std::string& str_id,
                                         bool& b_has_trailing_digits) {
      size_t unMarkerStart = str_id.size();
      while(unMarkerStart > 0 && str_id[unMarkerStart - 1] >= '0' && str_id[unMarkerStart - 1] <= '9') {
         --unMarkerStart;
      }
      b_has_trailing_digits = (unMarkerStart < str_id.size());
      UInt32 unMarkerId = 0;
      for(size_t i = unMarkerStart; i < str_id.size(); ++i) {
         unMarkerId = unMarkerId * 10 + str_id[i] - '0';
      }
      return unMarkerId;
   }

   static UInt32 GetMarkerIdFromEntityId(const std::string& str_id) {
      bool bHasTrailingDigits = false;
      return GetMarkerIdFromEntityId(str_id, bHasTrailingDigits);
   }

   /****************************************/
   /****************************************/


   static const Real LED_RING_RADIUS            = CQupaEntity::BODY_RADIUS - 0.03f;

   static const Real INTERWHEEL_DISTANCE        = 0.14f;
   static const Real HALF_INTERWHEEL_DISTANCE   = INTERWHEEL_DISTANCE * 0.5f;
   static const Real WHEEL_RADIUS               = 0.029112741f;

   static const Real PROXIMITY_SENSOR_RING_ELEVATION       = 0.03f;
   static const Real PROXIMITY_SENSOR_RING_RADIUS          = CQupaEntity::BODY_RADIUS;
   static const CRadians PROXIMITY_SENSOR_RING_START_ANGLE = CRadians((ARGOS_PI / 12.0f) * 0.5f);
   
   /* Rango de los rayos de proximidad 50cm */
   static const Real PROXIMITY_SENSOR_RING_RANGE           = 0.2f; 

   static const Real LED_RING_ELEVATION         = 0.10f;
   static const Real RAB_ELEVATION              = 0.08f;
   static const Real BEACON_ELEVATION           = 0.15f;

   static const Real GRIPPER_ELEVATION          = LED_RING_ELEVATION;

   static const CRadians LED_ANGLE_SLICE        = CRadians(ARGOS_PI / 6.0);
   static const CRadians HALF_LED_ANGLE_SLICE   = LED_ANGLE_SLICE * 0.5f;

   static const Real OMNIDIRECTIONAL_CAMERA_ELEVATION = 0.22f;
   static const Real TAG_ELEVATION = 0.24f;
   static const Real TAG_SIDE_LENGTH = 0.08f;

   //  ángulos de los 6 sensores de proximidad
   const CRadians CQupaEntity::PROXIMITY_SENSOR_ANGLES[PROXIMITY_SENSOR_COUNT] = {
        CRadians(0.0f),           // Sensor 1: 0° (frontal)
        CRadians(-ARGOS_PI / 4.0f),   // Sensor 2: 45°
        CRadians(ARGOS_PI / 4.0f),   // Sensor 2: 45°
        CRadians(-ARGOS_PI / 2.0f),   // Sensor 3: 90° (lateral derecho)
        CRadians(ARGOS_PI / 2.0f),   // Sensor 3: 90° (lateral derecho)
        CRadians(ARGOS_PI),       // Sensor 5: 180° (trasero)

   };


   CQupaEntity::CQupaEntity() :
      CComposableEntity(nullptr),
      m_pcControllableEntity(nullptr),
      m_pcDistanceScannerEquippedEntity(nullptr),
      m_pcTurretEntity(nullptr),
      m_pcEmbodiedEntity(nullptr),
      m_pcGripperEquippedEntity(nullptr),
      m_pcGroundSensorEquippedEntity(nullptr),
      m_pcLEDEquippedEntity(nullptr),
      m_pcLightSensorEquippedEntity(nullptr),
      m_pcOmnidirectionalCameraEquippedEntity(nullptr),
      m_pcPerspectiveCameraEquippedEntity(nullptr),
      m_pcProximitySensorEquippedEntity(nullptr),
      m_pcRABEquippedEntity(nullptr),
      m_pcTagEquippedEntity(nullptr),
      m_pcWheeledEntity(nullptr),
      m_pcBatteryEquippedEntity(nullptr),
      m_unMarkerId(0) {
   }

   /****************************************/
   /****************************************/

   CQupaEntity::CQupaEntity(const std::string& str_id,
                                  const std::string& str_controller_id,
                                  const CVector3& c_position,
                                  const CQuaternion& c_orientation,
                                  Real f_rab_range,
                                  size_t un_rab_data_size,
                                  const std::string& str_bat_model,
                                  const CRadians& c_omnicam_aperture,
                                  bool b_perspcam_front,
                                  const CRadians& c_perspcam_aperture,
                                  Real f_perspcam_focal_length,
                                  Real f_perspcam_range,
                                  const std::string& str_simple_radio_medium,
                                  Real f_simple_radio_range) :
      CComposableEntity(nullptr, str_id),
      m_pcControllableEntity(nullptr),
      m_pcDistanceScannerEquippedEntity(nullptr),
      m_pcTurretEntity(nullptr),
      m_pcEmbodiedEntity(nullptr),
      m_pcGripperEquippedEntity(nullptr),
      m_pcGroundSensorEquippedEntity(nullptr),
      m_pcLEDEquippedEntity(nullptr),
      m_pcLightSensorEquippedEntity(nullptr),
      m_pcOmnidirectionalCameraEquippedEntity(nullptr),
      m_pcPerspectiveCameraEquippedEntity(nullptr),
      m_pcProximitySensorEquippedEntity(nullptr),
      m_pcRABEquippedEntity(nullptr),
      m_pcTagEquippedEntity(nullptr),
      m_pcWheeledEntity(nullptr),
      m_pcBatteryEquippedEntity(nullptr),
      m_unMarkerId(GetMarkerIdFromEntityId(str_id)) {
      try {
         /*
          * Create and init components
          */
         /*
          * Embodied entity
          * Better to put this first, because many other entities need this one
          */
         m_pcEmbodiedEntity = new CEmbodiedEntity(this, "body_0", c_position, c_orientation);
         AddComponent(*m_pcEmbodiedEntity);
         SAnchor& cTurretAnchor = m_pcEmbodiedEntity->AddAnchor("turret");
         CreateWheels();
         CreateLEDs();
         CreateProximity();
         CreateLight();
         CreateGripper();
         CreateGround();
         CreateDistanceScanner();
         /* RAB equipped entity */
          m_pcRABEquippedEntity =
             new CRABEquippedEntity(this,
                                   "rab_0",
                                   un_rab_data_size,
                                   f_rab_range,
                                   m_pcEmbodiedEntity->GetOriginAnchor(),
                                   *m_pcEmbodiedEntity,
                                   CVector3(0.0f, 0.0f, RAB_ELEVATION));
          AddComponent(*m_pcRABEquippedEntity);
          /* Native ARGoS tag equipped entity is optional in the programmatic constructor. */
          /* Omnidirectional camera equipped entity */
         m_pcOmnidirectionalCameraEquippedEntity =
            new COmnidirectionalCameraEquippedEntity(this,
                                                     "omnidirectional_camera",
                                                     c_omnicam_aperture,
                                                     CVector3(0.0f,
                                                              0.0f,
                                                              OMNIDIRECTIONAL_CAMERA_ELEVATION));
         AddComponent(*m_pcOmnidirectionalCameraEquippedEntity);
         m_pcOmnidirectionalCameraEquippedEntity->Enable();
         /* Perspective camera equipped entity */

         CQuaternion cPerspCamOrient(b_perspcam_front ? CRadians::ZERO : -CRadians::PI_OVER_TWO,
                                     CVector3::Y);
         SAnchor& cPerspCamAnchor = m_pcEmbodiedEntity->AddAnchor("perspective_camera",
                                                                  CVector3(BODY_RADIUS, 0.0, BEACON_ELEVATION),
                                                                  cPerspCamOrient);
         m_pcPerspectiveCameraEquippedEntity =
            new CPerspectiveCameraEquippedEntity(this,
                                                 "perspective_camera_0",
                                                 c_perspcam_aperture,
                                                 f_perspcam_focal_length,
                                                 f_perspcam_range,
                                                 640, 480,
                                                 cPerspCamAnchor);
         AddComponent(*m_pcPerspectiveCameraEquippedEntity);
         /* Turret equipped entity */
         m_pcTurretEntity = new CQupaTurretEntity(this, "turret_0", cTurretAnchor);
         AddComponent(*m_pcTurretEntity);
         /* Battery equipped entity */
         m_pcBatteryEquippedEntity = new CBatteryEquippedEntity(this, "battery_0", str_bat_model);
         AddComponent(*m_pcBatteryEquippedEntity);
         CreateSimpleRadio(str_simple_radio_medium, f_simple_radio_range);
         /* Controllable entity
            It must be the last one, for actuators/sensors to link to composing entities correctly */
         m_pcControllableEntity = new CControllableEntity(this, "controller");
         AddComponent(*m_pcControllableEntity);
         m_pcControllableEntity->SetController(str_controller_id);
         /* Update components */
         UpdateComponents();
      }
      catch(CARGoSException& ex) {
         THROW_ARGOSEXCEPTION_NESTED("Failed to initialize entity \"" << GetId() << "\".", ex);
      }
   }

   /****************************************/
   /****************************************/

   void CQupaEntity::Init(TConfigurationNode& t_tree) {
      try {
         /*
          * Init parent
          */
         CComposableEntity::Init(t_tree);
         if(NodeExists(t_tree, "proximity")) {
            THROW_ARGOSEXCEPTION("QUPA has six fixed proximity sensors; remove the <proximity> override");
         }
         const std::string& strId = GetId();
         bool bHasTrailingDigits = false;
         m_unMarkerId = GetMarkerIdFromEntityId(strId, bHasTrailingDigits);
         bool bMarkerIdAttribute = false;
         try {
            std::string strMarkerId;
            GetNodeAttribute(t_tree, "marker_id", strMarkerId);
            bMarkerIdAttribute = true;
            GetNodeAttribute(t_tree, "marker_id", m_unMarkerId);
         }
         catch(CARGoSException& ex) {
            if(bMarkerIdAttribute) {
               throw;
            }
         }
         if(!bMarkerIdAttribute && !bHasTrailingDigits) {
            LOGERR << "[WARNING] QUPA entity \"" << strId << "\" has no trailing digits; marker_id defaults to 0." << std::endl;
         }
         /*
          * Create and init components
          */
         /*
          * Embodied entity
          * Better to put this first, because many other entities need this one
          */
         m_pcEmbodiedEntity = new CEmbodiedEntity(this);
         AddComponent(*m_pcEmbodiedEntity);
         m_pcEmbodiedEntity->Init(GetNode(t_tree, "body"));
         SAnchor& cTurretAnchor = m_pcEmbodiedEntity->AddAnchor("turret");
         CreateWheels();
         CreateLEDs();
         CreateProximity();
         CreateLight();
         CreateGripper();
         CreateGround();
         CreateDistanceScanner();
         /* RAB equipped entity */
         Real fRange = 3.0f;
         GetNodeAttributeOrDefault(t_tree, "rab_range", fRange, fRange);
         UInt32 unDataSize = 10;
         GetNodeAttributeOrDefault(t_tree, "rab_data_size", unDataSize, unDataSize);
          m_pcRABEquippedEntity =
             new CRABEquippedEntity(this,
                                   "rab_0",
                                   unDataSize,
                                   fRange,
                                   m_pcEmbodiedEntity->GetOriginAnchor(),
                                   *m_pcEmbodiedEntity,
                                   CVector3(0.0f, 0.0f, RAB_ELEVATION));
          AddComponent(*m_pcRABEquippedEntity);
          /* Native ARGoS tag equipped entity. Drones detect this through tag_medium. */
          bool bTagMediumAttribute = false;
          try {
             std::string strTagMedium;
             GetNodeAttribute(t_tree, "tag_medium", strTagMedium);
             bTagMediumAttribute = true;
             CTagMedium& cTagMedium = CSimulator::GetInstance().GetMedium<CTagMedium>(strTagMedium);
             m_pcTagEquippedEntity = new CTagEquippedEntity(this, "tags_0");
             m_pcTagEquippedEntity->AddTag("tag_0",
                                           CVector3(0.0f, 0.0f, TAG_ELEVATION),
                                           CQuaternion(),
                                           m_pcEmbodiedEntity->GetOriginAnchor(),
                                           CRadians::PI_OVER_TWO,
                                           TAG_SIDE_LENGTH,
                                           std::to_string(m_unMarkerId));
             m_pcTagEquippedEntity->SetMedium(cTagMedium);
             m_pcTagEquippedEntity->Enable();
             AddComponent(*m_pcTagEquippedEntity);
          }
          catch(CARGoSException& ex) {
             if(bTagMediumAttribute) {
                throw;
             }
          }
          /* Omnidirectional camera equipped entity */
         CDegrees cAperture(80.0f);
         GetNodeAttributeOrDefault(t_tree, "omnidirectional_camera_aperture", cAperture, cAperture);
         m_pcOmnidirectionalCameraEquippedEntity =
            new COmnidirectionalCameraEquippedEntity(this,
                                                     "omnidirectional_camera",
                                                     ToRadians(cAperture),
                                                     CVector3(0.0f,
                                                              0.0f,
                                                              OMNIDIRECTIONAL_CAMERA_ELEVATION));
         AddComponent(*m_pcOmnidirectionalCameraEquippedEntity);
         /* Perspective camera equipped entity */
         bool bPerspCamFront = true;
         GetNodeAttributeOrDefault(t_tree, "perspective_camera_front", bPerspCamFront, bPerspCamFront);
         Real fPerspCamFocalLength = 0.035;
         GetNodeAttributeOrDefault(t_tree, "perspective_camera_focal_length", fPerspCamFocalLength, fPerspCamFocalLength);
         Real fPerspCamRange = 2.0;
         GetNodeAttributeOrDefault(t_tree, "perspective_camera_range", fPerspCamRange, fPerspCamRange);
         cAperture.SetValue(30.0f);
         GetNodeAttributeOrDefault(t_tree, "perspective_camera_aperture", cAperture, cAperture);
         CQuaternion cPerspCamOrient(bPerspCamFront ? CRadians::ZERO : -CRadians::PI_OVER_TWO,
                                     CVector3::Y);
         SAnchor& cPerspCamAnchor = m_pcEmbodiedEntity->AddAnchor("perspective_camera",
                                                                  CVector3(BODY_RADIUS, 0.0, BEACON_ELEVATION),
                                                                  cPerspCamOrient);
         m_pcPerspectiveCameraEquippedEntity =
            new CPerspectiveCameraEquippedEntity(this,
                                                 "perspective_camera_0",
                                                 ToRadians(cAperture),
                                                 fPerspCamFocalLength,
                                                 fPerspCamRange,
                                                 640, 480,
                                                 cPerspCamAnchor);
         AddComponent(*m_pcPerspectiveCameraEquippedEntity);
         /* Turret equipped entity */
         m_pcTurretEntity = new CQupaTurretEntity(this, "turret_0", cTurretAnchor);
         AddComponent(*m_pcTurretEntity);
         /* Battery equipped entity */
         m_pcBatteryEquippedEntity = new CBatteryEquippedEntity(this, "battery_0");
         if(NodeExists(t_tree, "battery"))
            m_pcBatteryEquippedEntity->Init(GetNode(t_tree, "battery"));
         AddComponent(*m_pcBatteryEquippedEntity);
         std::string radioMedium;
         GetNodeAttributeOrDefault(t_tree, "simple_radio_medium", radioMedium, radioMedium);
         Real radioRange = 3.0f;
         GetNodeAttributeOrDefault(t_tree, "simple_radio_range", radioRange, radioRange);
         CreateSimpleRadio(radioMedium, radioRange);
         /* Controllable entity
            It must be the last one, for actuators/sensors to link to composing entities correctly */
         m_pcControllableEntity = new CControllableEntity(this);
         AddComponent(*m_pcControllableEntity);
         m_pcControllableEntity->Init(GetNode(t_tree, "controller"));
         /* Update components */
         UpdateComponents();
      }
      catch(CARGoSException& ex) {
         THROW_ARGOSEXCEPTION_NESTED("Failed to initialize entity \"" << GetId() << "\".", ex);
      }
   }

   /****************************************/
   /****************************************/

   void CQupaEntity::CreateSimpleRadio(const std::string& medium, Real range) {
      if(!std::isfinite(range) || range <= 0.0f) {
         THROW_ARGOSEXCEPTION("simple_radio_range must be finite and positive (metres)");
      }
      if(medium.empty()) return;
      auto& radioMedium = CSimulator::GetInstance().GetMedium<CSimpleRadioMedium>(medium);
      m_pcSimpleRadioEquippedEntity = new CSimpleRadioEquippedEntity(this, "simple_radios_0");
      AddComponent(*m_pcSimpleRadioEquippedEntity);
      m_pcSimpleRadioEquippedEntity->AddRadio("radio", CVector3(0.0f, 0.0f, RAB_ELEVATION),
         m_pcEmbodiedEntity->GetOriginAnchor(), radioMedium, range);
      m_pcSimpleRadioEquippedEntity->Enable();
   }

   void CQupaEntity::CreateWheels() {
         /* Wheeled entity and wheel positions (left, right) */
         m_pcWheeledEntity = new CWheeledEntity(this, "wheels_0", 2);
         AddComponent(*m_pcWheeledEntity);
         m_pcWheeledEntity->SetWheel(0, CVector3(0.0f,  HALF_INTERWHEEL_DISTANCE, 0.0f), WHEEL_RADIUS);
         m_pcWheeledEntity->SetWheel(1, CVector3(0.0f, -HALF_INTERWHEEL_DISTANCE, 0.0f), WHEEL_RADIUS);
   }

   void CQupaEntity::CreateLEDs() {
         SAnchor& cTurretAnchor = m_pcEmbodiedEntity->GetAnchor("turret");
         /* One ring LED and one beacon, preserving the current simulated layout. */
         m_pcLEDEquippedEntity = new CLEDEquippedEntity(this, "leds_0");
         AddComponent(*m_pcLEDEquippedEntity);
         m_pcLEDEquippedEntity->AddLEDRing(
            CVector3(0.0f, 0.0f, LED_RING_ELEVATION),
            LED_RING_RADIUS,
            HALF_LED_ANGLE_SLICE,
            1,
            cTurretAnchor);
         m_pcLEDEquippedEntity->AddLED(
            CVector3(0.0f, 0.0f, BEACON_ELEVATION),
            cTurretAnchor);
   }

   void CQupaEntity::CreateProximity() {
         /* Proximity sensor equipped entity */
         m_pcProximitySensorEquippedEntity =
            new CProximitySensorEquippedEntity(this, "proximity_0");
         AddComponent(*m_pcProximitySensorEquippedEntity);

         for(size_t i = 0; i < PROXIMITY_SENSOR_COUNT; ++i) {
             m_pcProximitySensorEquippedEntity->AddSensor(
                 CVector3(PROXIMITY_SENSOR_RING_RADIUS * Cos(PROXIMITY_SENSOR_ANGLES[i]),
                          PROXIMITY_SENSOR_RING_RADIUS * Sin(PROXIMITY_SENSOR_ANGLES[i]),
                          PROXIMITY_SENSOR_RING_ELEVATION),

                 CVector3(Cos(PROXIMITY_SENSOR_ANGLES[i]),
                          Sin(PROXIMITY_SENSOR_ANGLES[i]),
                          0.0f),
                 PROXIMITY_SENSOR_RING_RANGE,
                 m_pcEmbodiedEntity->GetOriginAnchor());
         }
         m_pcProximitySensorEquippedEntity->Enable();

   }

   void CQupaEntity::CreateLight() {
         /* Light sensor equipped entity */
         m_pcLightSensorEquippedEntity =
            new CLightSensorEquippedEntity(this, "light_0");
         AddComponent(*m_pcLightSensorEquippedEntity);
         m_pcLightSensorEquippedEntity->AddSensorRing(
            CVector3(0.0f, 0.0f, PROXIMITY_SENSOR_RING_ELEVATION),
            PROXIMITY_SENSOR_RING_RADIUS,
            PROXIMITY_SENSOR_RING_START_ANGLE,
            PROXIMITY_SENSOR_RING_RANGE,
            24, // Aquí podrías querer cambiar también los sensores de luz si solo quieres 6
            m_pcEmbodiedEntity->GetOriginAnchor());
   }

   void CQupaEntity::CreateGripper() {
         /* Gripper equipped entity */
         m_pcGripperEquippedEntity =
            new CGripperEquippedEntity(this,
                                       "gripper_0",
                                       CVector3(BODY_RADIUS, 0.0f, GRIPPER_ELEVATION),
                                       CVector3::X);
         AddComponent(*m_pcGripperEquippedEntity);
   }

   void CQupaEntity::CreateGround() {
         /* Ground sensor equipped entity */
         m_pcGroundSensorEquippedEntity =
            new CGroundSensorEquippedEntity(this, "ground_0");
         AddComponent(*m_pcGroundSensorEquippedEntity);

         // --- Sensores de Escala de Grises (4 en total) - Índices [0] a [3] ---
         m_pcGroundSensorEquippedEntity->AddSensor(CVector2(0.063, 0.0116),
                                                   CGroundSensorEquippedEntity::TYPE_GRAYSCALE,
                                                   m_pcEmbodiedEntity->GetOriginAnchor());
         m_pcGroundSensorEquippedEntity->AddSensor(CVector2(-0.063, 0.0116),
                                                   CGroundSensorEquippedEntity::TYPE_GRAYSCALE,
                                                   m_pcEmbodiedEntity->GetOriginAnchor());
         m_pcGroundSensorEquippedEntity->AddSensor(CVector2(-0.063, -0.0116),
                                                   CGroundSensorEquippedEntity::TYPE_GRAYSCALE,
                                                   m_pcEmbodiedEntity->GetOriginAnchor());
         m_pcGroundSensorEquippedEntity->AddSensor(CVector2(0.063, -0.0116),
                                                   CGroundSensorEquippedEntity::TYPE_GRAYSCALE,
                                                   m_pcEmbodiedEntity->GetOriginAnchor());

         // --- Sensores de Blanco y Negro (8 en total) - Índices [4] a [11] ---
         m_pcGroundSensorEquippedEntity->AddSensor(CVector2(0.08, 0.0),
                                                   CGroundSensorEquippedEntity::TYPE_BLACK_WHITE,
                                                   m_pcEmbodiedEntity->GetOriginAnchor());
         m_pcGroundSensorEquippedEntity->AddSensor(CVector2(0.042, 0.065),
                                                   CGroundSensorEquippedEntity::TYPE_BLACK_WHITE,
                                                   m_pcEmbodiedEntity->GetOriginAnchor());
         m_pcGroundSensorEquippedEntity->AddSensor(CVector2(0.0, 0.08),
                                                   CGroundSensorEquippedEntity::TYPE_BLACK_WHITE,
                                                   m_pcEmbodiedEntity->GetOriginAnchor());
         m_pcGroundSensorEquippedEntity->AddSensor(CVector2(-0.042, 0.065),
                                                   CGroundSensorEquippedEntity::TYPE_BLACK_WHITE,
                                                   m_pcEmbodiedEntity->GetOriginAnchor());
         m_pcGroundSensorEquippedEntity->AddSensor(CVector2(-0.08, 0.0),
                                                   CGroundSensorEquippedEntity::TYPE_BLACK_WHITE,
                                                   m_pcEmbodiedEntity->GetOriginAnchor());
         m_pcGroundSensorEquippedEntity->AddSensor(CVector2(-0.042, -0.065),
                                                   CGroundSensorEquippedEntity::TYPE_BLACK_WHITE,
                                                   m_pcEmbodiedEntity->GetOriginAnchor());
         m_pcGroundSensorEquippedEntity->AddSensor(CVector2(0.0, -0.08),
                                                   CGroundSensorEquippedEntity::TYPE_BLACK_WHITE,
                                                   m_pcEmbodiedEntity->GetOriginAnchor());
         m_pcGroundSensorEquippedEntity->AddSensor(CVector2(0.042, -0.065),
                                                   CGroundSensorEquippedEntity::TYPE_BLACK_WHITE,
                                                   m_pcEmbodiedEntity->GetOriginAnchor());
   }

   void CQupaEntity::CreateDistanceScanner() {
         /* Distance scanner */
         m_pcDistanceScannerEquippedEntity =
            new CQupaDistanceScannerEquippedEntity(this, "distance_scanner_0");
         AddComponent(*m_pcDistanceScannerEquippedEntity);
   }

   void CQupaEntity::Reset() {
      /* Reset all components */
      CComposableEntity::Reset();
      /* Update components */
      UpdateComponents();
   }

   /****************************************/
   /****************************************/

#define UPDATE(COMPONENT) if(COMPONENT->IsEnabled()) COMPONENT->Update();

   void CQupaEntity::UpdateComponents() {
     UPDATE(m_pcDistanceScannerEquippedEntity);
     UPDATE(m_pcTurretEntity);
     UPDATE(m_pcGripperEquippedEntity);
      UPDATE(m_pcRABEquippedEntity);
      if(m_pcSimpleRadioEquippedEntity != nullptr) UPDATE(m_pcSimpleRadioEquippedEntity);
      if(m_pcTagEquippedEntity != nullptr) UPDATE(m_pcTagEquippedEntity);
      UPDATE(m_pcLEDEquippedEntity);
     UPDATE(m_pcBatteryEquippedEntity);

     UPDATE(m_pcProximitySensorEquippedEntity);
     UPDATE(m_pcLightSensorEquippedEntity);
     UPDATE(m_pcGroundSensorEquippedEntity);
     UPDATE(m_pcOmnidirectionalCameraEquippedEntity);
     UPDATE(m_pcPerspectiveCameraEquippedEntity);
   }

   /****************************************/
   /****************************************/


   REGISTER_ENTITY(CQupaEntity,
                   "qupa", "CoRAL ESPOL", "1.0",
                   "The QUPA differential-drive robot.",
                   "Six fixed proximity sensors; wheel encoders and other devices are opt-in\n"
                   "through the controller. Body positions use metres and Z,Y,X angles use degrees.\n"
                   "Optional attributes: rab_range (m), rab_data_size (bytes), marker_id, tag_medium,\n"
                   "omnidirectional_camera_aperture (degrees), perspective_camera_front,\n"
                   "perspective_camera_aperture (degrees), perspective_camera_focal_length (m),\n"
                   "perspective_camera_range (m). See docs/manual_qupa.md for the complete API.\n",
                   "Usable");

   /****************************************/
   /****************************************/

   REGISTER_STANDARD_SPACE_OPERATIONS_ON_COMPOSABLE(CQupaEntity);

   /****************************************/
   /****************************************/

}
