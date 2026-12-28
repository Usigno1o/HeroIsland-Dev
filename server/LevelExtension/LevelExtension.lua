PLAYER_LEVEL_CAP = 99
LEVEL_EXTENSION_TEST_NEXT_EXPERIENCE = 1

-- Retain the previous test curve and level 85 base attributes through level 99.
-- The first two values are the next-level cost and experience storage limit.
local defaultRow = {331555440, 663110880, 3244, 926, 5250}
local rows = {}
for level = 86, 99 do rows[level] = defaultRow end

-- Preserve the capacity reported by the installed plugin on a Lua-only reload.
LEVEL_EXTENSION_NATIVE_CAP = LEVEL_EXTENSION_NATIVE_CAP or 87
LEVEL_EXTENSION_NATIVE_NEXT_EXPERIENCE = LEVEL_EXTENSION_NATIVE_NEXT_EXPERIENCE or 0

function LevelExtension_GetUpgradeCostOverride()
    local cost = LEVEL_EXTENSION_TEST_NEXT_EXPERIENCE
    if type(cost) == 'number' and cost >= 0 and cost <= 2147483647 and cost == math.floor(cost) then
        return cost
    end
    return -1
end

function LevelExtension_SetNativeCapacity(capacity, nextExperience)
    if type(capacity) ~= 'number' or capacity < 85 or capacity > 99 or capacity ~= math.floor(capacity) then
        return 0
    end
    LEVEL_EXTENSION_NATIVE_CAP = capacity
    LEVEL_EXTENSION_NATIVE_NEXT_EXPERIENCE = nextExperience or 0
    if type(LevelExtension_InstallPeerageRows) == 'function' then LevelExtension_InstallPeerageRows() end
    return capacity
end

function LevelExtension_GetNativeRow(level)
    local row = rows[level]
    if row then
        return row[1], row[2], row[3], row[4], row[5]
    end
    return 0, 0, 0, 0, 0
end

function LevelExtension_AllowsUpgrade(level)
    local cap = PLAYER_LEVEL_CAP
    if type(cap) ~= 'number' or cap < 1 or cap > 99 or cap ~= math.floor(cap) then
        cap = 85
    end
    if level < math.min(cap, LEVEL_EXTENSION_NATIVE_CAP) then return 1 end
    return 0
end

function LevelExtension_InstallExploitQuery()
    if type(API_GetExploitInfo) ~= 'function' then return end
    if API_GetExploitInfo ~= LevelExtension_ExploitQuery then
        LevelExtension_StockExploitQuery = API_GetExploitInfo
    end
    local original = LevelExtension_StockExploitQuery
    if type(original) ~= 'function' then return end
    LevelExtension_ExploitQuery = function(level, property)
        if property == 2 and LEVEL_EXTENSION_NATIVE_NEXT_EXPERIENCE > 0 and
            level >= 1 and level <= LEVEL_EXTENSION_NATIVE_CAP and level == math.floor(level) then
            return LEVEL_EXTENSION_NATIVE_NEXT_EXPERIENCE
        end
        local row = rows[level]
        if not row or level > LEVEL_EXTENSION_NATIVE_CAP or (property < 1 or property > 8) then
            return original(level, property)
        end
        if property == 2 then return row[1] end
        if property == 3 then return row[2] end
        return original(85, property)
    end
    API_GetExploitInfo = LevelExtension_ExploitQuery
end

function LevelExtension_VerifyUpgradeCost()
    if type(API_GetExploitInfo) ~= 'function' then return 0 end
    local cost = LEVEL_EXTENSION_NATIVE_NEXT_EXPERIENCE
    if cost < 1 or cost ~= LevelExtension_GetUpgradeCostOverride() then return 0 end
    for level = 1, LEVEL_EXTENSION_NATIVE_CAP - 1 do
        if API_GetExploitInfo(level, 2) ~= cost then return 0 end
    end
    return LEVEL_EXTENSION_NATIVE_CAP - 1
end

function LevelExtension_InstallPeerageRows()
    if type(GLOBAL_Exploit) ~= 'table' or type(GLOBAL_Exploit[85]) ~= 'table' then
        return 0
    end
    local baseline = GLOBAL_Exploit[85]
    for level = 86, LEVEL_EXTENSION_NATIVE_CAP do
        if not GLOBAL_Exploit[level] then
            local entry = {}
            for key, value in pairs(baseline) do entry[key] = value end
            if type(baseline.Item) == 'table' then
                entry.Item = {}
                for key, value in pairs(baseline.Item) do entry.Item[key] = value end
            end
            entry.PeerageShort = tostring(level) .. string.char(188, 182)
            entry.PeerageDepict = entry.PeerageShort
            GLOBAL_Exploit[level] = entry
        end
    end
    return 1
end

LevelExtension_InstallExploitQuery()
LevelExtension_InstallPeerageRows()
