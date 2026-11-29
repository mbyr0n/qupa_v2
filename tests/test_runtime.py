"""Behavior tests against one explicitly loaded QUPA build, never the global plugin."""
import os
from pathlib import Path
import subprocess
import pytest

ROOT = Path(__file__).resolve().parents[1]
BUILD = Path(os.environ.get('QUPA_BUILD_DIR', ROOT / 'build'))
RUNNER = BUILD / 'qupa_runtime_runner'
PLUGIN = BUILD / 'libargos3plugin_simulator_qupa.so'


def run_case(tmp_path, script, sensors='', actuators='', extra='', mode='normal', engine='dynamics2d', arena='', robot_attributes=''):
    if not RUNNER.exists():
        pytest.fail('Build with -DBUILD_TESTING=ON and set QUPA_BUILD_DIR')
    lua = tmp_path / 'controller.lua'
    lua.write_text(script)
    config = tmp_path / 'experiment.argos'
    config.write_text(f'''<argos-configuration>
      <framework><system threads="0"/><experiment length="2" ticks_per_second="10" random_seed="1"/></framework>
      <controllers><lua_controller id="test"><actuators>
      <differential_steering implementation="default"/>{actuators}</actuators>
      <sensors><qupa_proximity implementation="default"/>{sensors}</sensors>
      <params script="{lua}"/></lua_controller></controllers>
      <arena size="4,4,2" center="0,0,1"><floor id="floor" source="image" path="{ROOT}/examples/experiments/images/floor.png"/>{arena}<qupa id="q0" perspective_camera_front="false" {robot_attributes}>
      <body position="0,0,0" orientation="90,0,0"/>{extra}<controller config="test"/></qupa></arena>
      <physics_engines><{engine} id="physics"/></physics_engines><media><simple_radio id="wifi" index="grid" grid_size="4,4,2"/><led id="leds" index="grid" grid_size="4,4,2"/><range_and_bearing id="rab" index="grid" grid_size="4,4,2"/></media>
      </argos-configuration>''')
    return subprocess.run([str(RUNNER), str(PLUGIN), str(config), mode], cwd=ROOT,
                          capture_output=True, text=True, timeout=30)


BASIC = '''function init() end
function reset() end
function destroy() end
function step()
 assert(#robot.proximity == 6)
 local angles={0,-math.pi/4,math.pi/4,-math.pi/2,math.pi/2,math.pi}
 for i,p in ipairs(robot.proximity) do
  assert(math.abs(math.cos(p.angle)-math.cos(angles[i]))<1e-6)
  assert(math.abs(math.sin(p.angle)-math.sin(angles[i]))<1e-6)
  assert(p.value>=0 and p.value<=1)
 end
 log('SIX_OK')
end'''


def assert_success(result, marker):
    output = result.stdout + result.stderr
    assert result.returncode == 0, output
    assert 'RUNTIME_OK' in output, output
    assert marker in output, output
    assert 'error' not in output.lower(), output


def test_six_fixed_proximities(tmp_path):
    assert_success(run_case(tmp_path, BASIC), 'SIX_OK')


def test_custom_proximity_is_rejected(tmp_path):
    sensors = '<sensor anchor="origin" offset="0.07,0,0.03" direction="1,0,0" range="0.2"/>' * 7
    result = run_case(tmp_path, BASIC, extra='<proximity id="proximity_0">'+sensors+'</proximity>')
    assert result.returncode == 1, result.stdout + result.stderr
    assert 'QUPA has six fixed proximity sensors' in result.stderr


