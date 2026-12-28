-- Runs the original in a 128K Spectrum and logs each pass: "pass FRAMES ROW EVENT X Y", and
-- each write to the AY: "ay FRAME REGISTER VALUE". time.sh starts it.
if STARTED then return end
STARTED = true
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, io_ = cpu.spaces["program"], cpu.spaces["io"]
local out = assert(io.open(os.getenv("RICK_LOG"), "w"))
local f = assert(io.open(os.getenv("RICK_DSK"), "rb"))
local d = f:read("a") f:close()
local field = {}
for _, p in pairs(m.ioport.ports) do
    for n, q in pairs(p.fields) do field[n:lower():match("^(%w+)") or ""] = q end
end
local frame, at, reg = 0, nil, 0
KEEP = {}
KEEP[1] = emu.add_machine_frame_notifier(function()
    frame = frame + 1
    if frame == 100 then
        io_:write_u8(0x7FFD, 0x10)
        for i = 0, 41471 do
            mem:write_u8(0x5E00 + i, d:byte(0x200 + 0x1300 * (20 + i // 4608) + i % 4608 + 1))
        end
        cpu.state["IFF1"].value = 0 cpu.state["IFF2"].value = 0
        cpu.state["SP"].value = 0x5E00
        cpu.state["PC"].value = 0xAB4D
    end
    local e = field.enter
    if frame > 250 and frame < 900 and e then e:set_value(frame % 40 < 10 and 1 or 0) end
    -- In the game: to the right, with a jump now and then.
    local r, u = field.p, field.o
    if frame > 1000 then
        if field.x then field.x:set_value(frame % 200 < 150 and 1 or 0) end
        if u then u:set_value(frame % 97 < 10 and 1 or 0) end
    end
end)
KEEP[2] = mem:install_read_tap(0xE40F, 0xE40F, "pass", function(a, v)
    if frame < 110 or cpu.state["PC"].value ~= 0xE40F then return end
    if at then out:write(string.format("pass %d %d %d %d\n", frame - at, mem:read_u8(0xADB7), mem:read_u8(0xEAAD), mem:read_u8(0xEAAE))) end
    at = frame
end)
KEEP[3] = io_:install_write_tap(0xBFFD, 0xBFFD, "ay", function(a, v)
    if frame > 110 then out:write(string.format("ay %d %d %d\n", frame, reg, v)) end
end)
KEEP[4] = io_:install_write_tap(0xFFFD, 0xFFFD, "reg", function(a, v) reg = v end)
