-- Runs one day of the original in a 48K Spectrum in MAME, from the bytes of the
-- tape, and writes its state each time it reaches one of some addresses.
--   DECATHLON_TAP    the tape          DECATHLON_LOG    the file to write
--   DECATHLON_DAY    1 or 2            DECATHLON_PC     where to start, hexadecimal, 5b00
--   DECATHLON_KEYS   "FRAME:KEYS ...": what is down from this frame on, of N, M, S
--                    (SYMBOL SHIFT), E (ENTER) and 1 to 5, or - for nothing
--   DECATHLON_RUN    "FROM-TO/PERIOD ...": N and M in turn, PERIOD frames each
--   DECATHLON_POKES  "FRAME:ADDRESS=VALUE ...", FRAME is decimal
--   DECATHLON_SNAPS  frames to save a picture at, with commas
--   DECATHLON_WATCH  addresses with commas: a line of the log when the code gets there
--   DECATHLON_STATE  "ADDRESS-ADDRESS ...": what a line has
--   DECATHLON_ZERO   an address: the frame is 1000000 when the code gets there first
--   DECATHLON_FRAMES the end
-- A line has the frame, the time, the address, IX, BC, DE, AF and the state.
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local function env(n, d) return os.getenv("DECATHLON_" .. n) or d end
local out = assert(io.open(env("LOG"), "w"))
local f = assert(io.open(env("TAP"), "rb")); local tape = f:read("a"); f:close()
local first = env("DAY", "1") == "1" and 265 or 49083
local keys, pokes, snaps, runs, state = {}, {}, {}, {}, {}
for p, k in env("KEYS", ""):gmatch("(%d+):(%S+)") do keys[tonumber(p)] = k end
for p, a, v in env("POKES", ""):gmatch("(%d+):(%x+)=(%x+)") do
    p = tonumber(p); pokes[p] = pokes[p] or {}; table.insert(pokes[p], { tonumber(a, 16), tonumber(v, 16) })
end
for n in env("SNAPS", ""):gmatch("%d+") do snaps[tonumber(n)] = true end
for a, b, p in env("RUN", ""):gmatch("(%d+)-(%d+)/(%d+)") do runs[#runs + 1] = { tonumber(a), tonumber(b), tonumber(p) } end
for a, b in env("STATE", ""):gmatch("(%x+)-(%x+)") do state[#state + 1] = { tonumber(a, 16), tonumber(b, 16) } end
local LAST = tonumber(env("FRAMES", "500"))
local BITS = { N = { 0x7f, 8 }, M = { 0x7f, 4 }, S = { 0x7f, 2 }, E = { 0xbf, 1 },
    ["1"] = { 0xf7, 1 }, ["2"] = { 0xf7, 2 }, ["3"] = { 0xf7, 4 }, ["4"] = { 0xf7, 8 }, ["5"] = { 0xf7, 16 } }
local down, frame, begun, stopped = "-", -100, 0, false
local function start()
    for i = 0, 48615 do mem:write_u8(0x4000 + i, tape:byte(first + 1 + i)) end
    cpu.state["SP"].value = 0xFFD2
    cpu.state["IY"].value = 0x5C3A
    cpu.state["IM"].value = 1; cpu.state["IFF1"].value = 1; cpu.state["IFF2"].value = 1
    cpu.state["PC"].value = tonumber(env("PC", "5b00"), 16)
    begun = cpu.state["PC"].value
    if begun ~= 0x5b00 then             -- what the start of the original does first
        for a = 0xFDE8, 0xFF78 do mem:write_u8(a, 0xB2) end
        cpu.state["SP"].value = first == 265 and 0xFFFD or 0xFB76
        mem:write_u16(0x7843, 0xAAF7); mem:write_u16(0x75EA, 0x7627); mem:write_u16(0x72E9, 0x7627)
        if first == 265 then mem:write_u8(0x86D5, 0xC3); mem:write_u16(0x86D6, 0xB2C8) else mem:write_u16(0x86D6, 0x9C77) end
    end
    K = ports:install_read_tap(0x00fe, 0xfffe, "keys", function(a, v)
        local up = ~(a >> 8) & 0xff
        v = v | 0x1f
        for c in down:gmatch("%w") do
            local b = BITS[c]
            if b and up & (~b[1] & 0xff) ~= 0 then v = v & ~b[2] end
        end
        return v
    end)
    T = {}
    local zero = tonumber(env("ZERO", "0"), 16)
    if zero > 0 then
        local seen = false
        Z = cpu.spaces["opcodes"]:install_read_tap(zero, zero, "zero", function()
            if not seen then seen = true; frame = 1000000 end
        end)
    end
    for a in env("WATCH", ""):gmatch("%x+") do
        a = tonumber(a, 16)
        T[#T + 1] = cpu.spaces["opcodes"]:install_read_tap(a, a, "watch" .. a, function()
            local pc = cpu.state["PC"].value
            if stopped or pc ~= a and pc ~= a + 1 then return end
            local t = {}
            for _, r in ipairs(state) do
                local s = {}
                for i = r[1], r[2] do s[#s + 1] = string.format("%02x", mem:read_u8(i)) end
                t[#t + 1] = table.concat(s)
            end
            out:write(string.format("%d %.7f %04x %04x %04x %04x %04x %s\n", frame, m.time:as_double(), a,
                cpu.state["IX"].value, cpu.state["BC"].value, cpu.state["DE"].value, cpu.state["AF"].value, table.concat(t, " ")))
        end)
    end
end
F = emu.add_machine_frame_notifier(function()
    frame = frame + 1
    if stopped then return end
    if frame == 0 then start() end
    if frame < 0 then return end
    if keys[frame] then down = keys[frame] end
    for _, r in ipairs(runs) do
        if frame >= r[1] and frame < r[2] then down = (frame - r[1]) // r[3] % 2 == 0 and "N" or "M" end
        if frame == r[2] then down = keys[frame] or "-" end
    end
    for _, p in ipairs(pokes[frame] or {}) do mem:write_u8(p[1], p[2]) end
    if snaps[frame] then m.video:snapshot() end
    if frame > LAST then stopped = true; out:close(); m:exit() end
end)
-- DECATHLON_SPEAKER: a file for the time of each change of the speaker, in seconds
if env("SPEAKER") then
    local f, on = assert(io.open(env("SPEAKER"), "w")), 0
    SP = ports:install_write_tap(0x00fe, 0xfffe, "speaker", function(a, v)
        if begun ~= 0 and a & 1 == 0 and v & 16 ~= on then
            on = v & 16
            f:write(string.format("%.7f\n", m.time:as_double())); f:flush()
        end
    end)
end
