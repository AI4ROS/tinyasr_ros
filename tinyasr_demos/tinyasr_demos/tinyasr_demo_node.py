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
from rclpy.node import Node
from rclpy.action import ActionClient
from tinyasr_msgs.action import STT


class TinyASRDemoNode(Node):

    def __init__(self) -> None:
        super().__init__("tinyasr_demo_node")

        self._action_client = ActionClient(self, STT, "/tinyasr/listen")

    def listen(self) -> None:

        goal = STT.Goal()

        self._action_client.wait_for_server()
        send_goal_future = self._action_client.send_goal_async(goal)

        rclpy.spin_until_future_complete(self, send_goal_future)
        get_result_future = send_goal_future.result().get_result_async()
        self.get_logger().info("SPEAK")

        rclpy.spin_until_future_complete(self, get_result_future)
        result: STT.Result = get_result_future.result().result
        self.get_logger().info(f"I hear: {result.transcription.text}")
        self.get_logger().info(f"Audio time: {result.transcription.audio_time}")
        self.get_logger().info(
            f"Transcription time: {result.transcription.transcription_time}"
        )


def main():

    rclpy.init()
    node = TinyASRDemoNode()
    node.listen()
    rclpy.shutdown()


if __name__ == "__main__":
    main()
