-- C5P Doom. The native app runs only while the page is open.
local heaters = {"extruder", "extruder1", "extruder2", "extruder3",
                 "heater_bed", "heater_generic chamber_heater"}
local labels = {"Nozzle 1", "Nozzle 2", "Nozzle 3", "Nozzle 4", "Bed", "Chamber"}
local motors = {"stepper_x", "stepper_y", "stepper_z", "manual_stepper gear_stepper",
                "extruder", "extruder1", "extruder2", "extruder3"}
local fields = {
  webhooks={"state"}, print_stats={"state"}, idle_timeout={"state"},
  toolhead={"print_time","estimated_print_time","homed_axes"},
  motion_report={"live_velocity","live_extruder_velocity"}, stepper_enable={"steppers"},
  pause_resume={"is_paused"}, virtual_sdcard={"is_active"}, manual_probe={"is_active"}
}
for _, name in ipairs(heaters) do fields[name] = {"target"} end

-- Changing the chamber light also resets the idle timer.
-- Wait for every required field before allowing gameplay.
local function blocked(s)
  if printer.printing then return "A print is running or paused." end
  if type(s) ~= "table" then return "No printer status from Moonraker." end
  for name, keys in pairs(fields) do
    for _, key in ipairs(keys) do
      if type(s[name]) ~= "table" or s[name][key] == nil then
        return "Missing printer field " .. name .. "." .. key
      end
    end
  end
  if s.webhooks.state ~= "ready" then return "Kalico is not ready. Check the connection." end
  local state = s.print_stats.state
  if s.pause_resume.is_paused ~= false or state == "paused" then return "Print paused." end
  if state ~= "standby" and state ~= "complete" and state ~= "cancelled" then
    return "Print state is " .. tostring(state)
  end
  if s.virtual_sdcard.is_active ~= false then return "A print file is active." end
  if s.manual_probe.is_active ~= false then return "Manual probing in progress." end
  for i, name in ipairs(heaters) do
    local target = s[name].target
    if type(target) ~= "number" then return labels[i] .. " temperature target unavailable." end
    if target ~= 0 then return labels[i] .. " target is " .. target .. " °C." end
  end
  local v, head, enabled = s.motion_report, s.toolhead, s.stepper_enable.steppers
  if v.live_velocity ~= 0 or v.live_extruder_velocity ~= 0 then return "Motion detected." end
  if head.homed_axes ~= "" then return "Axes homed. Wait for the motors to idle." end
  if type(enabled) ~= "table" then return "Motor status unavailable." end
  for _, name in ipairs(motors) do
    if enabled[name] == nil then return "Missing motor status for " .. name end
  end
  for name, active in pairs(enabled) do
    if active ~= false then return "Active motor " .. name end
  end
  local timeout = s.idle_timeout.state
  if timeout == "Printing" then return "Kalico is busy. Try again shortly.", true end
  if timeout ~= "Idle" and timeout ~= "Ready" then return "Idle state unconfirmed." end
  if type(head.estimated_print_time) ~= "number" or type(head.print_time) ~= "number" then
    return "Motion queue timing unavailable."
  end
  if not (head.estimated_print_time >= head.print_time) then return "Motion is queued.", true end
end

local open, seq, viewer, started = false, 0, nil, false
local page
local function leave(message)
  if not open then return end
  seq = seq + 1
  open = false
  viewer:stop()
  page:close()
  if message then ui.notify(message) end
end
page = ui.page {
  title = "C5P Doom",
  on_open = function()
    seq, open, started = seq + 1, true, false
    if printer.printing then leave("Printer must be idle. A job is running or paused.") end
  end,
  on_close = function() open, seq = false, seq + 1 end
}

viewer = page:app {
  run = "c5p-" .. ui.arch, width = 512, height = 256,
  fps = 25, share = 0.99, memory = 32, background = false,
  on_message = function(self, msg)
    if not open or type(msg) ~= "table" then return end
    if msg.exit then
      leave(msg.reason == "timeout" and "Printer status timed out." or
            msg.reason == "memory" and "Low memory. Game closed." or nil)
      return
    end
    if type(msg.check) ~= "number" then return end
    local request = msg.check
    seq = seq + 1
    local pending = seq
    local function query(retries)
      if not open or seq ~= pending then return end
      printer.call("printer.objects.query", {objects=fields}, function(result, err)
        if not open or seq ~= pending then return end
        if err or type(result) ~= "table" then return leave("Moonraker status request failed.") end
        local reason, transient = blocked(result.status)
        if reason then
          -- When waking the display, wait for the light command to finish.
          -- Never acknowledge while waiting or retry during play.
          if transient and not started and retries > 0 then
            after(0.3, function() query(retries - 1) end)
            return
          end
          return leave(reason)
        end
        started = true
        self:send({ok=request})
      end)
    end
    query(4)
  end,
  on_exit = function(_, why)
    if open then leave(why and "Game closed. Check notifications." or nil) end
  end
}
ui.tile {id="freedoom", title="C5P Doom", icon="egg", page=page, colour="#c4401e"}
