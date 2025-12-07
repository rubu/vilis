# Overview

This is an attempt to make a WebRTC based voice interface with Tilde Open LLM.
```
client/ # ts based frontend
server/ # ts based backend
    native/ # Node-API based native addon that performs WebRTC / speech to text / inferrence / text to speech
```

The whole data flow is a follows:
*) browser based client establishes a WebRTC session to `gstreamer` `webrtcbin` (signaling is performed via the server / Node-API interface)
*) `gstreamer` performs decoding, then the raw audio is transcribed via `whisper.cpp`
*) the text is fed to TildeOpen LLM to perform inferrence (not implemented yet)
*) result if converted to audio and streamed back (not implemented yet)


# Components

## TildeOpen LLM

https://huggingface.co/maigonis/TildeOpen-30b-v1.1-Q4_K_M-GGUF/resolve/main/tildeopen-30b-q4_k_m.gguf

```
curl -L https://huggingface.co/maigonis/TildeOpen-30b-v1.1-Q4_K_M-GGUF/resolve/main/tildeopen-30b-q4_k_m.gguf --output data/models/tildeopen-30b-q4_k_m.gguf 
```

## whisper.cpp-lv

```
curl -L https://huggingface.co/RaivisDejus/whisper.cpp-lv/resolve/main/ggml-lumii.bin --output data/models/ggml-lumii.bin
```

## whisper silero
```
curl -L https://huggingface.co/ggml-org/whisper-vad/resolve/main/ggml-silero-v6.2.0.bin  --output data/models/ggml-silero-v6.2.0.bin
```

## brew

```
brew install gstreamer libnice-gstreamer llimllib/whisper/libwhisper
```