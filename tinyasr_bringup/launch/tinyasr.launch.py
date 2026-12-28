# Copyright (c) 2026 Miguel Ángel González Santamarta
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

import os
from launch_ros.actions import Node
from launch import LaunchDescription
from launch.conditions import IfCondition, UnlessCondition
from launch.substitutions import LaunchConfiguration, PythonExpression
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from ament_index_python.packages import get_package_share_directory


def generate_launch_description():

    config_dir = os.path.join(get_package_share_directory("tinyasr_bringup"), "config")
    silero_config_dir = os.path.join(
        get_package_share_directory("silero_vad_bringup"), "config"
    )

    stream_cmd = DeclareLaunchArgument(
        "stream",
        default_value="False",
        description="Whether to launch stream or server node",
    )

    silero_vad_enabled_cmd = DeclareLaunchArgument(
        "silero_vad_enabled",
        default_value=PythonExpression(
            [
                "'True' if str('",
                LaunchConfiguration("stream"),
                "').lower() in ('true', '1') else 'False'",
            ]
        ),
        description="Whether to enable SileroVAD on startup (defaults to 'stream')",
    )

    vad_audio_topic_cmd = DeclareLaunchArgument(
        "vad_audio_topic",
        default_value="/audio/in",
        description="Audio topic consumed by Silero VAD",
    )

    tinyasr_params_file_cmd = DeclareLaunchArgument(
        "tinyasr_params_file",
        default_value=os.path.join(config_dir, "tinyasr.yaml"),
        description="Path to the tinyasr node parameters file",
    )

    silero_vad_params_file_cmd = DeclareLaunchArgument(
        "silero_vad_params_file",
        default_value=os.path.join(silero_config_dir, "silero_vad.yaml"),
        description="Path to the Silero VAD node parameters file",
    )

    audio_capturer_params_file_cmd = DeclareLaunchArgument(
        "audio_capturer_params_file",
        default_value=os.path.join(config_dir, "audio_capturer.yaml"),
        description="Path to the audio capturer node parameters file",
    )

    launch_audio_capturer_cmd = DeclareLaunchArgument(
        "launch_audio_capturer",
        default_value="True",
        description="Whether to launch the audio capturer node",
    )

    return LaunchDescription(
        [
            stream_cmd,
            silero_vad_enabled_cmd,
            vad_audio_topic_cmd,
            tinyasr_params_file_cmd,
            silero_vad_params_file_cmd,
            audio_capturer_params_file_cmd,
            launch_audio_capturer_cmd,
            Node(
                package="tinyasr_ros",
                executable="tinyasr_server_node",
                name="tinyasr_node",
                namespace="tinyasr",
                parameters=[LaunchConfiguration("tinyasr_params_file")],
                condition=UnlessCondition(LaunchConfiguration("stream")),
            ),
            Node(
                package="tinyasr_ros",
                executable="tinyasr_node",
                name="tinyasr_node",
                namespace="tinyasr",
                parameters=[LaunchConfiguration("tinyasr_params_file")],
                condition=IfCondition(LaunchConfiguration("stream")),
            ),
            IncludeLaunchDescription(
                PythonLaunchDescriptionSource(
                    os.path.join(
                        get_package_share_directory("silero_vad_bringup"),
                        "launch",
                        "silero-vad.launch.py",
                    )
                ),
                launch_arguments={
                    "namespace": "tinyasr",
                    "silero_vad_params_file": LaunchConfiguration(
                        "silero_vad_params_file"
                    ),
                    "silero_vad_enabled": LaunchConfiguration("silero_vad_enabled"),
                    "vad_audio_topic": LaunchConfiguration("vad_audio_topic"),
                }.items(),
            ),
            Node(
                package="audio_common",
                executable="audio_capturer_node",
                name="capturer_node",
                namespace="audio",
                parameters=[LaunchConfiguration("audio_capturer_params_file")],
                remappings=[("audio", "in")],
                condition=IfCondition(LaunchConfiguration("launch_audio_capturer")),
            ),
        ]
    )
