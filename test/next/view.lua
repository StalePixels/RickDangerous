-- Sends Rick to places, "SUBMAP:ROW ..." in RICK_PLACES, by a lost life with another place to
-- start again. Keys by chance make him move and the map scroll. After RICK_PASSES passes at a
-- place, everything that shows goes to RICK_OUT. Each pass's time goes to the output.
if STARTED then return end STARTED = true
L = dofile(os.getenv("RICK_LIB"))
local places = {}
for s, r in os.getenv("RICK_PLACES"):gmatch("(%x+):(%d+)") do places[#places + 1] = { tonumber(s, 16), tonumber(r) } end
local out = assert(io.open(os.getenv("RICK_OUT"), "wb"))
local size, count = L.env("SIZE"), L.env("PASSES")
math.randomseed(1)
local n, pass, t0, dump = 0, -1, nil, false
local m = manager.machine
local names = { "z", "x", "o", "k", "enter" }
local function nr(r)
    local old = L.io:read_u8(0x243B)
    L.io:write_u8(0x243B, r)
    local v = L.io:read_u8(0x253B)
    L.io:write_u8(0x243B, old)
    return v
end
local function go(p)
    L.st_put("submap", p[1] & 255) L.st_put("submap", p[1] >> 8, 1)
    L.st_put("save_row", p[2]) L.st_put("save_x", 110) L.st_put("save_y", 150) L.st_put("save_y", 0, 1)
    L.st_put("save_crawls", 0) L.st_put("dead", 255) L.st_put("lives", 6)
end
local function share(name, count)
    local q, t = m.memory.shares[name], {}
    for i = 0, count - 1 do t[i + 1] = string.char(q:read_u8(i)) end
    return table.concat(t)
end
local function raw(name, count)
    local t = {}
    for i = 0, count - 1 do t[i + 1] = string.char(L.get(name, i)) end
    return table.concat(t)
end
local function at(name, f)
    return L.mem:install_read_tap(L.sym[name], L.sym[name], name, function() if L.frame > 1100 and L.cpu.state["PC"].value == L.sym[name] then f() end end)
end
local state, left
KEEP = {}
KEEP[1] = at("clock_give", function()
    pass = pass + 1
    t0 = m.time:as_double()
    if pass == 0 or (pass > count and not dump and not state) then
        n = n + 1 pass = 0
        if not places[n] then out:close() L.stop() return end
        go(places[n])
        dump = true
    end
    if pass % 12 == 1 then for _, k in ipairs(names) do L.key(k, math.random(4) == 1) end end
end)
KEEP[2] = at("show_send", function()
    local event = L.get("rules_event")
    if t0 and pass > 0 then
        local things = 0
        for i = 0, 11 do if L.get("st", i * L.thing) ~= 0 then things = things + 1 end end
        print(string.format("T %d %d %d %.0f %d", n, pass, things, (m.time:as_double() - t0) * 1e6, event))
    end
    -- What this picture shows. The interrupt takes it, and a frame later all is in its place.
    if t0 and dump and pass >= count and event == 0 then
        state = raw("st", size) .. raw("cells", 1408)
        left, dump = 3, false
    end
    t0 = nil
end)
KEEP[3] = L.mem:install_write_tap(L.sym.ready, L.sym.ready, "taken", function(_, v)
    if v == 0 and state and left == 3 then left = L.env("LAG") end
end)
L.each(function(f)
    if pass < 0 then L.key("enter", f > 1100 and f % 40 < 10) return end
    if not state then return end
    if left == 3 then return end
    left = left - 1
    if left > 0 then return end
    out:write(string.pack("<I2BB", places[n][1], nr(0x12), nr(0x17)), state, L.ram(0x40000 + nr(0x12) * 0x4000, 0xC000),
        share(":sprites:attr_ram", 1024), share(":sprites:pattern_ram", 16384))
    state = nil
end)
