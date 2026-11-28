# Example v2: bus-neutral bridge (Ethernet + CAN from SIL Kit to ROS2)

Version 1 (`silkit_eth_example/`) parsed Ethernet headers inside the component. That made the
component depend on one controller type. Version 2 moves every bus detail into **connectors**, so the
component only sees one neutral struct, `sBusFrame`.

```
SIL Kit network ETH1 --> cEthernetConnector ---\
                                                 >-- sBusFrame --> cSilKitEndpoint --> cROSnode --> i_BusFrame
SIL Kit network CAN1 --> cCanConnector --------/                                                     |
                                                                                     cComponent::processBusFrameInput()
                                                                                                     |
                               ROS2 topic /silkit/bus_frames <-- cROSnode::provideBusFrameFcn() <-- o_BusFrame
```

## Naming

| Word | Means | Code |
|---|---|---|
| **Simulation platform** | Any simulator that produces or consumes the data: VEOS, Synopsys, Silver, an FMU, a replay. | `ISimulationPlatform`, `cVeosPlatform`, `cSynopsysPlatform`, `makeSimulationPlatform()` in `components/sim_gateway/platforms/` |
| **Connector** | One kind of SIL Kit service: Ethernet, CAN, Pub/Sub, later LIN or FlexRay. Turns that bus's frames into `sBusFrame` and back. | `IBusConnector`, `cEthernetConnector`, `cCanConnector`, `cPubSubConnector`, `makeConnector()` in `core/frameworks/SILKIT/connectors/` |
| **Channel** | One named network or topic plus its connector type, set by the `Channels` parameter. | `"ETHERNET:ETH1;CAN:CAN1;PUBSUB:RadarObjects"` |
| **Lane** | One running instance of the bridge with its own channels. Lanes run in parallel. | `Participant_Name` = `Lane_radar` |
| **sBusFrame** | The one neutral frame every layer passes around. | `core/interfaces/BusFrame.h` |

## Parallel sensor lanes (camera, radar, vehicle bus at the same time)

An ADAS ECU takes camera, radar and lidar data **at the same time**, not one after the other.
VEOS does the same: in one simulation step it can put out CAN frames, Ethernet frames and
sensor data on Pub/Sub. The bridge handles this with **lanes**:

```
                       one SIL Kit simulation step (t = 37.259 s)
VEOS ── CameraObjects (Pub/Sub) ──> Lane_camera      (process 1) ──> /silkit/camera/frames
     ── RadarObjects  (Pub/Sub) ─┐
     ── ETH1          (Ethernet)─┴> Lane_radar       (process 2) ──> /silkit/radar/frames
     ── CAN1          (CAN)     ──> Lane_vehicle_bus (process 3) ──> /silkit/vehicle_bus/frames
```

- **A lane is one instance of `bus_frame_bridge`** with its own `Participant_Name` and `Channels`.
  No new component code: the same executable is started once per lane (see the launch file).
- **Lanes run in parallel.** Each one is its own process with its own SIL Kit participant, so the
  operating system runs them on different CPU cores. A slow camera lane does not delay the CAN lane.
- **Lanes stay in step.** With `VirtualTime_Step_us` set, SIL Kit lets no participant move past time *t*
  until every participant has finished time *t*. That is the "barrier" that keeps the run deterministic.
- **Inside one lane, frames are handled one at a time, in time order.** The component counts any frame
  that is older than the one before it (`out of order` in the log); a correct run shows 0.
- **Each lane has its own filter and its own output topic**, so CAN and Ethernet are no longer mixed.

Why not threads inside one component? It would work, but then the component must lock its data,
and the order of frames between threads changes from run to run. Separate lanes give the same
speed-up with no locks, and SIL Kit already provides the time barrier.

Tested here: three lanes plus the VEOS stub. All four inputs of each send moment arrived at the
same simulation time in their lanes (camera 3, radar 7, vehicle bus 3 frames; out of order 0 in each).

```bash
./console_check silkit://localhost:8500 "PUBSUB:CameraObjects"              0 6 1000 Lane_camera &
./console_check silkit://localhost:8500 "PUBSUB:RadarObjects;ETHERNET:ETH1" 0 6 1000 Lane_radar &
./console_check silkit://localhost:8500 "CAN:CAN1"                          0 6 1000 Lane_vehicle_bus &
./bus_test_sender silkit://localhost:8500 3 1000
```

