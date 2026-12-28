# tinyasr_ros

This repository provides a set of ROS 2 packages to integrate [tinyasr](https://github.com/dkaraush/tinyasr) into ROS 2 using [audio_common](https://github.com/mgonzs13/audio_common). TinyASR is a lightweight, multilingual speech-to-text library with quantized INT4 models (75 languages). Like [whisper_ros](https://github.com/mgonzs13/whisper_ros), [silero-vad](https://github.com/snakers4/silero-vad) is used to perform VAD (Voice Activity Detection).

> **Implementation note:** tinyasr itself is a zero-dependency Rust library that uses its own `.tzf` model format. The ROS 2 `silero_vad_node` is the same ONNX Runtime based node used by `whisper_ros` and links `onnxruntime_vendor`; it performs the only VAD inference. `tinyasr_vendor` builds the upstream tinyasr Rust static library and applies a small patch adding `tinyasr_file_score`/`tinyasr_file_score_tokens` (decoding log-probability for automatic language selection), `tinyasr_file_set_external_vad` and `tinyasr_load_file_no_vad` (tinyasr does not load or run a VAD model; `silero_vad_node` is the only VAD).

## Table of Contents

1. [Packages](#packages)
2. [Installation](#installation)
3. [Usage](#usage)
4. [Interfaces](#interfaces)
5. [Params](#params)
6. [Models](#models)
7. [Demos](#demos)
8. [License](#license)

## Packages

| Package                | Description                                                                   |
| ---------------------- | ----------------------------------------------------------------------------- |
| `tinyasr_msgs`         | Messages, services and action definitions (STT, Transcription, SetInitPrompt) |
| `tinyasr_vendor`       | Builds and exports the tinyasr Rust static library and C headers              |
| `tinyasr_hfhub_vendor` | Hugging Face Hub C++ client vendor package                                    |
| `tinyasr_ros`          | `tinyasr_node`, `tinyasr_server_node` and `silero_vad_node`                   |
| `tinyasr_bringup`      | Launch files and parameter files                                              |
| `tinyasr_demos`        | Demo client node                                                              |

## Installation

The Rust toolchain (`cargo` and `rustc`, edition 2024 support) is required to build `tinyasr_vendor`. The Hugging Face client, ONNX Runtime and Silero VAD dependencies are resolved by `rosdep` from the ROS distribution (`tinyasr_hfhub_vendor`, `onnxruntime_vendor`, `portaudio19-dev`, `zlib`).

```shell
cd ~/ros2_ws/src
git clone https://github.com/AI4ROS/tinyasr_ros.git
cd ~/ros2_ws
vcs import src < src/tinyasr_ros/dependencies.repos
rosdep install --from-paths src --ignore-src -r -y
colcon build
```

The `tinyasr_vendor` package sparse-clones the pinned upstream tinyasr commit (the upstream repository also stores ~1.3 GiB of model files, which are intentionally not fetched). To build offline or against an existing checkout, point CMake at it:

```shell
colcon build --cmake-args -DTINYASR_SOURCE_DIR=/path/to/tinyasr-src
```

## Usage

Run Silero VAD and tinyasr for STT:

```shell
ros2 launch tinyasr_bringup tinyasr.launch.py
```

This launches the `tinyasr_server_node` (action mode) by default. To run the continuous stream node that publishes every VAD utterance on `/tinyasr/transcription`:

```shell
ros2 launch tinyasr_bringup tinyasr-stream.launch.py
```

This uses the automatic multilingual `tinyasr.yaml` configuration. For a Spanish-only stream with fixed language (faster, similar to the `whisper_ros` Spanish stream launch):

```shell
ros2 launch tinyasr_bringup tinyasr-spanish-stream.launch.py
```

The equivalent manual invocation is:

```shell
ros2 launch tinyasr_bringup tinyasr.launch.py stream:=True
```

On first use the models are downloaded from Hugging Face into `~/.cache/huggingface/hub`. The `.gz` files distributed on Hugging Face are decompressed next to the cached download before loading (`en-es-it-pt.tzf`, `silero_vad.onnx`, `tinypar.tpar`).

## Interfaces

All nodes are launched in the `tinyasr` namespace:

| Interface                    | Type                                 | Direction | Description                                             |
| ---------------------------- | ------------------------------------ | --------- | ------------------------------------------------------- |
| `/tinyasr/audio`             | `audio_common_msgs/msg/AudioStamped` | Sub       | Audio input consumed by `silero_vad_node`               |
| `/tinyasr/vad`               | `std_msgs/msg/Float32MultiArray`     | Pub/Sub   | Speech segments from Silero VAD to the ASR node         |
| `/tinyasr/enable_vad`        | `std_srvs/srv/SetBool`               | Service   | Enables/disables Silero VAD                             |
| `/tinyasr/transcription`     | `tinyasr_msgs/msg/Transcription`     | Pub       | Continuous transcription output of `tinyasr_node`       |
| `/tinyasr/listen`            | `tinyasr_msgs/action/STT`            | Action    | Listens for one utterance and returns its transcription |
| `/tinyasr/set_init_prompt`   | `tinyasr_msgs/srv/SetInitPrompt`     | Service   | Sets tinyasr context biasing text                       |
| `/tinyasr/reset_init_prompt` | `std_srvs/srv/Empty`                 | Service   | Clears tinyasr context biasing text                     |

`set_init_prompt` is mapped to tinyasr's raw-text context biasing (`title` source, using `transcription.context_score`).

## Params

### Model Parameters (`model.*`)

| Param            | Type     | Default                       | Description                                                                               |
| ---------------- | -------- | ----------------------------- | ----------------------------------------------------------------------------------------- |
| `model.repo`     | `string` | `"TelegramMessenger/TinyASR"` | Hugging Face repository for the recognizer model.                                         |
| `model.filename` | `string` | `"models/en-es-it-pt.tzf.gz"` | Recognizer filename in the repository.                                                    |
| `model.path`     | `string` | `""`                          | Local path to the uncompressed `.tzf` recognizer. If empty, downloaded from `model.repo`. |

### Paragraph Model Parameters (`para.*`)

| Param           | Type     | Default                       | Description                                                                                        |
| --------------- | -------- | ----------------------------- | -------------------------------------------------------------------------------------------------- |
| `para.repo`     | `string` | `"TelegramMessenger/TinyASR"` | Hugging Face repository for the optional tinypar paragraph model.                                  |
| `para.filename` | `string` | `"models/tinypar.tpar.gz"`    | tinypar filename in the repository. Set to `""` (with an empty `para.path`) to disable paragraphs. |
| `para.path`     | `string` | `""`                          | Local path to the uncompressed `.tpar` model. If empty, downloaded from `para.repo`.               |

### Transcription Parameters (`transcription.*`)

| Param                           | Type     | Default | Description                                                                                             |
| ------------------------------- | -------- | ------- | ------------------------------------------------------------------------------------------------------- |
| `transcription.language`        | `string` | `"en"`  | Language used when `detect_language` is `false`; also the fallback/tie-breaker in automatic mode.       |
| `transcription.detect_language` | `bool`   | `true`  | Automatically choose the language among the loaded model's languages using tinyasr decoding confidence. |
| `transcription.beam_size`       | `int32`  | `4`     | Beam width for the full-context decoding pass (`1` is greedy/fastest).                                  |
| `transcription.n_threads`       | `int32`  | `4`     | Number of threads for tinyasr. Use `-1` to auto-detect from hardware concurrency.                       |
| `transcription.initial_prompt`  | `string` | `""`    | Initial context biasing text passed to tinyasr.                                                         |
| `transcription.context_score`   | `float`  | `1.5`   | Context biasing score (`<= 0` uses tinyasr's default).                                                  |

The Silero VAD node keeps the same parameters as in `whisper_ros` (`enabled`, `model_repo`, `model_filename`, `model_path`, `sample_rate`, `frame_size_ms`, `threshold`, `min_silence_ms`, `speech_pad_ms`); see `tinyasr_bringup/config/silero_vad.yaml`. It is the only VAD model and the only VAD inference in the pipeline; tinyasr is loaded without a VAD model and treats each `/tinyasr/vad` segment as speech.

## Models

Models are hosted at [TelegramMessenger/TinyASR](https://huggingface.co/TelegramMessenger/TinyASR). The default model, `models/en-es-it-pt.tzf.gz`, recognizes English, Spanish, Italian and Portuguese. Other repository files cover different language groups (`en-ru-uk`, `fr-de`, `zh`, `ja`, etc.). tinyasr recognizes exactly one language per utterance. By default `transcription.detect_language` is `true`, so the node decodes with each language of the loaded model and keeps the most confident transcription; set it to `false` and choose one with `transcription.language` (for example `"es"`) to skip automatic selection and reduce latency.

## Demos

Send a goal action to listen:

```shell
ros2 action send_goal /tinyasr/listen tinyasr_msgs/action/STT "{}"
```

Or try the example client node:

```shell
ros2 run tinyasr_demos tinyasr_demo_node
```

## License

Copyright (c) 2026 Miguel Ángel González Santamarta.

This repository is released under the GNU General Public License v3.0 or later (see `LICENSE`). The upstream tinyasr library and model files are also GPL-3.0-or-later; see `tinyasr_vendor`'s installed upstream `LICENSE` and the [tinyasr repository](https://github.com/dkaraush/tinyasr). The copied Silero VAD node files retain their original MIT license. The bundled `huggingface-hub-cpp` third-party license is installed by `tinyasr_hfhub_vendor`.
