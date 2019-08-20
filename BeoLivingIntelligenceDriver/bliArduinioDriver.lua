driver_label = "ArduinIO"
driver_help= "Driver for ArduinIO Devices"


driver_channels= {
  rs232( "RS232", "rs232", "RS232 channel", "Direct connection through RS232",{
      enumArgument("baudRate", {  38400, 115200}, 38400, {hidden = "true", transient= "true"}),
      enumArgument("fcMode", {"None"}, "None", {hidden = "true", transient= "true"}),
    }
    ),
  TCP(2001, "192.168.1.10", "Ethernet", "TCP channel help")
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
  }
}

local function isAButtonEvent(command,address)
  return (command == "!" and readResource("BUTTON", address))
end 

local function isOutputState(command,address)
  return (command == "!" or command == "S") and readResource("Light", address)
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