@pytest.mark.parametrize('engine', ['dynamics2d', 'pointmass3d'])
def test_encoder_distance_and_reset(tmp_path, engine):
    script = '''local step_count=0
function init() step_count=0 end
function reset() step_count=0 end
function destroy() end
function step()
 local e=robot.wheels.encoder
 assert(math.abs(e.axis_length-0.14)<1e-6)
 local left,right=0,0
 if step_count>0 then
  if step_count<=5 then left=0.01;right=0.02
  elseif step_count<=10 then left=-0.01;right=-0.02 end
 end
 assert(math.abs(e.distance_left-left)<1e-6, 'left encoder')
 assert(math.abs(e.distance_right-right)<1e-6, 'right encoder')
 step_count=step_count+1
 if step_count<=5 then robot.wheels.set_velocity(10,20)
 elseif step_count<=10 then robot.wheels.set_velocity(-10,-20)
 else robot.wheels.set_velocity(0,0) end
 log('ENCODER_OK')
end'''
    assert_success(run_case(tmp_path, script, sensors='<qupa_encoder implementation="default"/>', engine=engine), 'ENCODER_OK')


def test_camera_follows_rotated_body(tmp_path):
    # Enable the anchor through a real camera sensor, including its upward orientation.
    result = run_case(tmp_path, BASIC, mode='camera',
                      sensors='<colored_blob_perspective_camera implementation="default" medium="leds"/>')
    assert_success(result, 'SIX_OK')


def test_auxiliary_devices(tmp_path):
    script = '''local n=0
function init() n=0 end
function reset() n=0 end
function destroy() end
function step()
 assert(#robot.motor_ground==4)
 assert(#robot.base_ground==8)
 assert(#robot.light==24)
 local brightness=0
 for _,p in ipairs(robot.light) do brightness=brightness+p.value end
 assert(brightness>0, 'light must respond')
 for _,p in ipairs(robot.motor_ground) do assert(p.value>=0 and p.value<=1) end
 assert(type(robot.turret.rotation)=='number')
 assert(type(robot.distance_scanner.short_range)=='table')
 assert(type(robot.distance_scanner.long_range)=='table')
 if n==0 then
  robot.distance_scanner.enable()
  robot.distance_scanner.set_rpm(10)
  robot.turret.set_speed_control_mode()
  robot.turret.set_rotation_speed(10)
  robot.gripper.lock_positive()
 elseif n==5 then
  assert(math.abs(robot.turret.rotation)>0.01, 'turret must rotate')
  assert(#robot.distance_scanner.short_range>0, 'scanner must sample')
  robot.turret.set_position_control_mode()
  robot.turret.set_rotation(0.2)
  robot.gripper.unlock()
 elseif n==10 then
  robot.distance_scanner.set_angle(0.5)
  robot.turret.set_passive_mode()
 elseif n==15 then robot.distance_scanner.disable() end
 n=n+1
 log('AUX_OK')
end'''
    sensors = '''<qupa_motor_ground implementation="rot_z_only"/>
      <qupa_base_ground implementation="rot_z_only"/><qupa_light implementation="rot_z_only"/>
      <qupa_turret_encoder implementation="default"/><qupa_distance_scanner implementation="rot_z_only"/>'''
    actuators = '''<qupa_turret implementation="default"/><qupa_gripper implementation="default"/>
      <qupa_distance_scanner implementation="default"/>'''
    assert_success(run_case(tmp_path, script, sensors=sensors, actuators=actuators,
                            arena='<light id="lamp" position="1,0,0.2" orientation="0,0,0" color="white" intensity="1" medium="leds"/>'), 'AUX_OK')


@pytest.mark.parametrize('engine', ['dynamics2d', 'pointmass3d'])
def test_straight_motion(tmp_path, engine):
    script = "function init() end function reset() end function destroy() end function step() robot.wheels.set_velocity(10,10) log('MOVE_OK') end"
    assert_success(run_case(tmp_path, script, mode='motion', engine=engine), 'MOVE_OK')


def test_proximity_detects_front_obstacle(tmp_path):
    script = BASIC.replace("log('SIX_OK')", "assert(robot.proximity[1].value>0.5, 'front obstacle') log('SIX_OK')")
    wall = '<box id="wall" size="0.3,0.05,0.1" movable="false"><body position="0,0.15,0" orientation="0,0,0"/></box>'
    assert_success(run_case(tmp_path, script, arena=wall), 'SIX_OK')



