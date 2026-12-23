-- Launch under PCSX-Redux's CLI with OpenBIOS and no saved settings.
local ffi = require 'ffi'
local controller = PCSX.SIO0.slots[1].pads[1]
local button = PCSX.CONSTS.PAD.BUTTON
local frame = 0
local function capture(name)
    local framebuf = PCSX.GPU.takeScreenShot()
    local output = assert(io.open(name .. ".bgr555", "wb"))
    output:write(ffi.string(framebuf.data.data, framebuf.data.size))
    output:close()
    print('Captured', name, frame, framebuf.width, framebuf.height)
end
game_test = PCSX.Events.createEventListener('GPU::Vsync', function()
    frame = frame + 1
    if frame == 1120 then capture("title")
    elseif frame == 1135 then controller.setOverride(button.START)
    elseif frame == 1146 then controller.clearOverride(button.START)
    elseif frame == 1299 then controller.setOverride(button.LEFT)
    elseif frame == 1320 then controller.clearOverride(button.LEFT)
    elseif frame == 1335 then
        capture("street")
        controller.setOverride(button.CROSS)
        controller.setOverride(button.CIRCLE)
    elseif frame == 1411 then controller.setOverride(button.RIGHT)
    elseif frame == 1463 then controller.clearOverride(button.RIGHT)
    elseif frame == 1613 then
        capture("leak")
        PCSX.quit(0)
    end
end)
