-- Native ARGoS simple radio: broadcast a Lua table to nearby robots.
local sequence = 0
function init() sequence = 0 end
function reset() sequence = 0 end
function destroy() end
function step()
   for _, message in ipairs(robot.simple_radios.radio.recv) do
      log(string.format("RADIO_RX robot=%s sender=%s sequence=%d",
                        robot.id, message.sender, message.sequence))
   end
   sequence = sequence + 1
   robot.simple_radios.radio.send({sender=robot.id, sequence=sequence, text="hola"})
end