def test_radio_and_omnidirectional_blobs(tmp_path):
    script = """local n=0
function init() n=0 robot.colored_blob_omnidirectional_camera.enable() end
function reset() n=0 robot.colored_blob_omnidirectional_camera.enable() end
function destroy() end
function step()
 robot.leds.set_all_colors('red')
 robot.range_and_bearing.set_data(1,42)
 if n>2 then
  assert(#robot.range_and_bearing>0, 'radio reception')
  assert(robot.range_and_bearing[1].data[1]==42, 'radio payload')
  assert(#robot.colored_blob_omnidirectional_camera>0, 'blob detection')
 end
 n=n+1
 log('COMM_OK')
end"""
    peer = '<qupa id="q1"><body position="0.4,0,0" orientation="0,0,0"/><controller config="test"/></qupa>'
    sensors = '<range_and_bearing implementation="medium" medium="rab"/><colored_blob_omnidirectional_camera implementation="rot_z_only" medium="leds"/>'
    actuators = '<range_and_bearing implementation="default"/><leds implementation="default" medium="leds"/>'
    assert_success(run_case(tmp_path, script, sensors=sensors, actuators=actuators, arena=peer), 'COMM_OK')


def test_perspective_camera_sees_overhead_led(tmp_path):
    script = '''local n=0
function init() n=0 robot.colored_blob_perspective_camera.enable() end
function reset() n=0 robot.colored_blob_perspective_camera.enable() end
function destroy() end
function step()
 if n>2 then assert(#robot.colored_blob_perspective_camera>0, 'perspective blob') end
 n=n+1 log('PERSPECTIVE_OK')
end'''
    light = '<light id="overhead" position="0,0.07,0.8" orientation="0,0,0" color="red" intensity="1" medium="leds"/>'
    assert_success(run_case(tmp_path, script, sensors='<colored_blob_perspective_camera implementation="default" medium="leds"/>', arena=light), 'PERSPECTIVE_OK')


def test_battery_discharge(tmp_path):
    script = '''local n=0
function init() n=0 end
function reset() n=0 end
function destroy() end
function step()
 assert(robot.battery.available_charge>=0 and robot.battery.available_charge<=1)
 if n>2 then assert(robot.battery.available_charge<1, 'battery must discharge') end
 n=n+1 log('BATTERY_OK')
end'''
    assert_success(run_case(tmp_path, script, sensors='<battery implementation="default"/>',
                            extra='<battery model="time" factor="0.01"/>'), 'BATTERY_OK')


@pytest.mark.parametrize('distance,expect_reception', [(0.4, True), (1.5, False)])
def test_simple_radio_payload_range_and_reset(tmp_path, distance, expect_reception):
    script = """local n=0
function init() n=0 end
function reset() n=0 end
function destroy() end
function step()
 local radio=robot.simple_radios.radio
 if n==0 then assert(#radio.recv==0, 'reset must clear messages') end
 if n>2 then
  if EXPECT then
   assert(#radio.recv==1, 'one peer, no self reception')
   assert(radio.recv[1].value==42 and radio.recv[1].sender~=robot.id, 'payload')
  else assert(#radio.recv==0, 'outside range') end
 end
 radio.send({sender=robot.id,value=42})
 n=n+1 log('SIMPLE_RADIO_OK')
end""".replace('EXPECT', 'true' if expect_reception else 'false')
    peer = f'<qupa id="q1" simple_radio_medium="wifi" simple_radio_range="1"><body position="{distance},0,0" orientation="0,0,0"/><controller config="test"/></qupa>'
    assert_success(run_case(tmp_path, script, sensors='<simple_radios implementation="default"/>',
                            actuators='<simple_radios implementation="default"/>', arena=peer,
                            robot_attributes='simple_radio_medium="wifi" simple_radio_range="1"'), 'SIMPLE_RADIO_OK')


@pytest.mark.parametrize('attributes,error', [
    ('simple_radio_medium="wifi" simple_radio_range="0"', 'simple_radio_range must be finite and positive'),
    ('simple_radio_medium="missing"', 'missing'),
])
def test_simple_radio_invalid_configuration(tmp_path, attributes, error):
    result = run_case(tmp_path, BASIC, robot_attributes=attributes)
    assert result.returncode == 1
    assert error in result.stderr
