-- Steamworks for scripts: the native plugin `steamworks` with ordinary strings. Copy it into your project's assets/scripts and
-- require it. Every function is safe to call without the plugin or without Steam.

local Steamworks = {}

local api = nil   -- the plugin's functions, once Steam is ready

local function Bytes(text)
    local buffer = Buffer.New("u8", #text)
    for i = 1, #text do buffer:Set(i, text:byte(i)) end
    return buffer
end

local function IsText(value) return type(value) == "string" and #value > 0 end

-- Call it once, as early as you can. "ready", "none" (no plugin or no Steam: play on without it) or "restarting" (Steam is
-- starting the game again: call Application.Quit() and do nothing more)
function Steamworks.Init(appId)
    api = nil
    local plugin = Plugins and Plugins.Get("steamworks") or nil
    if plugin == nil then return "none" end
    local answer = plugin.init(appId)
    if answer == 2 then return "restarting" end
    if answer ~= 1 then return "none" end
    api = plugin
    return "ready"
end

function Steamworks.IsReady() return api ~= nil end

-- Call it every frame
function Steamworks.Poll() if api then api.poll() end end

-- `name` is the achievement's API name. True once Steam took it; unlocking one again does no harm
function Steamworks.Unlock(name) return api ~= nil and IsText(name) and api.unlock(Bytes(name)) end

-- True or false, or nil when Steam can't say
function Steamworks.IsUnlocked(name)
    if api == nil or not IsText(name) then return nil end
    return api.is_unlocked(Bytes(name))
end

-- Takes an achievement away again. For testing only
function Steamworks.Clear(name) return api ~= nil and IsText(name) and api.clear(Bytes(name)) end

-- Rich presence. A nil or empty value removes the key
function Steamworks.SetPresence(key, value)
    if api == nil or not IsText(key) then return false end
    return api.presence(Bytes(key), IsText(value) and Bytes(value) or nil)
end

return Steamworks
