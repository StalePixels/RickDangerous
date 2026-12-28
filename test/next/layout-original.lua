-- Saves four screens of the original in a 128K Spectrum to RICK_OUT, for layout.py.
if STARTED then return end STARTED = true
local m = manager.machine local cpu = m.devices[":maincpu"] local mem, io_ = cpu.spaces["program"], cpu.spaces["io"]
local f = io.open(os.getenv("RICK_DSK"),"rb") local d=f:read("a") f:close()
local field={} for _,p in pairs(m.ioport.ports) do for n,q in pairs(p.fields) do local k=n:lower():match("^(%w+)") if k and p.tag:match("LINE") then field[k]=field[k] or q end end end
local fr=0
local function dump(n) local o=io.open(os.getenv("RICK_OUT").."/"..n..".scr","wb") for i=0,6911 do o:write(string.char(mem:read_u8(0x4000+i))) end o:close() end
K=emu.add_machine_frame_notifier(function() fr=fr+1
 if fr==100 then io_:write_u8(0x7FFD,0x10) for i=0,41471 do mem:write_u8(0x5E00+i,d:byte(0x200+0x1300*(20+i//4608)+i%4608+1)) end cpu.state["IFF1"].value=0 cpu.state["IFF2"].value=0 cpu.state["SP"].value=0x5E00 cpu.state["PC"].value=0xAB4D end
 field.enter:set_value(((fr>300 and fr<310) or (fr>500 and fr<510)) and 1 or 0)
 field.q:set_value((fr>640 and fr<650) and 1 or 0)
 if fr==280 then dump("title") elseif fr==480 then dump("story") elseif fr==630 then dump("play") elseif fr==700 then dump("over") m:exit() end end)
