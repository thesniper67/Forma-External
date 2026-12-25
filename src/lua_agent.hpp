#pragma once
// Lua agent installed into the attached Roblox through the Forma module bridge.
// It runs once, reads getgenv().__forma_cfg every frame, and handles every
// feature that needs to live inside the Lua VM (hooks, remotes, GUI clicks,
// character writes). The external only pushes the config table.
namespace ext
{
inline constexpr const char* kLuaAgent = R"LUA(
if getgenv().__forma_agent == "v6" then
    return "already"
end
getgenv().__forma_agent = "v6"

local Players = game:GetService("Players")
local RunService = game:GetService("RunService")
local TeleportService = game:GetService("TeleportService")
local lp = Players.LocalPlayer
local mouse = lp:GetMouse()
getgenv().__forma_cfg = getgenv().__forma_cfg or {}

local function out(name, data)
    pcall(function()
        makefolder("forma_external")
        writefile("forma_external/" .. name, data)
    end)
end

local function now()
    return os.clock()
end

local function getCfg()
    local c = getgenv().__forma_cfg
    if type(c) ~= "table" then
        c = {}
        getgenv().__forma_cfg = c
    end
    return c
end

local function hrp()
    local c = lp.Character
    if c then
        return c:FindFirstChild("HumanoidRootPart")
    end
    return nil
end

local function hum()
    local c = lp.Character
    if c then
        return c:FindFirstChildOfClass("Humanoid")
    end
    return nil
end

local function lower(s)
    return string.lower(tostring(s or ""))
end

local function matches(label, list)
    local l = lower(label)
    for _, k in ipairs(list) do
        if string.find(l, k, 1, true) then
            return true
        end
    end
    return false
end

local function forEachPart(fn, maxCount)
    local count = 0
    local queue = {}
    for _, c in ipairs(workspace:GetChildren()) do
        queue[#queue + 1] = { inst = c, depth = 0 }
    end
    local head = 1
    while head <= #queue and count < maxCount do
        local item = queue[head]
        head = head + 1
        local inst = item.inst
        if inst:IsA("BasePart") then
            count = count + 1
            if fn(inst) == false then
                return
            end
        end
        if item.depth < 2 then
            local ok, kids = pcall(function() return inst:GetChildren() end)
            if ok and kids then
                for _, k in ipairs(kids) do
                    queue[#queue + 1] = { inst = k, depth = item.depth + 1 }
                end
            end
        end
    end
end

-- ---------------------------------------------------------------------------
-- Remote spy + fake lag + anti-kick
-- ---------------------------------------------------------------------------
local remotes = {}
local remoteSeen = {}
local function logRemote(kind, self, ...)
    if #remotes >= 300 then
        return
    end
    local ok, name = pcall(function() return self:GetFullName() end)
    if not ok then
        return
    end
    local args = { ... }
    local parts = {}
    for i = 1, math.min(#args, 8) do
        local v = args[i]
        local t = typeof(v)
        if t == "string" or t == "number" or t == "boolean" then
            parts[#parts + 1] = tostring(v)
        else
            parts[#parts + 1] = t
        end
    end
    local argstr = table.concat(parts, ", ")
    local key = kind .. "|" .. name .. "|" .. argstr
    if remoteSeen[key] then
        return
    end
    remoteSeen[key] = true
    remotes[#remotes + 1] = { kind = kind, path = name, args = argstr }
    local lines = {}
    for i = 1, #remotes do
        local r = remotes[i]
        lines[#lines + 1] = r.kind .. "\t" .. r.path .. "\t" .. r.args
    end
    out("remotes.txt", table.concat(lines, "\n"))
end

local lagQueue = {}
local function flushLag(c)
    local delay = (c.desyncDelay or 100) / 1000
    local t = now()
    local i = 1
    while i <= #lagQueue do
        local item = lagQueue[i]
        if t - item.t >= delay then
            table.remove(lagQueue, i)
            pcall(function()
                local fn = item.self[item.method]
                if fn then
                    fn(item.self, table.unpack(item.args, 1, item.n))
                end
            end)
        else
            i = i + 1
        end
    end
end

local oldNamecall
oldNamecall = hookmetamethod(game, "__namecall", newcclosure(function(self, ...)
    local method = getnamecallmethod()
    if not checkcaller() then
        local c = getCfg()
        if method == "FireServer" or method == "InvokeServer" then
            if c.remoteSpy then
                logRemote(method, self, ...)
            end
            if c.desync and method == "FireServer" then
                local args = { ... }
                lagQueue[#lagQueue + 1] = { self = self, method = method, args = args, n = select("#", ...), t = now() }
                return nil
            end
        elseif method == "Kick" and c.antiKick and self == lp then
            return nil
        end
    end
    return oldNamecall(self, ...)
end))

-- ---------------------------------------------------------------------------
-- Silent aim (mouse Hit / Target / UnitRay redirect)
-- ---------------------------------------------------------------------------
local function silentTarget(c)
    local cam = workspace.CurrentCamera
    if not cam then
        return nil
    end
    local origin = cam.CFrame.Position
    local best, bestDist = nil, (c.silentRange or 500)
    for _, p in ipairs(Players:GetPlayers()) do
        if p ~= lp and p.Character then
            local h = p.Character:FindFirstChild("Head") or p.Character:FindFirstChild("HumanoidRootPart")
            local hp = p.Character:FindFirstChildOfClass("Humanoid")
            if h and (not hp or hp.Health > 0) then
                local d = (h.Position - origin).Magnitude
                if d < bestDist then
                    bestDist = d
                    best = h.Position
                end
            end
        end
    end
    return best
end

local oldIndex
oldIndex = hookmetamethod(game, "__index", newcclosure(function(self, key)
    if not checkcaller() then
        local c = getCfg()
        if c.silentAim and self == mouse then
            if key == "Hit" or key == "Target" or key == "UnitRay" then
                local target = silentTarget(c)
                if target then
                    if key == "UnitRay" then
                        local cam = workspace.CurrentCamera
                        if cam then
                            return Ray.new(cam.CFrame.Position, (target - cam.CFrame.Position).Unit)
                        end
                    else
                        return target
                    end
                end
            end
        end
    end
    return oldIndex(self, key)
end))

-- ---------------------------------------------------------------------------
-- Hitbox expander / melee reach
-- ---------------------------------------------------------------------------
local hitboxSaved = {}
local reachSaved = {}

local function applyHitbox(c)
    local size = c.hitboxSize or 10
    for _, p in ipairs(Players:GetPlayers()) do
        if p ~= lp and p.Character then
            local root = p.Character:FindFirstChild("HumanoidRootPart")
            if root and root:IsA("BasePart") then
                if not hitboxSaved[root] then
                    hitboxSaved[root] = {
                        size = root.Size,
                        transparency = root.Transparency,
                        cancollide = root.CanCollide,
                        massless = root.Massless,
                    }
                end
                root.Size = Vector3.new(size, size, size)
                root.Transparency = 1
                root.CanCollide = false
                root.Massless = true
            end
        end
    end
end

local function restoreHitbox()
    for part, orig in pairs(hitboxSaved) do
        if part and part.Parent then
            pcall(function()
                part.Size = orig.size
                part.Transparency = orig.transparency
                part.CanCollide = orig.cancollide
                part.Massless = orig.massless
            end)
        end
    end
    hitboxSaved = {}
end

local function applyReach(c)
    local reach = c.meleeReachValue or 20
    local ch = lp.Character
    if not ch then
        return
    end
    for _, tool in ipairs(ch:GetChildren()) do
        if tool:IsA("Tool") then
            local handle = tool:FindFirstChild("Handle")
            if handle and handle:IsA("BasePart") then
                if not reachSaved[handle] then
                    reachSaved[handle] = { size = handle.Size, transparency = handle.Transparency }
                end
                handle.Size = Vector3.new(reach, reach, reach)
                handle.Transparency = 1
            end
        end
    end
end

local function restoreReach()
    for part, orig in pairs(reachSaved) do
        if part and part.Parent then
            pcall(function()
                part.Size = orig.size
                part.Transparency = orig.transparency
            end)
        end
    end
    reachSaved = {}
end

-- ---------------------------------------------------------------------------
-- Kill aura / auto equip / auto farm / collect / magnet / interact
-- ---------------------------------------------------------------------------
local collectNames = {
    "coin", "cash", "gem", "diamond", "item", "drop", "pickup", "collectible", "egg", "fruit",
    "chest", "crate", "money", "seed", "ore", "wood", "stone", "crystal", "star", "token",
    "orb", "shard", "apple", "banana", "berry", "gold", "bag", "loot", "prize",
}

local function playerChars()
    local set = {}
    for _, p in ipairs(Players:GetPlayers()) do
        if p.Character then
            set[p.Character] = true
        end
    end
    return set
end

local function findNpc(c, chars)
    local root = hrp()
    if not root then
        return nil
    end
    local myPos = root.Position
    local best, bestDist = nil, (c.farmRange or 150)
    for _, d in ipairs(workspace:GetChildren()) do
        if d:IsA("Model") and not chars[d] then
            local h = d:FindFirstChildOfClass("Humanoid")
            local r = d:FindFirstChild("HumanoidRootPart") or d:FindFirstChild("Torso") or d:FindFirstChild("UpperTorso")
            if h and r and h.Health > 0 then
                local dist = (r.Position - myPos).Magnitude
                if dist < bestDist then
                    bestDist = dist
                    best = { model = d, root = r, hum = h, dist = dist }
                end
            end
        end
    end
    return best
end

local function bestTool()
    local ch = lp.Character
    local backpack = lp:FindFirstChildOfClass("Backpack")
    local best, bestScore = nil, -1
    local function consider(tool)
        if not tool:IsA("Tool") then
            return
        end
        local score = 0
        local num = tonumber(string.match(tool.Name, "%d+"))
        if num then
            score = num
        end
        for _, attr in ipairs({ "Damage", "Power", "Attack", "DPS", "Value" }) do
            local ok, v = pcall(function() return tool:GetAttribute(attr) end)
            if ok and type(v) == "number" and v > score then
                score = v
            end
        end
        if score > bestScore then
            bestScore = score
            best = tool
        end
    end
    if ch then
        for _, t in ipairs(ch:GetChildren()) do
            consider(t)
        end
    end
    if backpack then
        for _, t in ipairs(backpack:GetChildren()) do
            consider(t)
        end
    end
    return best
end

local function activateTools()
    local ch = lp.Character
    if not ch then
        return
    end
    for _, t in ipairs(ch:GetChildren()) do
        if t:IsA("Tool") then
            pcall(function() t:Activate() end)
        end
    end
end

local clickLast = {}

local function clickButtons(keywords, interval)
    local pg = lp:FindFirstChildOfClass("PlayerGui")
    if not pg then
        return
    end
    local t = now()
    local ok, desc = pcall(function() return pg:GetDescendants() end)
    if not ok or not desc then
        return
    end
    for _, d in ipairs(desc) do
        if (d:IsA("TextButton") or d:IsA("ImageButton")) and d.Visible then
            local text = ""
            pcall(function() text = tostring(d.Text) end)
            if matches(d.Name .. " " .. text, keywords) then
                local last = clickLast[d] or 0
                if t - last >= interval then
                    clickLast[d] = t
                    if firesignal then
                        pcall(firesignal, d.MouseButton1Click)
                    else
                        pcall(function() d:Activate() end)
                    end
                end
            end
        end
    end
end

local function sendChat(msg)
    if not msg or msg == "" then
        return
    end
    local ok = pcall(function()
        local ev = game:GetService("ReplicatedStorage"):FindFirstChild("DefaultChatSystemChatEvents")
        if ev and ev:FindFirstChild("SayMessageRequest") then
            ev.SayMessageRequest:FireServer(msg, "All")
        end
    end)
    if not ok then
        pcall(function()
            game:GetService("TextChatService"):SendAsync(msg)
        end)
    end
end

local function dumpScripts()
    local lines = {}
    local ok, desc = pcall(function() return game:GetDescendants() end)
    if not ok or not desc then
        return
    end
    for _, d in ipairs(desc) do
        if d:IsA("LuaSourceContainer") then
            local src = ""
            pcall(function() src = d.Source end)
            if src == "" then
                pcall(function() src = getscriptbytecode(d) or "" end)
            end
            lines[#lines + 1] = d.ClassName .. "\t" .. d:GetFullName() .. "\t" .. tostring(#src)
            if #lines >= 4000 then
                break
            end
        end
    end
    out("scripts.txt", table.concat(lines, "\n"))
end

local function dumpInstance()
    local lines = {}
    local count = 0
    local queue = {}
    for _, c in ipairs(workspace:GetChildren()) do
        queue[#queue + 1] = { inst = c, depth = 0 }
    end
    local head = 1
    while head <= #queue and count < 6000 do
        local item = queue[head]
        head = head + 1
        local inst = item.inst
        local ok, cls = pcall(function() return inst.ClassName end)
        if ok then
            local line = string.rep("  ", item.depth) .. cls .. " " .. inst.Name
            if inst:IsA("BasePart") then
                local p = inst.Position
                local s = inst.Size
                line = line .. string.format(" pos=(%.1f,%.1f,%.1f) size=(%.1f,%.1f,%.1f)", p.X, p.Y, p.Z, s.X, s.Y, s.Z)
            end
            lines[#lines + 1] = line
            count = count + 1
        end
        if item.depth < 4 then
            local ok2, kids = pcall(function() return inst:GetChildren() end)
            if ok2 and kids then
                for _, k in ipairs(kids) do
                    queue[#queue + 1] = { inst = k, depth = item.depth + 1 }
                end
            end
        end
    end
    out("instance.txt", table.concat(lines, "\n"))
end

local function grabModel()
    local root = hrp()
    if not root then
        return
    end
    local best, bestDist = nil, 60
    for _, d in ipairs(workspace:GetChildren()) do
        if d:IsA("Model") then
            local ok, pivot = pcall(function() return d:GetPivot().Position end)
            if ok and pivot then
                local dist = (pivot - root.Position).Magnitude
                if dist < bestDist then
                    bestDist = dist
                    best = d
                end
            end
        end
    end
    if best then
        local clone = best:Clone()
        clone.Parent = workspace
        out("grab.txt", best.Name .. " (" .. best.ClassName .. ") cloned at distance " .. string.format("%.1f", bestDist))
    else
        out("grab.txt", "no model within 60 studs")
    end
end

local function fuzzRemotes()
    local fired = 0
    for _, r in ipairs(remotes) do
        local inst = nil
        pcall(function()
            local node = game
            for part in string.gmatch(r.path, "[^%.]+") do
                node = node[part]
            end
            inst = node
        end)
        if inst then
            pcall(function()
                if r.kind == "FireServer" then
                    inst:FireServer()
                else
                    inst:InvokeServer()
                end
            end)
            fired = fired + 1
        end
    end
    out("fuzz.txt", "fired " .. fired .. " remotes")
end

-- ---------------------------------------------------------------------------
-- Main tick
-- ---------------------------------------------------------------------------
local lastKillAura = 0
local lastEmote = 0
local lastCollect = 0
local lastInteract = 0
local lastFarm = 0
local lastEquip = 0
local lastClick = 0
local lastAction = nil
local lastPitch = nil
local lastGod = 0
local lastStat = 0
local lastSkin = 0
local lastName = 0
local lastParkour = 0

local function tick(dt)
    local c = getCfg()
    local t = now()

    if c.desync then
        flushLag(c)
    end

    if c.hitboxExpander then
        applyHitbox(c)
    elseif next(hitboxSaved) ~= nil then
        restoreHitbox()
    end

    if c.meleeReach then
        applyReach(c)
    elseif next(reachSaved) ~= nil then
        restoreReach()
    end

    local ch = lp.Character
    local h = hum()
    local root = hrp()

    if c.killAura and root and t - lastKillAura >= 0.1 then
        lastKillAura = t
        local range = c.killAuraRange or 20
        for _, p in ipairs(Players:GetPlayers()) do
            if p ~= lp and p.Character then
                local r = p.Character:FindFirstChild("HumanoidRootPart")
                local hp = p.Character:FindFirstChildOfClass("Humanoid")
                if r and (not hp or hp.Health > 0) and (r.Position - root.Position).Magnitude <= range then
                    activateTools()
                    break
                end
            end
        end
    end

    if c.autoEquipBest and t - lastEquip >= 1 then
        lastEquip = t
        local tool = bestTool()
        if tool and h and tool.Parent ~= ch then
            pcall(function() h:EquipTool(tool) end)
        end
    end

    if c.autoFarm and root and t - lastFarm >= 0.05 then
        lastFarm = t
        local npc = findNpc(c, playerChars())
        if npc then
            if npc.dist > 6 then
                local dir = npc.root.Position - root.Position
                dir = Vector3.new(dir.X, 0, dir.Z)
                if dir.Magnitude > 0.1 then
                    local step = dir.Unit * (c.farmSpeed or 40) * 0.05
                    pcall(function()
                        root.CFrame = CFrame.lookAt(root.Position + step, npc.root.Position)
                    end)
                end
            else
                activateTools()
            end
        end
    end

    if c.autoCollect and root and t - lastCollect >= 0.15 then
        lastCollect = t
        local range = c.collectRange or 120
        local best, bestDist = nil, range
        forEachPart(function(part)
            if matches(part.Name, collectNames) then
                local d = (part.Position - root.Position).Magnitude
                if d < bestDist then
                    bestDist = d
                    best = part
                end
            end
        end, 1500)
        if best then
            pcall(function()
                root.CFrame = CFrame.new(best.Position + Vector3.new(0, 3, 0))
            end)
        end
    end

    if c.itemMagnet and root and t - lastCollect >= 0.05 then
        local range = c.magnetRange or 30
        forEachPart(function(part)
            if matches(part.Name, collectNames) then
                if (part.Position - root.Position).Magnitude <= range then
                    pcall(function() part.CFrame = root.CFrame end)
                end
            end
        end, 1500)
    end

    if c.autoInteract and root and t - lastInteract >= 0.3 then
        lastInteract = t
        local range = c.interactRange or 15
        local ok, desc = pcall(function() return workspace:GetDescendants() end)
        if ok and desc then
            local fired = 0
            for _, d in ipairs(desc) do
                if d:IsA("ProximityPrompt") and d.Enabled then
                    local parent = d.Parent
                    if parent and parent:IsA("BasePart") and (parent.Position - root.Position).Magnitude <= range then
                        pcall(function() fireproximityprompt(d) end)
                        fired = fired + 1
                        if fired >= 8 then
                            break
                        end
                    end
                end
            end
        end
    end

    if t - lastClick >= 0.4 then
        lastClick = t
        if c.autoClaim then
            clickButtons({ "claim", "daily", "reward", "gift", "free" }, 1.0)
        end
        if c.autoBuy then
            clickButtons({ "buy", "purchase" }, 1.0)
        end
        if c.autoUpgrade then
            clickButtons({ "upgrade", "enhance", "level up" }, 1.0)
        end
        if c.autoRoll then
            clickButtons({ "roll", "spin", "summon", "gacha" }, 0.8)
        end
        if c.autoHatch then
            clickButtons({ "hatch", "egg" }, 1.0)
        end
        if c.autoRebirth then
            clickButtons({ "rebirth", "prestige", "ascend" }, 1.5)
        end
        if c.autoSell then
            clickButtons({ "sell", "cash out" }, 1.0)
        end
        if c.autoTrade then
            clickButtons({ "trade", "accept" }, 1.0)
        end
        if c.autoQuest then
            clickButtons({ "accept", "quest", "start" }, 1.0)
        end
    end

    if c.godMode and h and t - lastGod >= 0.2 then
        lastGod = t
        pcall(function()
            h.MaxHealth = 1e6
            h.Health = 1e6
        end)
    end

    if c.statEditor and t - lastStat >= 0.5 then
        lastStat = t
        local value = c.statValue or 999999
        for _, v in ipairs(lp:GetChildren()) do
            if v.Name == "leaderstats" then
                for _, s in ipairs(v:GetChildren()) do
                    if s:IsA("ValueBase") then
                        pcall(function() s.Value = value end)
                    end
                end
            end
        end
    end

    if c.skinChanger and ch and t - lastSkin >= 0.5 then
        lastSkin = t
        local color = Color3.fromRGB(c.skinR or 255, c.skinG or 0, c.skinB or 255)
        for _, d in ipairs(ch:GetDescendants()) do
            if d:IsA("BasePart") then
                pcall(function()
                    d.Color = color
                    d.Material = Enum.Material.SmoothPlastic
                end)
            end
        end
    end

    if c.nameSpoof and c.spoofName and c.spoofName ~= "" and t - lastName >= 1 then
        lastName = t
        pcall(function() lp.DisplayName = c.spoofName end)
    end

    if c.emoteSpam and h and t - lastEmote >= 0.5 then
        lastEmote = t
        pcall(function() h:PlayEmote(c.emoteName or "wave") end)
    end

    if c.ladderSpeed and h then
        pcall(function()
            if h:GetState() == Enum.HumanoidStateType.Climbing then
                h.WalkSpeed = c.ladderSpeedValue or 60
            end
        end)
    end

    if c.autoParkour and h and root and t - lastParkour >= 0.2 then
        lastParkour = t
        pcall(function()
            local v = root.AssemblyLinearVelocity
            if h:GetState() == Enum.HumanoidStateType.Running and math.abs(v.X) + math.abs(v.Z) < 2 then
                h.Jump = true
            end
        end)
    end

    if not c.action then
        lastAction = nil
    elseif c.action ~= lastAction then
        lastAction = c.action
        if c.action == "dump_scripts" then
            dumpScripts()
        elseif c.action == "dump_instance" then
            dumpInstance()
        elseif c.action == "grab_model" then
            grabModel()
        elseif c.action == "fuzz_remotes" then
            fuzzRemotes()
        elseif c.action == "rejoin" then
            pcall(function() TeleportService:Teleport(game.PlaceId, lp) end)
        elseif c.action == "server_hop" then
            pcall(function() TeleportService:Teleport(game.PlaceId) end)
        elseif c.action == "chat" then
            sendChat(c.chatMessage)
        elseif c.action == "dupe" then
            local tool = bestTool()
            if tool then
                local backpack = lp:FindFirstChildOfClass("Backpack")
                if backpack then
                    local clone = tool:Clone()
                    clone.Parent = backpack
                    out("dupe.txt", "cloned " .. tool.Name .. " into Backpack")
                end
            end
        elseif c.action == "spawn_item" then
            local tool = bestTool()
            if tool then
                local clone = tool:Clone()
                clone.Parent = workspace
                out("spawn.txt", "cloned " .. tool.Name .. " into Workspace")
            end
        elseif c.action == "clear_remotes" then
            remotes = {}
            remoteSeen = {}
            out("remotes.txt", "")
        elseif c.action == "tp_pos" then
            local r = hrp()
            if r then
                pcall(function()
                    local x, y, z = c.tpX or 0, c.tpY or 0, c.tpZ or 0
                    local ray = Ray.new(Vector3.new(x, y + 300, z), Vector3.new(0, -600, 0))
                    local part, hitPos = workspace:FindPartOnRay(ray, lp.Character)
                    if hitPos and hitPos.Y > y - 60 then
                        y = hitPos.Y + 3
                    else
                        y = r.Position.Y
                    end
                    r.CFrame = CFrame.new(x, y, z)
                end)
            end
        end
    end
end

RunService.Heartbeat:Connect(function(dt)
    pcall(tick, dt)
end)

RunService.RenderStepped:Connect(function()
    local c = getCfg()
    if not c.noRecoil then
        lastPitch = nil
        return
    end
    local cam = workspace.CurrentCamera
    if not cam then
        return
    end
    local cf = cam.CFrame
    local pitch, yaw, roll = cf:ToOrientation()
    if lastPitch and math.abs(pitch - lastPitch) < 0.06 then
        cam.CFrame = CFrame.new(cf.Position) * CFrame.fromOrientation(lastPitch, yaw, roll)
        pitch = lastPitch
    end
    lastPitch = pitch
end)

out("agent.txt", "installed " .. tostring(tick) .. " " .. tostring(os.time()))
return "installed"
)LUA";
} // namespace ext
