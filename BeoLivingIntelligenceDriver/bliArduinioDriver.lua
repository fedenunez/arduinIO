driver_label = "ArduinIO"
driver_help= "Driver for ArduinIO Devices: Buttons, Outputs, Servos, and LED Dimmers"
driver_has_resource_test= true
driver_load_system_help = "Loads all available buttons, outputs, servos, and LED dimmers from the ArduinIO controller."

driver_channels= {
  rs232( "RS232", "rs232", "RS232 channel", "Direct connection through RS232",{
      enumArgument("baudRate", {  9600, 38400, 115200}, 9600, {hidden = "true", transient= "true"}),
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
  },
  ["Light"]= {
    standardResourceType= "DIMMER",
    address= stringArgumentRegEx("address", "001", "[0-9][0-9][0-9]"),
    commands= {
      SET= {
        context_help= "Set the dimmer level.",
        arguments= { numericArgument("LEVEL", 0, 0, 100,
        { context_help= "The level of the dimmer (percentage)" } )          }},
      ["_SYNC"] = {}
    },
    states= {  numericArgument("LEVEL", 0, 0, 100) }
  },
  ["LedDimmer"]= {
    standardResourceType= "DIMMER",
    address= stringArgumentRegEx("address", "001", "[0-9][0-9][0-9]"),
    commands= {
      SET= {
        context_help= "Set the LED brightness.",
        arguments= { numericArgument("LEVEL", 0, 0, 100,
        { context_help= "The brightness level (percentage, 0=off, 100=full)" } )          }},
      ["_SYNC"] = {}
    },
    states= {  numericArgument("LEVEL", 0, 0, 100) }
  },
  ["shade"]= {
    standardResourceType= "SHADE",
    address= stringArgumentRegEx("address", "001", "[0-9][0-9][0-9]"),
    commands= {
      SET= {
        context_help= "Set the shade position.",
        arguments= { numericArgument("LEVEL", 0, 0, 100,
        { context_help= "The position of the shade (percentage, 0=closed, 100=open)" } )          }},
      ["_SYNC"] = {}
    },
    states= {  numericArgument("LEVEL", 0, 0, 100) }
  }
}

local function isAButtonEvent(command,address)
  return (command == "!" and readResource("BUTTON", address))
end

local function isOutputState(command,address)
  return (command == "!" or command == "S") and readResource("Light", address)
end

local function isServoState(command,address)
  return (command == "!" or command == "S") and readResource("shade", address)
end

local function isLedDimmerState(command,address)
  return (command == "!" or command == "S") and readResource("LedDimmer", address)
end 


function executeCommand(command, resource, commandArgs)
  Trace('call to executeCommand',true)
  if resource.typeId == 'Light' then
    if command == "SET" then
      local level = commandArgs['LEVEL']
      local currentLevel = resource.states['LEVEL']
      if level < (currentLevel - 5) or level == 0 then
        channel.write('D:'..resource.address..':1\r\n')
      else
        channel.write('D:'..resource.address..':0\r\n')
      end
    elseif command == '_SYNC' then
      channel.write('?:ALL\r\n')
    end

  elseif resource.typeId == 'LedDimmer' then
    if command == "SET" then
      local level = commandArgs['LEVEL']
      -- Send brightness directly to Arduino (0-100)
      channel.write('D:'..resource.address..':'..level..'\r\n')
      Trace('LedDimmer command: D:'..resource.address..':'..level, false)
    elseif command == '_SYNC' then
      channel.write('?:ALL\r\n')
    end

  elseif resource.typeId == 'shade' then
    if command == "SET" then
      local level = commandArgs['LEVEL']
      -- Send percentage directly to Arduino (format: P050 for 50%)
      local percentageStr = string.format("P%03d", level)
      channel.write('D:'..resource.address..':'..percentageStr..'\r\n')
      Trace('Servo command: D:'..resource.address..':'..percentageStr, false)
    elseif command == '_SYNC' then
      channel.write('?:ALL\r\n')
    end

  elseif resource.typeId == 'BUTTON' then
    fireEvent( command, "BUTTON", resource.address )
  end
end



local function processMessage(msg)
  if (#msg > 6) then
    Trace("Processing message: " .. msg, true)
    local command= msg:sub(1,1)
    if command == "!" or command == "S" then
      local address= msg:sub(3,5)
      --        Trace("Processing command: " .. command .." for address: " .. address, true)

      if isOutputState(command, address) then
        local state = msg:sub(7,7)
        --           Trace("Processing command: " .. command .." for address: " .. address  .. " state: " .. state, true)

        if state == "0" then
          setResourceState("Light",address, {LEVEL=100})
        else
          setResourceState("Light",address, {LEVEL=0})
        end

      elseif isLedDimmerState(command, address) then
        -- LedDimmer state format is just the brightness percentage (0-100)
        local brightnessStr = msg:sub(7)  -- Get everything after "S:NNN:" or "!:NNN:"
        local brightness = tonumber(brightnessStr)

        if brightness then
          setResourceState("LedDimmer", address, {LEVEL=brightness})
          Trace("LedDimmer state: " .. address .. " brightness=" .. brightness, false)
        else
          Error("Invalid LED dimmer brightness in message: " .. msg)
        end

      elseif isServoState(command, address) then
        -- Servo state format is "angle:percentage" (e.g., "090:050" for 90° = 50%)
        local stateStr = msg:sub(7)  -- Get everything after "S:NNN:" or "!:NNN:"
        local colonPos = stateStr:find(":")

        if colonPos then
          -- Extract percentage (after colon)
          local percentageStr = stateStr:sub(colonPos + 1, colonPos + 3)
          local percentage = tonumber(percentageStr)

          if percentage then
            setResourceState("shade", address, {LEVEL=percentage})
            Trace("Servo state: " .. address .. " percentage=" .. percentage, false)
          else
            Error("Invalid servo percentage in message: " .. msg)
          end
        else
          Error("Invalid servo state format in message: " .. msg)
        end

      elseif isAButtonEvent(command, address) then
        local state = msg:sub(7,7)
        --           Trace("Processing message for button: " .. address .. " state: " .. state, true)

        if (state == "0") then
          fireEvent( "PRESS", "BUTTON", address )
        elseif state == "1" then
          fireEvent( "RELEASE", "BUTTON", address )
        elseif state == "4" then
          fireEvent( "HOLD", "BUTTON", address )
        end

      else
        --    setResourceState("Light",address, {LEVEL=100})
        local state = msg:sub(7,7)
        if (state == "0") then
          fireEvent( "PRESS", "BUTTON", address )
        end
        Error("Ignoring unknow telegram:" .. msg)
      end
    end
  else
    Error("Ignoring telegram because it is to short:" .. msg)
  end
end

function process()
  Trace("process starting" )

  if channel.status() then
    driver.setConnecting()
  end
  if channel.status() then
    sleep(2) -- wait for arduino to be ready
    channel.write('?:ALL\r\n')
    driver.setOnline()
  end
  while channel.status() do
    local msgError, msg = channel.readUntil("\r\n")
    if msgError == CONST.OK then
      processMessage(msg)
    end
  end
  channel.retry("Connection failed, retrying in 10 seconds", 10)
  driver.setError()
  return CONST.HW_ERROR
end

-- Request Resources Function
-- Called by BeoLiving Intelligence to discover all devices connected to the Arduino
-- Sends ?:LIST command and parses R:address:type responses
-- Returns: (bool success, int count) or (bool false, string error_message)
function requestResources()
  Trace("requestResources: Starting resource discovery", false)

  -- Check if channel is connected
  if not channel.status() then
    return false, "Channel not connected. Please check your connection settings."
  end

  -- Send LIST command to Arduino
  channel.write('?:LIST\r\n')
  sleep(0.5) -- Give Arduino time to process

  local resourceCount = 0
  local timeout = 0
  local maxTimeout = 50 -- 5 seconds max (50 * 100ms)

  -- Read all resource responses
  while timeout < maxTimeout do
    local msgError, msg = channel.readUntil("\r\n")

    if msgError == CONST.OK then
      Trace("requestResources: Received message: " .. msg, false)

      -- Parse resource message format: R:address:type
      if msg:sub(1,2) == "R:" then
        local address = msg:sub(3,5)
        local deviceType = msg:sub(7)

        Trace("requestResources: Found device - Address: " .. address .. ", Type: " .. deviceType, false)

        -- Map Arduino device type to BeoLiving resource type
        local resourceType = "BUTTON" -- default
        if deviceType == "Output" then
          resourceType = "Light"
        elseif deviceType == "Button" then
          resourceType = "BUTTON"
        elseif deviceType == "Servo" then
          resourceType = "shade"
        elseif deviceType == "LedDimmer" then
          resourceType = "LedDimmer"
        end

        -- Create discovered resource entry
        local discRes = {
          ["address"] = address,
          ["name"] = deviceType .. " " .. address,
          ["type"] = resourceType,
          ["description"] = "ArduinIO " .. deviceType .. " at pin " .. address,
          ["areaName"] = "",
          ["zoneName"] = ""
        }

        AddDiscoveredResource(discRes)
        resourceCount = resourceCount + 1
      elseif msg:sub(1,2) == "E:" then
        -- Error message from Arduino
        Error("requestResources: Arduino error: " .. msg:sub(3), false)
        return false, "Arduino returned error: " .. msg:sub(3)
      end

      timeout = 0 -- Reset timeout on successful read
    else
      -- No more messages available
      sleep(0.1)
      timeout = timeout + 1
    end
  end

  if resourceCount == 0 then
    return false, "No resources discovered. Make sure your Arduino has devices configured."
  end

  Trace("requestResources: Successfully discovered " .. resourceCount .. " resources", false)
  return true, resourceCount
end




