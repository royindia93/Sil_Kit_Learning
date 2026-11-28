# Start the bridge node; lifecycle_node_manager configures and activates it as usual.
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    return LaunchDescription([
        Node(
            package='bus_frame_bridge',
            executable='bus_frame_bridge',
            name='bus_frame_bridge',
            parameters=[{
                'Activate_Info_Logs': True,
                'Registry_Uri': 'silkit://localhost:8500',
                'Channels': 'ETHERNET:ETH1;CAN:CAN1',   # add or remove buses here, no code change
                'Participant_Config': '',
                'VirtualTime_Step_us': 1000,
                'Id_Filter': 0,                         # 0 = all; e.g. 0x88B5 (EtherType) or 0x123 (CAN id)
            }],
            remappings=[('BusFrameOut', '/silkit/bus_frames')],
        ),
    ])
