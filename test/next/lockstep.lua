-- Plays with keys by chance and writes the state before each pass to RICK_LOG:
-- "b KEYS STATE USED" at the start of each pass.
-- RICK_SEED chooses the keys.
if STARTED then return end STARTED = true
L = dofile(os.getenv("RICK_LIB"))
math.randomseed(L.env("SEED"))
local out = assert(io.open(os.getenv("RICK_LOG"), "w"))
local size = L.env("SIZE")
local names = { "z", "x", "o", "k", "enter" }
local held, passes, from = 0, 0, nil
local function keys(set) for i, n in ipairs(names) do L.key(n, set[i]) end end
local sets = { {true}, {false,true}, {true,false,true}, {false,true,true}, {false,false,true}, {false,false,false,true},
    {true,false,false,true}, {false,true,false,true}, {false,false,false,false,true}, {false,false,true,false,true}, {false,false,false,true,true},
    {true,false,false,false,true}, {false,true,false,false,true}, {} }
-- main.c calls clock_give just before each pass, with the keys read: the state then is what
-- the pass starts from.
KEEP = {}
KEEP[1] = L.mem:install_read_tap(L.sym.clock_give, L.sym.clock_give, "pass", function()
    -- Before frame 1100 other programs run at this address.
    if L.frame < 1100 or L.cpu.state["PC"].value ~= L.sym.clock_give then return end
    out:write("b ", L.bytes("rules_keys", 0, 1), " ", L.bytes("st", 0, size), " ", L.bytes("done", 0, 46), "\n")
    passes = passes + 1
end)
L.each(function(f)
    if f < 1000 then return end
    if passes == 0 then keys(f % 40 < 10 and { false, false, false, false, true } or {}) return end
    if held == 0 then keys(sets[math.random(#sets)]) held = ({ 4, 8, 16, 30, 60 })[math.random(5)] end
    held = held - 1
end)
