-- Plays the program in Pinesy, for pinesy-harness (PINESY_HARNESS_PROBE).
--   DECATHLON_KEYS   "SECONDS:KEYS ...": what is down from then on, of N, M, S
--                    (SYMBOL SHIFT), C (CAPS SHIFT), _ (SPACE), E, Y, O, P, Q, A and 1 to 5, or -
--   DECATHLON_RUN    "FROM-TO/FRAMES ...": N and M in turn from FROM to TO seconds
--   DECATHLON_POKES  "SECONDS:NAME+OFFSET=HEX ...": bytes of a variable in main memory
--   DECATHLON_HOLD   "NAME=HEX ...": a byte that is written in each frame after 35 s
--   DECATHLON_WATCH  "NAME+OFFSET:LENGTH ...": variables for the log
--   DECATHLON_BY_TICK  the times are ticks of the rules from the start of the event
--   DECATHLON_LOG    a line for each frame: seconds, the program counter, then the variables
--   DECATHLON_MAP    the program's link map
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local function env(n, d) return os.getenv("DECATHLON_" .. n) or d end
local at = {}
for l in io.lines(env("MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ; addr, public, , main")
    if n then at[n] = tonumber(a, 16) & 0xffff end
end
local BITS = { N = { 0x7f, 8 }, M = { 0x7f, 4 }, S = { 0x7f, 2 }, _ = { 0x7f, 1 }, C = { 0xfe, 1 }, E = { 0xbf, 1 },
    Y = { 0xdf, 16 }, P = { 0xdf, 1 }, O = { 0xdf, 2 }, Q = { 0xfb, 1 }, A = { 0xfd, 1 },
    ["1"] = { 0xf7, 1 }, ["2"] = { 0xf7, 2 }, ["3"] = { 0xf7, 4 }, ["4"] = { 0xf7, 8 }, ["5"] = { 0xf7, 16 } }
local keys, runs, pokes, watch = {}, {}, {}, {}
local by_tick = env("BY_TICK")
local base, scene_was
for t, k in env("KEYS", ""):gmatch("([%d%.]+):(%S+)") do keys[#keys + 1] = { tonumber(t), k } end
for a, b, p in env("RUN", ""):gmatch("([%d%.]+)-([%d%.]+)/(%d+)") do runs[#runs + 1] = { tonumber(a), tonumber(b), tonumber(p) } end
for t, n, o, h in env("POKES", ""):gmatch("([%d%.]+):([%w_]+)%+(%d+)=(%x+)") do pokes[#pokes + 1] = { tonumber(t), n, tonumber(o), h } end
for n, o, l in env("WATCH", ""):gmatch("([%w_]+)%+(%d+):(%d+)") do watch[#watch + 1] = { n, tonumber(o), tonumber(l) } end
local log = env("LOG") and io.open(env("LOG"), "w")
local down, count = "-", 0
-- what is down at a time, or at a tick of the rules
local function press(now, n)
    for i = #keys, 1, -1 do if now >= keys[i][1] then down = keys[i][2]; break end end
    for _, r in ipairs(runs) do
        if now >= r[1] and now < r[2] then down = (by_tick and math.floor(now - r[1]) or n) // r[3] % 2 == 0 and "N" or "M" end
    end
end
DK = ports:install_read_tap(0x00fe, 0xfffe, "decathlon keys", function(a, v)
    if a & 0xff ~= 0xfe then return end    -- the tap is on a range of ports, with those of the NextRegs
    if base then press(1000 + ((mem:read_u16(at.ticks) - base) & 0xffff), 0) end
    local up = ~(a >> 8) & 0xff
    for c in down:gmatch("[%w_]") do
        local b = BITS[c]
        if b and up & (~b[1] & 0xff) ~= 0 then v = v & ~b[2] end
    end
    return v
end)
DF = emu.add_machine_frame_notifier(function()
    local t = m.time:as_double()
    count = count + 1
    if by_tick and t > 30 then
        -- the scene goes from the board, 3, to black, 0, when the event starts
        local s, n = mem:read_u8(at.scene_now), mem:read_u16(at.ticks)
        if not base and scene_was == 3 and s ~= 3 then base = n end
        scene_was = s
        count = base and (n - base) & 0xffff or 0
    end
    local now = by_tick and base and 1000 + count or t
    press(now, count)
    if t > 35 then
        for n, h in env("HOLD", ""):gmatch("([%w_]+)=(%x%x)") do mem:write_u8(at[n], tonumber(h, 16)) end
    end
    for i = #pokes, 1, -1 do
        local p = pokes[i]
        if t >= p[1] then
            local a = assert(at[p[2]], p[2]) + p[3]
            for h in p[4]:gmatch("%x%x") do mem:write_u8(a, tonumber(h, 16)); a = a + 1 end
            table.remove(pokes, i)
        end
    end
    if log and #watch > 0 and t > 9 then
        local s = { string.format("%.3f", by_tick and base and now or t), string.format("%04x", cpu.state["PC"].value) }
        for _, w in ipairs(watch) do
            local h = {}
            for i = 0, w[3] - 1 do h[#h + 1] = string.format("%02x", mem:read_u8(assert(at[w[1]], w[1]) + w[2] + i)) end
            s[#s + 1] = table.concat(h)
        end
        log:write(table.concat(s, " "), "\n"); log:flush()
    end
end)
-- DECATHLON_STACK=SECONDS: the stack at that time, in the log
if env("STACK") then
    local done
    DS = emu.add_machine_frame_notifier(function()
        if done or m.time:as_double() < tonumber(env("STACK")) then return end
        done = true
        local sp, s = cpu.state["SP"].value, {}
        for i = 0, 40, 2 do s[#s + 1] = string.format("%04x", mem:read_u16(sp + i)) end
        log:write("stack ", table.concat(s, " "), " mmu ", mem:read_u8(0xC000), "\n"); log:flush()
    end)
end
-- DECATHLON_SPEAKER: a file for the time of each change of the speaker, in seconds
if env("SPEAKER") then
    local f, on = assert(io.open(env("SPEAKER"), "w")), 0
    SP = ports:install_write_tap(0x00fe, 0xfffe, "speaker", function(a, v)
        if a & 0xff == 0xfe and v & 16 ~= on then
            on = v & 16
            f:write(string.format("%.7f\n", m.time:as_double())); f:flush()
        end
    end)
end
-- DECATHLON_60HZ: the display is set to 60 Hz before the program starts
if env("60HZ") then
    local done
    D6 = emu.add_machine_frame_notifier(function()
        if done or m.time:as_double() < 7.5 then return end
        done = true
        local r = m.devices[":regs_map"].spaces["program"]
        r:write_u8(0x05, r:read_u8(0x05) | 4)
    end)
end
-- DECATHLON_VIEW: a folder. When the things have been still for 14 frames, their list, the
-- attributes and the patterns of the sprites, and the day go to a file there
if env("VIEW") then
    local was, still, n = "", 0, 0
    DV = emu.add_machine_frame_notifier(function()
        if m.time:as_double() < 45 then return end
        local t = {}
        for i = 0, 319 do t[#t + 1] = string.char(mem:read_u8(at.shown + i)) end
        local now = table.concat(t)
        still = now == was and still + 1 or 0
        was = now
        if still ~= 14 then return end
        local function item(name) return emu.item(m.devices[":sprites"].items["0/:sprites:" .. name]) end
        local a, p = item("attr_ram"), item("pattern_ram")
        local f = assert(io.open(string.format("%s/%03d", env("VIEW"), n), "wb"))
        n = n + 1
        f:write(now, string.char(mem:read_u8(at.day)), a:read_block(0, a.size * a.count), p:read_block(0, 16384))
        f:close()
    end)
end
-- DECATHLON_EVENT: the number of the event that the first event of the day becomes
if env("EVENT") then
    local done
    DE = cpu.spaces["opcodes"]:install_read_tap(at.event_run, at.event_run, "first event", function()
        if done then return end
        done = true
        mem:write_u8(cpu.state["SP"].value + 2, tonumber(env("EVENT")))
    end)
end
