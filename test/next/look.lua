-- Snapshots at the frames in RICK_SNAPS_AT, with RICK_KEYS and RICK_POKES. Prints where the
-- program is and some of the state at each.
if STARTED then return end STARTED = true
L = dofile(os.getenv("RICK_LIB"))
local at = {}
for f in os.getenv("RICK_SNAPS_AT"):gmatch("%d+") do at[tonumber(f)] = true end
L.each(function(f)
    L.events(f)
    if at[f] then
        print(string.format("frame %d pc %04x sp %04x submap %02x%02x row %d x %d y %d lives %d ticks %d late %d", f, L.cpu.state["PC"].value,
            L.cpu.state["SP"].value, L.st("submap", 1), L.st("submap"), L.st("row"), L.get("st", L.thing + 1), L.get("st", L.thing + 2), L.st("lives"), L.get("ticks"), L.get("late")))
        L.snap()
    end
end)
