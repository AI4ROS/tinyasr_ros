# tinyasr_ros

This repository provides a set of ROS 2 packages to integrate [TinyASR](https://github.com/dkaraush/tinyasr) into ROS 2 using [audio_common](https://github.com/mgonzs13/audio_common). TinyASR is a lightweight, multilingual speech-to-text library with quantized INT4 models (75 languages). Like [whisper_ros](https://github.com/mgonzs13/whisper_ros), [silero-vad](https://github.com/snakers4/silero-vad) is used to perform VAD (Voice Activity Detection) through the external [silero_vad_ros](https://github.com/AI4ROS/silero_vad_ros) repository.

<div align="center">

[![License: GPL-3.0](https://img.shields.io/badge/GitHub-GPL--3.0-informational)](https://www.gnu.org/licenses/gpl-3.0.en.html) [![GitHub release](https://img.shields.io/github/release/AI4ROS/tinyasr_ros.svg)](https://github.com/AI4ROS/tinyasr_ros/releases) [![Code Size](https://img.shields.io/github/languages/code-size/AI4ROS/tinyasr_ros.svg?branch=main)](https://github.com/AI4ROS/tinyasr_ros?branch=main) [![Last Commit](https://img.shields.io/github/last-commit/AI4ROS/tinyasr_ros.svg)](https://github.com/AI4ROS/tinyasr_ros/commits/main) [![GitHub issues](https://img.shields.io/github/issues/AI4ROS/tinyasr_ros)](https://github.com/AI4ROS/tinyasr_ros/issues) [![GitHub pull requests](https://img.shields.io/github/issues-pr/AI4ROS/tinyasr_ros)](https://github.com/AI4ROS/tinyasr_ros/pulls) [![Contributors](https://img.shields.io/github/contributors/AI4ROS/tinyasr_ros.svg)](https://github.com/AI4ROS/tinyasr_ros/graphs/contributors) [![Python Formatter Check](https://github.com/AI4ROS/tinyasr_ros/actions/workflows/python-formatter.yml/badge.svg?branch=main)](https://github.com/AI4ROS/tinyasr_ros/actions/workflows/python-formatter.yml?branch=main) [![C++ Formatter Check](https://github.com/AI4ROS/tinyasr_ros/actions/workflows/cpp-formatter.yml/badge.svg?branch=main)](https://github.com/AI4ROS/tinyasr_ros/actions/workflows/cpp-formatter.yml?branch=main) [![Doxygen Deployment](https://github.com/AI4ROS/tinyasr_ros/actions/workflows/doxygen-deployment.yml/badge.svg)](https://ai4ros.github.io/tinyasr_ros/latest)

| ROS 2 Distro |                          Branch                           |                                                                                                     Build status                                                                                                     |
| :----------: | :-------------------------------------------------------: | :------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------: |
|  **Humble**  | [`main`](https://github.com/AI4ROS/tinyasr_ros/tree/main) |  [![Humble Build](https://github.com/AI4ROS/tinyasr_ros/actions/workflows/humble-build-test.yml/badge.svg?branch=main)](https://github.com/AI4ROS/tinyasr_ros/actions/workflows/humble-build-test.yml?branch=main)   |
|  **Jazzy**   | [`main`](https://github.com/AI4ROS/tinyasr_ros/tree/main) |    [![Jazzy Build](https://github.com/AI4ROS/tinyasr_ros/actions/workflows/jazzy-build-test.yml/badge.svg?branch=main)](https://github.com/AI4ROS/tinyasr_ros/actions/workflows/jazzy-build-test.yml?branch=main)    |
|  **Kilted**  | [`main`](https://github.com/AI4ROS/tinyasr_ros/tree/main) |  [![Kilted Build](https://github.com/AI4ROS/tinyasr_ros/actions/workflows/kilted-build-test.yml/badge.svg?branch=main)](https://github.com/AI4ROS/tinyasr_ros/actions/workflows/kilted-build-test.yml?branch=main)   |
| **Lyrical**  | [`main`](https://github.com/AI4ROS/tinyasr_ros/tree/main) | [![Lyrical Build](https://github.com/AI4ROS/tinyasr_ros/actions/workflows/lyrical-build-test.yml/badge.svg?branch=main)](https://github.com/AI4ROS/tinyasr_ros/actions/workflows/lyrical-build-test.yml?branch=main) |
| **Rolling**  | [`main`](https://github.com/AI4ROS/tinyasr_ros/tree/main) | [![Rolling Build](https://github.com/AI4ROS/tinyasr_ros/actions/workflows/rolling-build-test.yml/badge.svg?branch=main)](https://github.com/AI4ROS/tinyasr_ros/actions/workflows/rolling-build-test.yml?branch=main) |

</div>

## Table of Contents

1. [Packages](#packages)
2. [Related Projects](#related-projects)
3. [Installation](#installation)
4. [Docker](#docker)
5. [Usage](#usage)
6. [Interfaces](#interfaces)
7. [Params](#params)
8. [Models](#models)
9. [Demos](#demos)

## Packages

| Package           | Description                                                                   |
| ----------------- | ----------------------------------------------------------------------------- |
| `tinyasr_vendor`  | Builds and exports the TinyASR Rust static library and C headers              |
| `tinyasr_ros`     | `tinyasr_node` and `tinyasr_server_node`                                      |
| `tinyasr_bringup` | Launch files and parameter files                                              |
| `tinyasr_demos`   | Demo client node                                                              |

> **Implementation note:** TinyASR itself is a zero-dependency Rust library that uses its own `.tzf` model format. VAD is provided by the external [silero_vad_ros](https://github.com/AI4ROS/silero_vad_ros) project (`silero_vad_node`), which performs the only VAD inference. `tinyasr_vendor` builds the upstream TinyASR Rust static library and applies a small patch adding `tinyasr_file_score`/`tinyasr_file_score_tokens` (decoding log-probability for automatic language selection), `tinyasr_file_set_external_vad` and `tinyasr_load_file_no_vad` (TinyASR does not load or run a VAD model; `silero_vad_node` is the only VAD), and `tinyasr_file_set_blank_bias` (reduces blank-token dominance so short utterances are not transcribed as empty).

## Related Projects

- [whisper_ros](https://github.com/mgonzs13/whisper_ros) &rarr; Speech-to-text with whisper.cpp using `silero_vad_ros` for VAD.
- [silero_vad_ros](https://github.com/AI4ROS/silero_vad_ros) &rarr; Reusable Silero VAD node for ROS 2 used by `tinyasr_ros`.

## Installation

The Rust toolchain (`cargo` and `rustc`, edition 2024 support) is required to build `tinyasr_vendor`; install Rust 1.85 or newer with rustup (the Ubuntu `cargo` package is too old on supported ROS distributions). VAD is provided by the `silero_vad_ros` repository, which is imported by `dependencies.repos` together with `audio_common` and `huggingface_hub_cpp`. The `zlib` dependency is resolved by `rosdep`.

```shell
curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -y --profile minimal --default-toolchain stable
source "$HOME/.cargo/env"
cd ~/ros2_ws/src
git clone https://github.com/AI4ROS/tinyasr_ros.git
cd ~/ros2_ws
vcs import src < src/tinyasr_ros/dependencies.repos
rosdep install --from-paths src --ignore-src -r -y
colcon build
```

The `tinyasr_vendor` package sparse-clones the pinned upstream TinyASR commit (the upstream repository also stores ~1.3 GiB of model files, which are intentionally not fetched). To build offline or against an existing checkout, point CMake at it:

```shell
colcon build --packages-select tinyasr_vendor --cmake-args -DTINYASR_SOURCE_DIR=/path/to/tinyasr-src
```

A user-supplied `TINYASR_SOURCE_DIR` is validated and copied into the CMake build directory before the extension patch is applied; the original checkout is never deleted or modified. It must contain `src/lib.rs` and `Cargo.toml` and match the pinned upstream commit for the patch to apply.

## Docker

Build the tinyasr_ros docker. You can choose the ROS 2 distribution with `ROS_DISTRO` (defaults to `jazzy`):

```shell
docker build -t tinyasr_ros --build-arg ROS_DISTRO=jazzy .
```

Run the docker container:

```shell
docker run -it --rm tinyasr_ros
```

## Usage

Run Silero VAD and TinyASR for STT:

```shell
ros2 launch tinyasr_bringup tinyasr.launch.py
```

This launches the `tinyasr_server_node` (action mode) by default. To run the continuous stream node that publishes every VAD utterance on `/tinyasr/transcription`:

```shell
ros2 launch tinyasr_bringup tinyasr-stream.launch.py
```

This uses the `tinyasr.yaml` configuration, which by default fixes recognition to English (`transcription.language: "en"`, `transcription.detect_language: false`, `beam_size: 8`) for accuracy and latency. To enable automatic multilingual selection among the loaded model's languages, set `transcription.detect_language` to `true` in `tinyasr.yaml` (or pass a custom `tinyasr_params_file`). For a Spanish-only stream with fixed language (faster, similar to the `whisper_ros` Spanish stream launch):

```shell
ros2 launch tinyasr_bringup tinyasr-spanish-stream.launch.py
```

The equivalent manual invocation is (the `stream` argument accepts `true`/`false` as well as `True`/`False`):

```shell
ros2 launch tinyasr_bringup tinyasr.launch.py stream:=true
```

On first use the models are downloaded from Hugging Face into `~/.cache/huggingface/hub`. The `.gz` files distributed on Hugging Face are decompressed next to the cached download before loading (`en-es-it-pt.tzf`, `silero_vad.onnx`, `tinypar.tpar`).

## Interfaces

The `tinyasr` nodes are launched in the `tinyasr` namespace; the audio capturer runs in the `/audio` namespace and publishes `/audio/in`:

| Interface                    | Type                                 | Direction | Description                                                                |
| ---------------------------- | ------------------------------------ | --------- | -------------------------------------------------------------------------- |
| `/audio/in`                  | `audio_common_msgs/msg/AudioStamped` | Pub/Sub   | Audio input published by `audio_capturer_node` and consumed by Silero VAD  |
| `/tinyasr/vad`               | `std_msgs/msg/Float32MultiArray`     | Pub/Sub   | Speech segments from Silero VAD to the ASR node                            |
| `/tinyasr/enable_vad`        | `std_srvs/srv/SetBool`               | Service   | Enables/disables Silero VAD (silero_vad_ros)                               |
| `/tinyasr/transcription`     | `audio_common_msgs/msg/Transcription` | Pub       | Continuous transcription output of `tinyasr_node` (stream mode only)       |
| `/tinyasr/listen`            | `audio_common_msgs/action/STT`        | Action    | Listens for one utterance and returns its transcription (server mode only) |
| `/tinyasr/set_init_prompt`   | `audio_common_msgs/srv/SetInitPrompt` | Service   | Sets TinyASR context biasing text (stream `tinyasr_node` only)             |
| `/tinyasr/reset_init_prompt` | `std_srvs/srv/Empty`                 | Service   | Clears TinyASR context biasing text (stream `tinyasr_node` only)           |
| `/tinyasr/set_language`      | `audio_common_msgs/srv/SetLanguage`   | Service   | Sets TinyASR language (stream `tinyasr_node` only)                         |

`set_init_prompt` is mapped to TinyASR's raw-text context biasing (`title` source, using `transcription.context_score`). `set_language` accepts a language code, `"auto"` for automatic detection, or an empty string to restore the configured default.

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
| `transcription.detect_language` | `bool`   | `true`  | Automatically choose the language among the loaded model's languages using TinyASR decoding confidence. |
| `transcription.beam_size`       | `int32`  | `4`     | Beam width for the full-context decoding pass (`1` is greedy/fastest).                                  |
| `transcription.n_threads`       | `int32`  | `4`     | Number of threads for TinyASR. Use `-1` to auto-detect from hardware concurrency.                       |
| `transcription.initial_prompt`  | `string` | `""`    | Initial context biasing text passed to TinyASR.                                                         |
| `transcription.context_score`   | `float`  | `1.5`   | Context biasing score (`<= 0` uses TinyASR's default).                                                  |

The table shows the node parameter defaults. The shipped `tinyasr.yaml` overrides `transcription.detect_language` to `false` and `transcription.beam_size` to `8` (fixed English); `tinyasr_spanish_stream.yaml` sets `transcription.language` to `"es"` with the same fixed-language settings.

The Silero VAD node parameters are provided by `silero_vad_bringup/config/silero_vad.yaml` (`enabled`, `model.repo`, `model.filename`, `model.path`, `sample_rate`, `frame_size_ms`, `threshold`, `min_silence_ms`, `speech_pad_ms`). It is the only VAD model and the only VAD inference in the pipeline; TinyASR is loaded without a VAD model and treats each `/tinyasr/vad` segment as speech.

## Models

Models are hosted at [TelegramMessenger/TinyASR](https://huggingface.co/TelegramMessenger/TinyASR). The default model, `models/en-es-it-pt.tzf.gz`, recognizes English, Spanish, Italian and Portuguese. Other repository files cover different language groups (`en-ru-uk`, `fr-de`, `zh`, `ja`, etc.). TinyASR recognizes exactly one language per utterance. The node parameter `transcription.detect_language` defaults to `true`, so the node decodes with each language of the loaded model and keeps the most confident transcription when it is enabled; the shipped `tinyasr.yaml` sets it to `false` with `transcription.language: "en"` to skip automatic selection and reduce latency. Set `transcription.detect_language` to `true` for automatic multilingual selection, or set it to `false` and choose one language with `transcription.language` (for example `"es"`).

## Demos

Send a goal action to listen:

```shell
ros2 action send_goal /tinyasr/listen audio_common_msgs/action/STT "{}"
```

Or try the example client node:

```shell
ros2 run tinyasr_demos tinyasr_demo_node
```