### Big sensor data

`sBusFrame` holds up to 1522 bytes. Object lists (radar targets, camera objects) fit.
Raw camera images and lidar point clouds do not; `cPubSubConnector` cuts them and sets `flags = 1`.
For raw data, add a separate large message type and its own lane (next step, not done yet).

## What is independent of what

| The component does not know... | because this layer hides it | file |
|---|---|---|
| Ethernet / CAN / LIN details (headers, CAN flags) | bus connectors (one class per controller type) | `core/frameworks/SILKIT/connectors/EthernetConnector.h`, `CanConnector.h` |
| SIL Kit (participants, controllers, time sync) | `cSilKitEndpoint` + connectors | `core/frameworks/SILKIT/SilKit_Endpoint.h` |
| ROS2 / ADTF | framework node (`cROSnode`, ADTF filter) | `frameworks/ROS2/ROS2_node.*` |
| Which simulator (VEOS, Synopsys) | `sim_gateway` simulation platforms, using the same `sBusFrame` | `components/sim_gateway/platforms/` |

The neutral data type lives in `core/interfaces/BusFrame.h`, which includes nothing from SIL Kit, ROS2 or ADTF.

## Files changed from v1

| v1 | v2 |
|---|---|
| `components/silkit_eth_bridge` with `i_EthFrame`, Ethernet parsing in `component.cpp` | `components/bus_frame_bridge` with `i_BusFrame` / `o_BusFrame`, no bus code |
| `SilKit_Endpoint.h` with `addEthernetReceiver()` + CAN dummy | `addChannel(type, network, handler)` using a factory |
| (none) | `core/interfaces/BusFrame.h`, `IBusConnector.h`, `EthernetConnector.h`, `CanConnector.h`, `ConnectorFactory.h` |
| `EthFrame.msg` | `BusFrame.msg` |
| parameters `Eth_Network_Name`, `EtherType_Filter`, `Enable_Can` | `Channels` (`"ETHERNET:ETH1;CAN:CAN1"`), `Id_Filter` |
| CAN: dummy | CAN: real (`cCanConnector`) |

Still dummies: the Synopsys platform, the ADTF wrapper, LIN and FlexRay connectors (the factory returns "not supported").

## Adding a new controller type later (e.g. LIN)

1. Write `cLinConnector : public IBusConnector` (create controller, convert each frame to `sBusFrame`).
2. Add one line to `makeConnector()` in `ConnectorFactory.h`.
3. Add `LIN:LIN1` to the `Channels` parameter. No change in `component.*` or `ROS2_node.*`.

## Tested here (without ROS2)

Built against SIL Kit 5.0.x and run with `tools/console_check` + `tools/bus_test_sender`:

```
[out] t=1478623000000 ns  ETHERNET ETH1  id=0x88b5  flags=0   payload=46 bytes
[out] t=1478673000000 ns  CAN CAN1       id=0x123   flags=0   payload=8 bytes
[out] t=1478723000000 ns  ETHERNET ETH1  id=0x88b5  flags=42  payload=42 bytes   (VLAN 42)
...
WARN  [Bus_Frame_Bridge] Received ETHERNET 4, CAN 3; forwarded 7, filtered 0
```

With `Id_Filter = 0x123` only the CAN frames passed (forwarded 2, filtered 3). `Channels = "LIN:LIN1"` fails
`init()` with "Channel 'LIN1' (LIN) is not supported". The ROS2 node was **not compiled** (no ROS2 here);
`standin_core/` replaces the real FE_SiL_Core headers for the test only.

## Run it

```bash
sil-kit-registry --listen-uri silkit://localhost:8500
./console_check   silkit://localhost:8500 "ETHERNET:ETH1;CAN:CAN1" 0 6 1000
./bus_test_sender silkit://localhost:8500 3 1000
```
Build the tools as in v1 (`cmake -S tools/<tool> -B build/<tool> -DSilKit_DIR=<silkit-install>/lib/cmake/SilKit`).
