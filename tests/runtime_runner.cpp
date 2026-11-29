#include <argos3/core/simulator/simulator.h>
#include <argos3/core/simulator/space/space.h>
#include <argos3/core/utility/plugins/dynamic_loading.h>
#include <argos3/core/simulator/entity/embodied_entity.h>
#include <argos3/core/simulator/entity/composable_entity.h>
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace argos;
int main(int argc, char** argv) {
  try {
    if(argc != 4) throw std::runtime_error("runner PLUGIN EXPERIMENT MODE");
    // Load only this QUPA plugin: do not scan the global plugin directory.
    for(const char* name : {"entities", "media", "genericrobot", "dynamics2d", "pointmass3d"})
      CDynamicLoading::LoadLibrary(std::string("libargos3plugin_simulator_") + name);
    CDynamicLoading::LoadLibrary(argv[1]);
    auto& sim = CSimulator::GetInstance();
    sim.SetExperimentFileName(argv[2]);
    sim.LoadExperiment(true);
    const std::string mode(argv[3]);
    for(int pass=0; pass<2; ++pass) {
      if(mode == "camera") dynamic_cast<CComposableEntity&>(sim.GetSpace().GetEntity("q0")).GetComponent<CEmbodiedEntity>("body").EnableAnchor("perspective_camera");
      for(int i=0; i<20; ++i) sim.UpdateSpace();
      if(mode == "motion") {
        const auto& p = dynamic_cast<CComposableEntity&>(sim.GetSpace().GetEntity("q0")).GetComponent<CEmbodiedEntity>("body").GetOriginAnchor().Position;
        if(std::abs(p.GetX())>0.01 || p.GetY()<0.15 || p.GetY()>0.22)
          throw std::runtime_error("STRAIGHT_MOTION_INCORRECT");
      }
      if(mode == "camera") {
        auto& robot = dynamic_cast<CComposableEntity&>(sim.GetSpace().GetEntity("q0"));
        const auto& origin = robot.GetComponent<CEmbodiedEntity>("body").GetOriginAnchor();
        const auto& camera = robot.GetComponent<CEmbodiedEntity>("body").GetAnchor("perspective_camera");
        CVector3 expected = camera.OffsetPosition;
        expected.Rotate(origin.Orientation);
        expected += origin.Position;
        if((expected-camera.Position).Length()>1e-5)
          throw std::runtime_error("CAMERA_POSITION_INCORRECT");
        CVector3 actualDirection = CVector3::X, expectedDirection = CVector3::X;
        actualDirection.Rotate(camera.Orientation);
        expectedDirection.Rotate(origin.Orientation * camera.OffsetOrientation);
        if((actualDirection-expectedDirection).Length()>1e-5)
          throw std::runtime_error("CAMERA_ORIENTATION_INCORRECT");
      }
      sim.Reset();
    }
    sim.Destroy();
    std::cout << "RUNTIME_OK\n";
    return 0;
  } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
