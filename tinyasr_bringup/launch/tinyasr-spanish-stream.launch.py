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
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration
from ament_index_python.packages import get_package_share_directory


def generate_launch_description():

    config_dir = os.path.join(get_package_share_directory("tinyasr_bringup"), "config")

    tinyasr_params_file_cmd = DeclareLaunchArgument(
        "tinyasr_params_file",
        default_value=os.path.join(config_dir, "tinyasr_spanish_stream.yaml"),
        description="Path to the tinyasr node parameters file",
    )

    launch_audio_capturer_cmd = DeclareLaunchArgument(
        "launch_audio_capturer",
        default_value="True",
        description="Whether to launch the audio capturer node",
    )

    return LaunchDescription(
        [
            tinyasr_params_file_cmd,
            launch_audio_capturer_cmd,
            IncludeLaunchDescription(
                PythonLaunchDescriptionSource(
                    os.path.join(
                        get_package_share_directory("tinyasr_bringup"),
                        "launch",
                        "tinyasr.launch.py",
                    )
                ),
                launch_arguments={
                    "stream": "True",
                    "tinyasr_params_file": LaunchConfiguration("tinyasr_params_file"),
                    "launch_audio_capturer": LaunchConfiguration("launch_audio_capturer"),
                }.items(),
            ),
        ]
    )
