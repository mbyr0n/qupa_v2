-- obstacle_avoidance.lua: evasión robusta por vector de repulsión
local FWD      = 6.0      -- velocidad base
local TURN_SPD = 8.0      -- giro fuerte cuando hay obstáculo cercano
local PROX_THR = 0.2      -- umbral sobre la magnitud del vector de repulsión

local has_wheels = robot.wheels and robot.wheels.set_velocity
local has_leds   = robot.leds   and robot.leds.set_all_colors

local function clamp(x,a,b) if x<a then return a elseif x>b then return b else return x end end
local function vector_angle(y, x)
  if math.atan2 then return math.atan2(y, x) end
  return math.atan(y, x)
end

function init()
  if has_leds then robot.leds.set_all_colors(0,128,255) end
end

function step()
  local prox = robot.proximity or robot.qupa_proximity or {}
  local readings = prox.readings or prox

  local rep_x = 0.0
  local rep_y = 0.0
  local rep_length = 0.0
  local rep_angle = 0.0

  -- 1. Agregar todas las lecturas de proximidad en un vector de repulsión
  for i, p in ipairs(readings) do
    local v = p.value or 0
    local a = p.angle or 0

    rep_x = rep_x + v * math.cos(a)
    rep_y = rep_y + v * math.sin(a)
  end

  rep_length = math.sqrt(rep_x * rep_x + rep_y * rep_y)
  if rep_length > 0 then
    rep_angle = vector_angle(rep_y, rep_x)
  end

  -- 2. Lógica de evasión por signo del vector resultante
  local vL, vR = FWD, FWD

  if rep_length > PROX_THR then
    if rep_angle >= 0 then
      vL = FWD + TURN_SPD
      vR = FWD - TURN_SPD
    else
      vL = FWD - TURN_SPD
      vR = FWD + TURN_SPD
    end

    if has_leds then robot.leds.set_all_colors(255,80,0) end -- Naranja: Evitando
  else
    if has_leds then robot.leds.set_all_colors(0,200,80) end -- Verde: Libre
  end

  -- 3. Aplicar motores
  if has_wheels then
    robot.wheels.set_velocity(clamp(vL,-TURN_SPD,TURN_SPD), clamp(vR,-TURN_SPD,TURN_SPD))
  end

  log(string.format("[prox] len=%.3f angle=%.3f vL=%.1f vR=%.1f", rep_length, rep_angle, vL, vR))

end

function reset()
  if has_leds then robot.leds.set_all_colors(0,0,0) end
  if has_wheels then robot.wheels.set_velocity(0,0) end
end

function destroy() end
