-- Saves the title, the story, the game and its end to RICK_OUT: Layer 2 with its first line,
-- the tilemap, and the state.
if STARTED then return end STARTED = true
L = dofile(os.getenv("RICK_LIB"))
local function nr(r)
    local old = L.io:read_u8(0x243B)
    L.io:write_u8(0x243B, r)
    local v = L.io:read_u8(0x253B)
    L.io:write_u8(0x243B, old)
    return v
end
local at = { [1200] = "title", [1500] = "story", [1640] = "play", [1720] = "over" }
L.each(function(f)
    L.key("enter", (f > 1300 and f < 1310) or (f > 1550 and f < 1560))
    L.key("q", f > 1660 and f < 1670)
    if not at[f] then return end
    local s, t = manager.machine.memory.shares[":bram_bank5"], {}
    for i = 0, 2559 do t[i + 1] = string.char(s:read_u8(0x2000 + i)) end
    local o = assert(io.open(os.getenv("RICK_OUT") .. "/" .. at[f], "wb"))
    o:write(string.char(nr(0x17)), table.concat(t), L.ram(0x40000 + nr(0x12) * 0x4000, 0xC000))
    o:close()
end)
