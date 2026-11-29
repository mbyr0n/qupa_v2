function init() end
function reset() end
function destroy() end
function step()
   local e = robot.wheels.encoder
   log(string.format("left=%.5f m, right=%.5f m, axis=%.3f m",
                     e.distance_left, e.distance_right, e.axis_length))
   robot.wheels.set_velocity(5, 5) -- cm/s
end
