-- Writes what goes to the AY chips, frame by frame, to RICK_LOG, with the tunes and effects
-- that start: "s WHICH", "t" for each interrupt that counts, and "a CHIP R0 ... R10". With RICK_KEYS.
if STARTED then return end STARTED = true
L = dofile(os.getenv("RICK_LIB"))
local out = assert(io.open(os.getenv("RICK_LOG"), "w"))
local reg, chip, r = 0, 0, { [0] = {}, [1] = {} }
KEEP = {}
KEEP[1] = L.io:install_write_tap(0xFFFD, 0xFFFD, "select", function(_, v)
    if L.frame < 500 then return end
    if v >= 0xFD then chip = 0xFF - v else reg = v end
end)
KEEP[2] = L.io:install_write_tap(0xBFFD, 0xBFFD, "write", function(_, v)
    if L.frame < 500 or not r[chip] then return end
    r[chip][reg] = v
    if reg == 10 then
        local t = {}
        for i = 0, 10 do t[#t + 1] = r[chip][i] or 0 end
        out:write("a ", chip, " ", table.concat(t, " "), "\n")
    end
end)
-- An interrupt that counts starts what was asked for since the last one.
KEEP[3] = L.mem:install_write_tap(L.sym.ticks, L.sym.ticks, "ticks", function()
    if L.frame < 500 then return end
    for i = 0, L.get("asked") - 1 do out:write("s ", L.get("asks", i), "\n") end
    out:write("t\n")
end)
L.each(L.events)
