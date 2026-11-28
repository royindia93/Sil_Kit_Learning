# bus_frame_bridge

Receives frames from any bus on SIL Kit (through **connectors**) and publishes them as one neutral
`BusFrame` message. The component code (`component.h/.cpp`) contains no Ethernet, CAN or SIL Kit details.

## Parameters

| Name | Default | Meaning |
|---|---|---|
| `Activate_Info_Logs` | `false` | Extra log lines |
| `Registry_Uri` | `silkit://localhost:8500` | SIL Kit registry address |
| `Channels` | `ETHERNET:ETH1;CAN:CAN1` | Which buses to receive: `TYPE:network` pairs. Each type needs a connector. |
| `Participant_Config` | `config/participant.yaml` | SIL Kit participant configuration |
| `VirtualTime_Step_us` | `1000` | Virtual time step; 0 = no time sync (frame timestamps become 0) |
| `Id_Filter` | `0` | 0 = forward all; otherwise only frames with this id (EtherType or CAN id) |

## Inputs / outputs

| Port | Type | |
|---|---|---|
| `i_BusFrame` ("BusFrame") | `sBusFrame` | From the connectors via `cSilKitEndpoint` |
| `o_BusFrame` ("BusFrameOut") | `sBusFrame` | To ROS2 topic `/silkit/bus_frames` (see launch file) |

## Frameworks

- `frameworks/ROS2`: `cROSnode` (written, not yet compiled against ROS2).
- `frameworks/ADTF`: dummy.

`test/`, `utilities/`, `CMakeLists.txt` and `unittest.cpp` from `template_component` are not added yet;
they should be copied from your template so they match the real build.
