# Start the bridge node. Your lifecycle_node_manager then configures and activates it,
# as for every other FE_SiL_Core node.
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    return LaunchDescription([
        Node(
            package='silkit_eth_bridge',
            executable='silkit_eth_bridge',
            name='silkit_eth_bridge',
            parameters=[{
                'Activate_Info_Logs': True,
                'Registry_Uri': 'silkit://localhost:8500',
                'Eth_Network_Name': 'ETH1',
                'Participant_Config': '',       # empty = SIL Kit defaults
                'EtherType_Filter': 0,          # 0 = forward every EtherType
                'VirtualTime_Step_us': 1000,    # 1 ms SIL Kit step; 0 = no virtual time (timestamps 0)
                'Enable_Can': False,            # dummy for now
            }],
            # The component publishes on "EthPayload"; give it a clearer system name.
            remappings=[('EthPayload', '/silkit/eth1/frames')],
        ),
    ])
