# Example: Ethernet frame from SIL Kit to a ROS2 node (FE_SiL_Core style)

One FE_SiL_Core component, `silkit_eth_bridge`, receives Ethernet frames from the SIL Kit
network `ETH1`, takes each frame apart (MAC addresses, EtherType, VLAN, payload), and publishes
the result on a ROS2 topic.

```
VEOS / CANoe / eth_test_sender --(SIL Kit Ethernet, network ETH1)--> cSilKitEndpoint
   --> i_EthFrame --> cComponent::processEthFrameInput() --> o_EthPayload
   --> cROSnode::provideEthPayloadFcn() --> ROS2 topic "EthPayload" (remapped to /silkit/eth1/frames)
```

## Files

| Path | What it is | Status |
|---|---|---|
| `FE_SiL_Core/components/silkit_eth_bridge/component.h/.cpp` | `cComponent`: ports `p_`/`i_`/`o_`/`t_`, parsing logic. No SIL Kit, no ROS2. | Real, compiled and run |
| `FE_SiL_Core/core/frameworks/SILKIT/SilKit_Endpoint.h` | Reusable SIL Kit seat: connect, Ethernet receive, optional virtual time, start/stop | Real, compiled and run (CAN part is a dummy) |
| `FE_SiL_Core/components/silkit_eth_bridge/frameworks/ROS2/ROS2_node.h/.cpp` | `cROSnode`: feeds `i_EthFrame` from SIL Kit, publishes `o_EthPayload` | Real code, **not compiled** (no ROS2 here) |
| `.../frameworks/ROS2/CMakeLists.txt`, `package.xml`, `launch/` | ROS2 package files | Sketch: align with your existing ROS2 CMakeLists |
| `FE_SiL_Core/core/frameworks/ros2_interfaces/msg/EthFrame.msg` | New message for your existing `ros2_interfaces` package | Add to that package |
| `.../frameworks/ADTF/` | ADTF wrapper | **Dummy** |
| `FE_SiL_Core/components/sim_gateway/backends/SynopsysBackend.h` | Synopsys simulator backend | **Dummy** (all functions fail politely) |
| `tools/eth_test_sender/` | Plays VEOS: sends 5 test frames + 1 IPv4 frame on `ETH1` | Test tool |
| `tools/console_check/` | Runs the real component + SIL Kit code without ROS2, prints frames | Test tool |
| `standin_core/` | Minimal stand-ins for Core_Component.h etc., rebuilt from the notes | **Compile check only. Do not copy into FE_SiL_Core** |

## Parameters (launch file names)

| Parameter | Default | Meaning |
|---|---|---|
| `Activate_Info_Logs` | false | Show `log_info` lines |
| `Registry_Uri` | `silkit://localhost:8500` | Where `sil-kit-registry` runs |
| `Eth_Network_Name` | `ETH1` | Must match the sender's SIL Kit network name |
| `Participant_Config` | empty | Optional SIL Kit YAML (see `config/participant.yaml`) |
| `EtherType_Filter` | 0 | 0 = forward everything, e.g. `0x88B5` = only that type |
| `VirtualTime_Step_us` | 1000 | Join SIL Kit virtual time with this step; 0 = off (timestamps become 0) |
| `Enable_Can` | false | Dummy, only logs a warning |

## Try it without ROS2 (this is what was tested)

```bash
# 1. build SIL Kit once (from your SIL_KIT repo)
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSILKIT_BUILD_TESTS=OFF -DSILKIT_BUILD_DEMOS=OFF \
      -DCMAKE_INSTALL_PREFIX=$HOME/silkit-install
cmake --build build -j && cmake --install build

# 2. build the two tools
cmake -S tools/console_check   -B build/console_check   -DSilKit_DIR=$HOME/silkit-install/lib/cmake/SilKit && cmake --build build/console_check
cmake -S tools/eth_test_sender -B build/eth_test_sender -DSilKit_DIR=$HOME/silkit-install/lib/cmake/SilKit && cmake --build build/eth_test_sender

# 3. run (three terminals, in this order)
$HOME/silkit-install/bin/sil-kit-registry --listen-uri silkit://localhost:8500
./build/console_check/console_check   silkit://localhost:8500 ETH1 0x88B5 6 1000
./build/eth_test_sender/eth_test_sender silkit://localhost:8500 ETH1 5 1000
```

Output seen in the test run (virtual time 1 ms, filter 0x88B5):

```
[out] t=1570777000000 ns  EtherType=0x88b5  vlan=0   payload=46 bytes  "radar object 0"
[out] t=1570877000000 ns  EtherType=0x88b5  vlan=42  payload=42 bytes  "radar object 1"
...
WARN  [SilKit_Eth_Bridge] Frames received 6, forwarded 5, filtered 1
```

Frames are exactly 100 ms of simulation time apart. The large start time is because the
receiver ran alone (autonomous, virtual time) before the sender joined, so its clock had already
advanced. With a system controller and `Coordinated` mode, every run starts at t = 0.

## Use it in your ROS2 workspace

1. Copy `FE_SiL_Core/components/silkit_eth_bridge` and `FE_SiL_Core/core/frameworks/SILKIT` into your FE_SiL_Core tree.
2. Add `msg/EthFrame.msg` to `ros2_interfaces` (with `DEPENDENCIES std_msgs`).
3. Fix include paths in `frameworks/ROS2/CMakeLists.txt` to match your other components; pass `-DSilKit_DIR=...`.
4. `colcon build --packages-select ros2_interfaces silkit_eth_bridge`, then launch and let `lifecycle_node_manager` configure and activate the node.
5. `ros2 topic echo /silkit/eth1/frames` while the test sender (or VEOS) runs.

## Things to know

- Frames reach the component only while it is Active (ROS2 `on_activate`); earlier ones are dropped, as for every FE_SiL_Core input.
- SIL Kit calls the frame handler on its own thread; the component and the ROS2 `publish()` run there.
- With `VirtualTime_Step_us > 0` this node joins lock-step virtual time: the simulation cannot move faster than this node handles frames.
- Assumed from the notes, not seen in source: `getCoreQoS()`, `mapROS2parameterToParameter(p, this)` and `createServiceForCoreTrigger(this, t)` signatures, and the include paths in the ROS2 CMakeLists.
