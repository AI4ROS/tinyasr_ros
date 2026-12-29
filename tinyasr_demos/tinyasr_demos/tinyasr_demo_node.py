#!/usr/bin/env python3

# Copyright (c) 2023 Miguel Ángel González Santamarta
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

import rclpy
from action_msgs.msg import GoalStatus
from audio_common_msgs.action import STT
from rclpy.action import ActionClient
from rclpy.node import Node


class TinyASRDemoNode(Node):

    def __init__(self) -> None:
        super().__init__("tinyasr_demo_node")

        self._action_client = ActionClient(self, STT, "/tinyasr/listen")

    def listen(self) -> bool:

        goal = STT.Goal()

        if not self._action_client.wait_for_server(timeout_sec=10.0):
            self.get_logger().error("TinyASR action server is not available")
            return False

        send_goal_future = self._action_client.send_goal_async(goal)
        rclpy.spin_until_future_complete(self, send_goal_future, timeout_sec=10.0)
        if not send_goal_future.done():
            self.get_logger().error("Timed out sending goal")
            return False

        goal_handle = send_goal_future.result()
        if goal_handle is None or not goal_handle.accepted:
            self.get_logger().error("Goal was rejected")
            return False

        self.get_logger().info("SPEAK")

        get_result_future = goal_handle.get_result_async()
        rclpy.spin_until_future_complete(self, get_result_future, timeout_sec=60.0)
        if not get_result_future.done():
            self.get_logger().error("Timed out waiting for transcription")
            goal_handle.cancel_goal_async()
            return False

        response = get_result_future.result()
        if response is None:
            self.get_logger().error("No result received")
            return False
        if response.status != GoalStatus.STATUS_SUCCEEDED:
            self.get_logger().error(f"Goal finished with status {response.status}")
            return False

        result: STT.Result = response.result
        self.get_logger().info(f"I hear: {result.transcription.text}")
        self.get_logger().info(f"Audio time: {result.transcription.audio_time}")
        self.get_logger().info(
            f"Transcription time: {result.transcription.transcription_time}"
        )
        self.get_logger().info(f"Language: {result.transcription.language}")
        return True


def main():

    rclpy.init()
    node = TinyASRDemoNode()
    try:
        node.listen()
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == "__main__":
    main()
