driver_label = "ArduinIO"
driver_help= "Driver for ArduinIO Devices: Buttons, Outputs, Servos, and LED Dimmers"
driver_has_resource_test= true
driver_load_system_help = "Loads all available buttons, outputs, servos, and LED dimmers from the ArduinIO controller."

driver_channels= {
  rs232( "RS232", "rs232", "RS232 channel", "Direct connection through RS232",{
      enumArgument("baudRate", {  9600, 38400, 115200}, 9600),
      enumArgument("fcMode", {"None"}, "None", {hidden = "true", transient= "true"}),
    }
    ),
  TCP(23, "192.168.1.55", "Ethernet", "TCP channel for network connection")
}


resource_types= {
  ["BUTTON"]= {
    standardResourceType= "BUTTON",
    address= stringArgumentRegEx("address", "001", "[0-9][0-9][0-9]"),
    events= { PRESS= {}, HOLD={}, RELEASE= {} },
    commands = { PRESS= {}, HOLD={}, RELEASE= {} },
    states= { enumArgument("STATE", {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, 0) }
  },
  ["GPIO"]= {
    standardResourceType= "GPIO",
    address= stringArgumentRegEx("address", "001", "[0-9][0-9][0-9]"),
    commands= {
      SET= {
        code= "SET",
        context_help= "Set GPIO value.",
        arguments= { boolArgument("VALUE", false) }},
      TOGGLE= {
        code= "TOGGLE",
        context_help= "Toggle current GPIO value." }
    },
    events= {},
    states= { enumArgument("STATE", {0, 1}, 0) }
  },
  ["ALARM_SENSOR"]= {
    standardResourceType= "ALARM_SENSOR",
    address= stringArgumentRegEx("address", "001", "[0-9][0-9][0-9]"),
    commands= {},
    events= {},
    states= { enumArgument("STATE", {0, 1}, 0) }
  },
  ["ALARM_ZONE"]= {
    standardResourceType= "ALARM_ZONE",
    address= stringArgumentRegEx("address", "001", "[0-9][0-9][0-9]"),
    commands= {},
    events= {},
    states= {
      boolArgument("OPEN", false),
      boolArgument("ALARM", false)
    }
  },
  ["Light"]= {
    standardResourceType= "DIMMER",
    address= stringArgumentRegEx("address", "001", "[0-9][0-9][0-9]"),
    commands= {
      SET= {
        code= "SET",
        context_help= "Set the light level (non-dimmable: 0=OFF, >0=ON).",
        arguments= { numericArgument("LEVEL", 0, 0, 100,
        { context_help= "The level of the light (percentage)" } )          }}
    },
    states= {  numericArgument("LEVEL", 0, 0, 100) }
  },
  ["LedDimmer"]= {
    standardResourceType= "DIMMER",
    address= stringArgumentRegEx("address", "001", "[0-9][0-9][0-9]"),
    commands= {
      SET= {
        code= "SET",
        context_help= "Set the LED brightness.",
        arguments= { numericArgument("LEVEL", 0, 0, 100,
        { context_help= "The brightness level (percentage, 0=off, 100=full)" } )          }}
    },
    states= {  numericArgument("LEVEL", 0, 0, 100) }
  },
  ["shade"]= {
    standardResourceType= "SHADE",
    address= stringArgumentRegEx("address", "001", "[0-9][0-9][0-9]"),
    commands= {
      SET= {
        code= "SET",
        context_help= "Set the shade position.",
        arguments= { numericArgument("LEVEL", 0, 0, 100,
        { context_help= "The position of the shade (percentage, 0=closed, 100=open)" } )          }},
      RAISE= {
        code= "RAISE",
        context_help= "Fully open the shade (100%)." },
      LOWER= {
        code= "LOWER",
        context_help= "Fully close the shade (0%)." },
      STOP= {
        code= "STOP",
        context_help= "Stop shade movement at current position." }
    },
    states= {  numericArgument("LEVEL", 0, 0, 100) }
  }
}

-- Discovery mode flag
local discoveryMode = false

-- Message format constants
local MSG_MIN_LENGTH = 6
local CMD_POS = 1
local ADDRESS_START = 3
local ADDRESS_END = 5
local STATE_START = 7
local DEVICE_TYPE_START = 7

-- Command types
local CMD_EVENT = "!"
local CMD_STATE = "S"
local CMD_RESOURCE = "R"

-- Button event codes (from AceButton library)
-- AceButton::kEventPressed = 0
-- AceButton::kEventReleased = 1
-- AceButton::kEventLongPressed = 4
local BTN_PRESS = "0"      -- Maps to AceButton::kEventPressed
local BTN_RELEASE = "1"    -- Maps to AceButton::kEventReleased
local BTN_HOLD = "4"       -- Maps to AceButton::kEventLongPressed

local function isStateOrEventCommand(command)
  return command == CMD_EVENT or command == CMD_STATE
end

local function isButtonEvent(command, address)
  return (command == CMD_EVENT and readResource("BUTTON", address))
end

local function isGpioState(command, address)
  return isStateOrEventCommand(command) and readResource("GPIO", address)
end

local function isAlarmSensorState(command, address)
  return isStateOrEventCommand(command) and readResource("ALARM_SENSOR", address)
end

local function isAlarmZoneState(command, address)
  return isStateOrEventCommand(command) and readResource("ALARM_ZONE", address)
end

local function isOutputState(command, address)
  return isStateOrEventCommand(command) and readResource("Light", address)
end

local function isServoState(command, address)
  return isStateOrEventCommand(command) and readResource("shade", address)
end

local function isLedDimmerState(command, address)
  return isStateOrEventCommand(command) and readResource("LedDimmer", address)
end 


-- Helper function to send device command
local function sendDeviceCommand(address, value)
  channel.write('D:'..address..':'..value..'\r\n')
end

-- Execute GPIO commands
local function executeGpioCommand(command, resource, commandArgs)
  if command == "SET" then
    if commandArgs and commandArgs.VALUE ~= nil then
      local value = commandArgs.VALUE
      -- GPIO: VALUE true=ON(Arduino 0), false=OFF(Arduino 1)
      -- Arduino Output uses inverted logic: 0=ON, 1=OFF
      local arduinoValue = value and '0' or '1'
      sendDeviceCommand(resource.address, arduinoValue)
      Trace('GPIO SET: VALUE='..tostring(value)..' -> D:'..resource.address..':'..arduinoValue, false)
    end
  elseif command == "TOGGLE" then
    -- Toggle based on current state - must read fresh state from resource
    local currentResource = readResource("GPIO", resource.address)
    local currentState = 0  -- Default to OFF if not found

    if currentResource and currentResource.states and currentResource.states.STATE then
      -- Convert state to number (may be stored as string)
      currentState = tonumber(currentResource.states.STATE) or 0
    end

    -- STATE: 0=OFF, 1=ON; Arduino uses inverted logic: 0=ON, 1=OFF
    -- If currently OFF (STATE=0), turn ON (send '0')
    -- If currently ON (STATE=1), turn OFF (send '1')
    local arduinoValue = (currentState == 0) and '0' or '1'
    sendDeviceCommand(resource.address, arduinoValue)
    Trace('GPIO TOGGLE: STATE='..tostring(currentState)..' -> D:'..resource.address..':'..arduinoValue, false)
  end
end

-- Execute Light (Output) commands
local function executeLightCommand(command, resource, commandArgs)
  if command == "SET" then
    local level = commandArgs['LEVEL']

    -- Determine target state based on level threshold
    -- Output uses inverted logic: Arduino "0"=ON (BLI 100), Arduino "1"=OFF (BLI 0)
    -- Anything below 10 = OFF, anything 10 or above = ON
    local arduinoValue
    local targetLevel
    if level < 10 then
      arduinoValue = '1'  -- Turn OFF
      targetLevel = 0
    else
      arduinoValue = '0'  -- Turn ON
      targetLevel = 100
    end

    -- Send command to Arduino
    sendDeviceCommand(resource.address, arduinoValue)

    -- Immediately update BLI state for fast response (optimistic update)
    setResourceState("Light", resource.address, {LEVEL=targetLevel})
    Trace('Light SET: LEVEL='..level..' -> D:'..resource.address..':'..arduinoValue..' (state='..targetLevel..')', false)
  end
end

-- Execute LED Dimmer commands
local function executeLedDimmerCommand(command, resource, commandArgs)
  if command == "SET" then
    local level = commandArgs['LEVEL']
    sendDeviceCommand(resource.address, level)
    Trace('LedDimmer command: D:'..resource.address..':'..level, false)
  end
end

-- Execute Shade (Servo) commands
local function executeShadeCommand(command, resource, commandArgs)
  if command == "SET" then
    local level = commandArgs['LEVEL']
    local percentageStr = string.format("P%03d", level)
    sendDeviceCommand(resource.address, percentageStr)
    Trace('Servo SET: D:'..resource.address..':'..percentageStr, false)
  elseif command == "RAISE" then
    sendDeviceCommand(resource.address, 'P100')
    Trace('Servo RAISE: D:'..resource.address..':P100', false)
  elseif command == "LOWER" then
    sendDeviceCommand(resource.address, 'P000')
    Trace('Servo LOWER: D:'..resource.address..':P000', false)
  elseif command == "STOP" then
    channel.write('?:'..resource.address..'\r\n')
    Trace('Servo STOP (query): ?:'..resource.address, false)
  end
end

-- Main command execution dispatcher
function executeCommand(command, resource, commandArgs)
  Trace('executeCommand: '..command..' for '..resource.typeId, true)

  if resource.typeId == 'GPIO' then
    executeGpioCommand(command, resource, commandArgs)
  elseif resource.typeId == 'Light' then
    executeLightCommand(command, resource, commandArgs)
  elseif resource.typeId == 'LedDimmer' then
    executeLedDimmerCommand(command, resource, commandArgs)
  elseif resource.typeId == 'shade' then
    executeShadeCommand(command, resource, commandArgs)
  elseif resource.typeId == 'BUTTON' then
    fireEvent(command, "BUTTON", resource.address)
  elseif resource.typeId == 'ALARM_SENSOR' then
    -- ALARM_SENSOR is read-only, no commands to execute
    Trace('ALARM_SENSOR is read-only', false)
  end
end



-- Parse message into components
local function parseMessage(msg)
  return {
    command = msg:sub(CMD_POS, CMD_POS),
    address = msg:sub(ADDRESS_START, ADDRESS_END),
    payload = msg:sub(STATE_START)
  }
end

-- Get all possible BLI resource types for an Arduino device type
local function getPossibleResourceTypes(deviceType)
  if deviceType == "Button" then
    return {"BUTTON", "GPIO", "ALARM_SENSOR", "ALARM_ZONE"}
  elseif deviceType == "Output" then
    return {"Light", "GPIO"}
  elseif deviceType == "Servo" then
    return {"shade"}
  elseif deviceType == "LedDimmer" then
    return {"LedDimmer"}
  else
    return {"BUTTON"}  -- Default fallback
  end
end

-- Handle resource discovery message (R:address:type)
local function handleDiscoveryMessage(parsed)
  -- Trim whitespace from device type
  local deviceType = parsed.payload:match("^%s*(.-)%s*$")
  local possibleTypes = getPossibleResourceTypes(deviceType)

  Trace("Discovery: deviceType='" .. deviceType .. "' at " .. parsed.address .. " -> types: " .. table.concat(possibleTypes, ", "), false)

  -- Add a discovered resource for each possible type
  for _, resourceType in ipairs(possibleTypes) do
    local discRes = {
      ["address"] = parsed.address,
      ["name"] = resourceType .. " " .. parsed.address,
      ["type"] = resourceType,
      ["description"] = "ArduinIO " .. deviceType .. " at pin " .. parsed.address .. " (as " .. resourceType .. ")",
      ["areaName"] = "",
      ["zoneName"] = ""
    }

    AddDiscoveredResource(discRes)
  end
end

-- Handle Output (Light) state update
local function handleOutputState(address, state)
  -- Inverted logic: Arduino "0" = ON (BLI 100), Arduino "1" = OFF (BLI 0)
  local level = (state == "0") and 100 or 0
  setResourceState("Light", address, {LEVEL=level})
end

-- Handle LED Dimmer state update
local function handleLedDimmerState(address, brightnessStr, msg)
  local brightness = tonumber(brightnessStr)
  if brightness then
    setResourceState("LedDimmer", address, {LEVEL=brightness})
    Trace("LedDimmer: " .. address .. " = " .. brightness, false)
  else
    Error("Invalid LED dimmer brightness: " .. msg)
  end
end

-- Handle Servo (Shade) state update
local function handleServoState(address, stateStr, msg)
  local colonPos = stateStr:find(":")
  if not colonPos then
    Error("Invalid servo state format: " .. msg)
    return
  end

  local percentageStr = stateStr:sub(colonPos + 1, colonPos + 3)
  local percentage = tonumber(percentageStr)

  if percentage then
    setResourceState("shade", address, {LEVEL=percentage})
    Trace("Servo: " .. address .. " = " .. percentage .. "%", false)
  else
    Error("Invalid servo percentage: " .. msg)
  end
end

-- Handle GPIO state update
local function handleGpioState(address, state)
  -- GPIO state on Output hardware (inverted logic):
  -- Arduino "0" = ON = BLI STATE 1
  -- Arduino "1" = OFF = BLI STATE 0
  local stateValue = (state == "0") and 1 or 0
  setResourceState("GPIO", address, {STATE=stateValue})
  Trace("GPIO: " .. address .. " = " .. stateValue, false)
end

-- Handle ALARM_SENSOR state update
local function handleAlarmSensorState(address, eventCode)
  -- ALARM_SENSOR receives button events and maps them to sensor state
  -- STATE=0: non-active (normal, no detection)
  -- STATE=1: active (detecting, triggered)
  -- Event "1" (RELEASE) → STATE=0 (non-active)
  -- Events "0" (PRESS), "4" (HOLD), "5" (REPEAT) → STATE=1 (active/detecting)
  local stateValue
  if eventCode == BTN_RELEASE then
    stateValue = 0  -- Non-active (sensor normal, no detection)
  else
    stateValue = 1  -- Active (sensor detecting/triggered)
  end
  setResourceState("ALARM_SENSOR", address, {STATE=stateValue})
  Trace("ALARM_SENSOR: " .. address .. " event=" .. eventCode .. " -> STATE=" .. stateValue, false)
end

-- Handle ALARM_ZONE state update
local function handleAlarmZoneState(address, eventCode)
  -- ALARM_ZONE receives button events and maps them to zone states
  -- OPEN: true when zone is open (not ready to arm), false when closed (ready)
  -- ALARM: true when alarm triggered, false when normal
  -- Event "1" (RELEASE) → OPEN=false, ALARM=false (zone closed, no alarm)
  -- Events "0" (PRESS), "4" (HOLD), "5" (REPEAT) → OPEN=true, ALARM=true (zone open, alarm)
  local openState, alarmState
  if eventCode == BTN_RELEASE then
    openState = false  -- Zone closed (ready to arm)
    alarmState = false -- No alarm
  else
    openState = true   -- Zone open (not ready to arm)
    alarmState = true  -- Alarm triggered
  end
  setResourceState("ALARM_ZONE", address, {OPEN=openState, ALARM=alarmState})
  Trace("ALARM_ZONE: " .. address .. " event=" .. eventCode .. " -> OPEN=" .. tostring(openState) .. " ALARM=" .. tostring(alarmState), false)
end

-- Handle Button event
local function handleButtonEvent(address, eventCode)
  if eventCode == BTN_PRESS then
    fireEvent("PRESS", "BUTTON", address)
  elseif eventCode == BTN_RELEASE then
    fireEvent("RELEASE", "BUTTON", address)
  elseif eventCode == BTN_HOLD then
    fireEvent("HOLD", "BUTTON", address)
  end
end

-- Process state and event messages (! or S commands)
local function processStateOrEventMessage(parsed, msg)
  local address = parsed.address
  local command = parsed.command

  if isGpioState(command, address) then
    local state = parsed.payload:sub(1, 1)
    handleGpioState(address, state)

  elseif isAlarmSensorState(command, address) then
    local state = parsed.payload:sub(1, 1)
    handleAlarmSensorState(address, state)

  elseif isAlarmZoneState(command, address) then
    local state = parsed.payload:sub(1, 1)
    handleAlarmZoneState(address, state)

  elseif isOutputState(command, address) then
    local state = parsed.payload:sub(1, 1)
    handleOutputState(address, state)

  elseif isLedDimmerState(command, address) then
    handleLedDimmerState(address, parsed.payload, msg)

  elseif isServoState(command, address) then
    handleServoState(address, parsed.payload, msg)

  elseif isButtonEvent(command, address) then
    local eventCode = parsed.payload:sub(1, 1)
    handleButtonEvent(address, eventCode)

  else
    -- Fallback: treat as button press if state is "0"
    local state = parsed.payload:sub(1, 1)
    if state == BTN_PRESS then
      fireEvent("PRESS", "BUTTON", address)
    end
    Error("Unknown telegram: " .. msg)
  end
end

-- Main message processing function
local function processMessage(msg)
  if #msg <= MSG_MIN_LENGTH then
    Error("Message too short: " .. msg)
    return
  end

  Trace("Processing: " .. msg, true)
  local parsed = parseMessage(msg)

  -- Handle discovery messages
  if parsed.command == CMD_RESOURCE and discoveryMode then
    handleDiscoveryMessage(parsed)
    return
  end

  -- Handle state and event messages
  if isStateOrEventCommand(parsed.command) then
    processStateOrEventMessage(parsed, msg)
  end
end

-- Initialize connection to Arduino
local function initializeConnection()
  if not channel.status() then
    return false
  end

  driver.setConnecting()
  sleep(2) -- Wait for Arduino to be ready
  channel.write('?:ALL\r\n')
  driver.setOnline()
  return true
end

-- Read and process messages from channel
local function processChannelMessages()
  while channel.status() do
    local msgError, msg = channel.readUntil("\r\n")
    if msgError == CONST.OK then
      processMessage(msg)
    end
  end
end

-- Handle connection failure
local function handleConnectionFailure()
  discoveryMode = false
  channel.retry("Connection failed, retrying in 10 seconds", 10)
  driver.setError()
  return CONST.HW_ERROR
end

-- Main process loop
function process()
  Trace("process starting")

  if not initializeConnection() then
    return handleConnectionFailure()
  end

  processChannelMessages()

  return handleConnectionFailure()
end

-- Request Resources Function
-- Called by BeoLiving Intelligence to discover all devices connected to the Arduino
-- Sends ?:LIST command and lets the process loop handle the R:address:type responses
-- Returns: (bool success, string message)
function requestResources()
  Trace("requestResources: Starting resource discovery", false)

  -- Check if channel is connected
  if not channel.status() then
    return false, "Channel not connected. Please check your connection settings."
  end

  -- Enable discovery mode so processMessage handles R: responses
  discoveryMode = true

  -- Send LIST command to Arduino
  channel.write('?:LIST\r\n')
  Trace("requestResources: Sent ?:LIST command", false)

  -- Let the process loop handle the responses
  -- Discovery mode will be disabled when process completes or on next call
  return true, "Discovery command sent. Resources will be added as they are received."
end




