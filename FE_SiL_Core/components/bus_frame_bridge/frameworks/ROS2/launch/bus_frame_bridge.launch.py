# Parallel sensor lanes: the SAME bridge executable started three times, one per lane.
# Each lane is its own process and its own SIL Kit participant, so the lanes run in parallel.
# SIL Kit virtual time (VirtualTime_Step_us) keeps all lanes in step with VEOS.
# lifecycle_node_manager configures and activates each node as usual.
from launch import LaunchDescription
from launch_ros.actions import Node

COMMON = {
    'Activate_Info_Logs': False,
    'Registry_Uri': 'silkit://localhost:8500',
    'Participant_Config': '',
    'VirtualTime_Step_us': 1000,     # all lanes MUST use virtual time to stay deterministic
    'Id_Filter': 0,                  # per lane now, e.g. 0x123 only on the vehicle-bus lane
}

# lane name -> (SIL Kit channels, ROS2 output topic)
LANES = {
    'camera':      ('PUBSUB:CameraObjects',   '/silkit/camera/frames'),
    'radar':       ('PUBSUB:RadarObjects;ETHERNET:ETH1', '/silkit/radar/frames'),
    'vehicle_bus': ('CAN:CAN1',               '/silkit/vehicle_bus/frames'),
}


def generate_launch_description():
    nodes = []
    for lane, (channels, topic) in LANES.items():
        params = dict(COMMON)
        params['Participant_Name'] = 'Lane_' + lane      # must be unique in SIL Kit
        params['Channels'] = channels                     # add or move channels here, no code change
        nodes.append(Node(
            package='bus_frame_bridge',
            executable='bus_frame_bridge',
            name='bus_frame_bridge_' + lane,
            parameters=[params],
            remappings=[('BusFrameOut', topic)],
        ))
    return LaunchDescription(nodes)
