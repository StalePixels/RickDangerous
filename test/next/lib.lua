-- What the tests on the Next share. A test starts with
--   if STARTED then return end STARTED = true   L = dofile(os.getenv("RICK_LIB"))
local L = { frame = 0 }
local m = manager.machine
L.cpu = m.devices[":maincpu"]
L.mem = L.cpu.spaces["program"]
L.io = L.cpu.spaces["io"]
L.sym = {}
for line in io.lines(os.getenv("RICK_MAP")) do
    local n, a = line:match("^_([%w_]+)%s+= %$(%x+) ; addr")
    if n then L.sym[n] = tonumber(a, 16) & 0xFFFF end
    -- The static ones of machine.c.
    n, a = line:match("^machine_c__([%w_]+)%s+= %$(%x+) ; addr")
    if n then L.sym[n] = tonumber(a, 16) & 0xFFFF end
end
function L.env(n) return tonumber(os.getenv("RICK_" .. n) or "0") end
-- A variable in main memory.
function L.get(n, o) return L.mem:read_u8(L.sym[n] + (o or 0)) end
function L.put(n, o, v) L.mem:write_u8(L.sym[n] + o, v) end
L.at = {}
for n, o in os.getenv("RICK_OFFSETS"):gmatch("([%w_]+)=(%d+)") do L.at[n] = tonumber(o) end
L.thing = L.env("THING")
-- A byte of the state of the game, and of a thing.
function L.st(n, o) return L.get("st", L.at[n] + (o or 0)) end
function L.st_put(n, v, o) L.put("st", L.at[n] + (o or 0), v) end
function L.bytes(n, o, count)
    local t = {}
    for i = 0, count - 1 do t[#t + 1] = string.format("%02x", L.get(n, o + i)) end
    return table.concat(t)
end
local field = {}
for _, p in pairs(m.ioport.ports) do
    for n, f in pairs(p.fields) do
        local k = n:lower():match("^(%w+)")
        if k and p.tag:match("LINE") and not field[k] then field[k] = f end
    end
end
function L.key(k, down) if field[k] then field[k]:set_value(down and 1 or 0) else print("no key " .. k) end end
-- Calls f in every frame, and keeps the notifier alive.
function L.each(f)
    NOTE = emu.add_machine_frame_notifier(function() L.frame = L.frame + 1 f(L.frame) end)
end
-- RICK_KEYS "FRAME:KEY:FRAMES ..." presses keys, RICK_POKES "FRAME:NAME+OFFSET=VALUE ..."
-- writes a field of the state or a variable. All numbers are decimal.
function L.events(f)
    if not L.keys then
        L.keys, L.pokes = {}, {}
        for f, k, n in (os.getenv("RICK_KEYS") or ""):gmatch("(%d+):(%w+):(%d+)") do L.keys[#L.keys + 1] = { tonumber(f), k, tonumber(n) } end
        for f, n, o, v in (os.getenv("RICK_POKES") or ""):gmatch("(%d+):([%w_]+)%+(%d+)=(%d+)") do
            L.pokes[#L.pokes + 1] = { tonumber(f), n, tonumber(o), tonumber(v) }
        end
    end
    for _, k in ipairs(L.keys) do
        if f == k[1] then L.key(k[2], true) elseif f == k[1] + k[3] then L.key(k[2], false) end
    end
    for _, p in ipairs(L.pokes) do
        if f == p[1] then if L.at[p[2]] then L.st_put(p[2], p[4], p[3]) else L.put(p[2], p[3], p[4]) end end
    end
end
-- Bytes of the machine's RAM. Page p starts at 0x40000 + p * 0x2000.
local ram = emu.item(m.devices[":ram"].items["0/m_pointer"])
function L.ram(at, n) return ram:read_block(at, n) end
function L.snap() m.video:snapshot() end
function L.stop() m:exit() end
return L
