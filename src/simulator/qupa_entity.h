/**
 * @file <argos3/plugins/robots/qupa/simulator/qupa_entity.h>
 *
 * @author Jose Santos
 * Gabriel Madroñero 
 * - <emails >
 */

#ifndef QUPA_ENTITY_H
#define QUPA_ENTITY_H

namespace argos {
   class CBatteryEquippedEntity;
   class CControllableEntity;
   class CQupaDistanceScannerEquippedEntity;
   class CEmbodiedEntity;
   class CQupaEntity;
   class CQupaTurretEntity;
   class CGripperEquippedEntity;
   class CGroundSensorEquippedEntity;
   class CLEDEquippedEntity;
   class CLightSensorEquippedEntity;
   class COmnidirectionalCameraEquippedEntity;
   class CPerspectiveCameraEquippedEntity;
   class CProximitySensorEquippedEntity;
   class CRABEquippedEntity;
   class CSimpleRadioEquippedEntity;
   class CTagEquippedEntity;
}

#include <argos3/core/simulator/entity/composable_entity.h>
#include <argos3/plugins/simulator/entities/wheeled_entity.h>


namespace argos {

   class CQupaEntity : public CComposableEntity {

   public:

      ENABLE_VTABLE();

   public:

      // Shared physical dimensions, in metres. Models use this description.
      static constexpr Real BODY_RADIUS = 0.07f;
      static constexpr Real BODY_HEIGHT = 0.146899733f;
      static constexpr size_t PROXIMITY_SENSOR_COUNT = 6;
      static const CRadians PROXIMITY_SENSOR_ANGLES[PROXIMITY_SENSOR_COUNT];
      Real GetInterwheelDistance() const {
         return Distance(m_pcWheeledEntity->GetWheelPosition(0), m_pcWheeledEntity->GetWheelPosition(1));
      }

      CQupaEntity();

      CQupaEntity(const std::string& str_id,
                     const std::string& str_controller_id,
                     const CVector3& c_position = CVector3(),
                     const CQuaternion& c_orientation = CQuaternion(),
                     Real f_rab_range = 3.0f,
                     size_t un_rab_data_size = 10,
                     const std::string& str_bat_model = "",
                     const CRadians& c_omnicam_aperture = ToRadians(CDegrees(80.0f)),
                     bool b_perspcam_front = true,
                     const CRadians& c_perspcam_aperture = ToRadians(CDegrees(30.0f)),
                     Real f_perspcam_focal_length = 0.035,
                     Real f_perspcam_range = 2.0,
                     const std::string& str_simple_radio_medium = "",
                     Real f_simple_radio_range = 3.0);

      virtual void Init(TConfigurationNode& t_tree);
      virtual void Reset();
      virtual void UpdateComponents();

      inline CControllableEntity& GetControllableEntity() {
         return *m_pcControllableEntity;
      }

      inline const CControllableEntity& GetControllableEntity() const {
        return *m_pcControllableEntity;
      }

      inline CQupaDistanceScannerEquippedEntity& GetDistanceScannerEquippedEntity() {
         return *m_pcDistanceScannerEquippedEntity;
      }

      inline CQupaTurretEntity& GetTurretEntity() {
         return *m_pcTurretEntity;
      }

      inline CEmbodiedEntity& GetEmbodiedEntity() {
         return *m_pcEmbodiedEntity;
      }

      inline CGripperEquippedEntity& GetGripperEquippedEntity() {
         return *m_pcGripperEquippedEntity;
      }

      inline CGroundSensorEquippedEntity& GetGroundSensorEquippedEntity() {
         return *m_pcGroundSensorEquippedEntity;
      }

      inline CLEDEquippedEntity& GetLEDEquippedEntity() {
         return *m_pcLEDEquippedEntity;
      }

      inline CLightSensorEquippedEntity& GetLightSensorEquippedEntity() {
         return *m_pcLightSensorEquippedEntity;
      }

      inline COmnidirectionalCameraEquippedEntity& GetOmnidirectionalCameraEquippedEntity() {
         return *m_pcOmnidirectionalCameraEquippedEntity;
      }

      inline CPerspectiveCameraEquippedEntity& GetPerspectiveCameraEquippedEntity() {
         return *m_pcPerspectiveCameraEquippedEntity;
      }

      inline CProximitySensorEquippedEntity& GetProximitySensorEquippedEntity() {
         return *m_pcProximitySensorEquippedEntity;
      }

      inline CRABEquippedEntity& GetRABEquippedEntity() {
         return *m_pcRABEquippedEntity;
      }

      inline CWheeledEntity& GetWheeledEntity() {
         return *m_pcWheeledEntity;
      }

      inline CBatteryEquippedEntity& GetBatterySensorEquippedEntity() {
           return *m_pcBatteryEquippedEntity;
      }

      inline UInt32 GetMarkerId() const {
         return m_unMarkerId;
      }

      inline CTagEquippedEntity* GetTagEquippedEntity() {
         return m_pcTagEquippedEntity;
      }

      virtual std::string GetTypeDescription() const {
         return "qupa";
      }

   private:

      void CreateSimpleRadio(const std::string& medium, Real range);
      void CreateWheels();
      void CreateLEDs();
      void CreateProximity();
      void CreateLight();
      void CreateGripper();
      void CreateGround();
      void CreateDistanceScanner();

      CControllableEntity*                   m_pcControllableEntity;
      CQupaDistanceScannerEquippedEntity* m_pcDistanceScannerEquippedEntity;
      CQupaTurretEntity*                  m_pcTurretEntity;
      CEmbodiedEntity*                       m_pcEmbodiedEntity;
      CGripperEquippedEntity*                m_pcGripperEquippedEntity;
      CGroundSensorEquippedEntity*           m_pcGroundSensorEquippedEntity;
      CLEDEquippedEntity*                    m_pcLEDEquippedEntity;
      CLightSensorEquippedEntity*            m_pcLightSensorEquippedEntity;
      COmnidirectionalCameraEquippedEntity*  m_pcOmnidirectionalCameraEquippedEntity;
      CPerspectiveCameraEquippedEntity*      m_pcPerspectiveCameraEquippedEntity;
      CProximitySensorEquippedEntity*        m_pcProximitySensorEquippedEntity;
      CRABEquippedEntity*                    m_pcRABEquippedEntity;
      CTagEquippedEntity*                    m_pcTagEquippedEntity;
      CWheeledEntity*                        m_pcWheeledEntity;
      CBatteryEquippedEntity*                m_pcBatteryEquippedEntity;
      CSimpleRadioEquippedEntity* m_pcSimpleRadioEquippedEntity = nullptr;
      UInt32                                 m_unMarkerId;
   };

}

#endif
