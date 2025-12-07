import fastify from "fastify";
import { v4 } from "uuid";
import { join as join$1 } from "path";
import { createRequire } from "node:module";
import { join } from "node:path";
import { Readable } from "stream";
import { encode } from "wav-encoder";
const require$1 = createRequire(import.meta.url);
const {
  getGstVersion,
  getNapiVersion,
  getLibavFormatVersion,
  testCppException,
  createSessionBuilder
} = require$1(join(import.meta.dirname, "../bin/node-addon.node"));
console.info("loading native addon");
let cppExceptionThrown = false;
try {
  testCppException();
} catch (error) {
  if (error instanceof Error && error.message === "This is a test cpp exception") {
    cppExceptionThrown = true;
  } else {
    throw error;
  }
} finally {
  if (cppExceptionThrown) {
    console.info(`napi version: ${getNapiVersion()}`);
  }
}
console.info(`gstreamer version: ${getGstVersion()}`);
class ByteStream extends Readable {
  buffers = [];
  totalLength = 0;
  pendingReadSize = 0;
  constructor(options) {
    super(options);
  }
  write(data) {
    this.buffers.push(data);
    this.totalLength += data.length;
    if (this.pendingReadSize > 0) {
      this._read(this.pendingReadSize);
    }
  }
  _read(size) {
    if (this.totalLength === 0) {
      this.pendingReadSize = size;
      return;
    }
    let chunk;
    if (size > 0) {
      chunk = Buffer.alloc(Math.min(size, this.totalLength));
      let offset = 0;
      while (offset < chunk.length) {
        const buffer = this.buffers[0];
        const bytesToCopy = Math.min(buffer.length, chunk.length - offset);
        buffer.copy(chunk, offset, 0, bytesToCopy);
        if (bytesToCopy < buffer.length) {
          this.buffers[0] = buffer.slice(bytesToCopy);
        } else {
          this.buffers.shift();
        }
        offset += bytesToCopy;
      }
    } else {
      chunk = Buffer.concat(this.buffers, this.totalLength);
      this.buffers = [];
    }
    this.totalLength -= chunk.length;
    this.pendingReadSize = 0;
    this.push(chunk);
  }
}
class ServerSentEventResponse {
  stream;
  constructor(request) {
    this.stream = new ByteStream();
  }
  static create(request, reply) {
    const acceptHeaders = request.headers["accept"];
    if (!acceptHeaders.includes("text/event-stream")) {
      throw new Error("the request does not accept server sent events");
    }
    reply.code(200);
    reply.headers({
      "Content-Type": "text/event-stream",
      "Transfer-Encoding": "identity",
      "Cache-Control": "no-cache"
    });
    let serverSentEventResponse = new ServerSentEventResponse(request);
    reply.send(serverSentEventResponse.stream);
    return serverSentEventResponse;
  }
  sendEvent(event, data) {
    this.stream.write(Buffer.from(`event: ${event}
`));
    if (data) {
      this.stream.write(Buffer.from(`data: ${JSON.stringify(data)}

`));
    }
  }
}
const server = fastify();
server.setErrorHandler(function(error, request, reply) {
  console.error(error);
  reply.status(500).send();
});
const sessions = /* @__PURE__ */ new Map();
server.get("/api/sessions", (request, reply) => {
  const id = v4();
  const session = {
    offers: [],
    iceCandidates: [],
    answer: void 0,
    sessionBuilder: void 0,
    response: ServerSentEventResponse.create(request, reply),
    transcriptions: []
  };
  sessions.set(id, session);
  session.response.sendEvent("id", id);
  return reply;
});
function webrtcSignallingStateToString(state) {
  switch (state) {
    case 0:
      return "stable";
    case 1:
      return "closed";
    case 2:
      return "have-local-offer";
    case 3:
      return "have-remote-offer";
    case 4:
      return "have-local-pranswer";
    case 5:
      return "have-remote-pranswer";
    default:
      return "unknown";
  }
}
server.post("/api/sessions/:sessionId/sdp", async (request, reply) => {
  return new Promise((resolve, reject) => {
    const remoteOffer = request.body.sdp;
    console.log("received remote offer:\n", remoteOffer);
    let session = sessions.get(request.params.sessionId);
    if (!session) {
      reply.status(404);
      return;
    }
    let sessionBuilder = createSessionBuilder({
      remoteOffer,
      whisperModelPath: join$1(import.meta.dirname, "..", "..", "data", "models", "ggml-lumii.bin"),
      whisperVadModelPath: join$1(import.meta.dirname, "..", "..", "data", "models", "ggml-silero-v6.2.0.bin"),
      logCallback: ({ level, message }) => {
        console.log(message);
      },
      sessionBuilderCallbacks: {
        onAnswerCreated: (answer) => {
          console.log("created answer:\n", answer);
          sessionBuilder.setLocalDescription({ sdp: answer, isAnswer: true });
          resolve({ sdp: answer });
        },
        onSignallingStateChanged: (state) => {
          console.log("signalling state changed to", webrtcSignallingStateToString(state));
          if (state === 3) {
            sessionBuilder.createAnswer();
          }
        }
      },
      sessionCallbacks: {
        onTranscribedSegment: ({ text, samples }) => {
          console.log("transcribed segment:\n", text);
          const id = v4();
          session.transcriptions.push({ id, text, samples });
          session.response.sendEvent("transcription", { text, id });
        }
      }
    });
    session.sessionBuilder = sessionBuilder;
  });
});
server.get("/api/sessions/:sessionId/transcriptions/:transcriptionId/audio.wav", async (request, reply) => {
  let session = sessions.get(request.params.sessionId);
  if (!session) {
    reply.status(404);
    return;
  }
  let transcription = session.transcriptions.find((t) => t.id === request.params.transcriptionId);
  if (!transcription) {
    reply.status(404);
    return;
  }
  let buffer = await encode({ sampleRate: 16e3, float: true, channelData: [transcription.samples] });
  reply.header("Content-Type", "audio/wav");
  reply.send(Buffer.from(buffer));
});
server.post("/api/sessions/:sessionId/ice-candidate", async (request, reply) => {
  let sessionEntry = sessions.get(request.params.sessionId);
  if (!sessionEntry) {
    reply.status(404);
    return;
  }
  console.log("received ice candidate:\n", request.body);
  const { candidate, sdpMLineIndex, sdpMid } = request.body;
  sessionEntry.iceCandidates.push({ candidate, sdpMLineIndex, sdpMid });
  sessionEntry.sessionBuilder.addIceCandidate({ sdpMLineIndex, candidate });
});
server.listen({ port: 3e3 }, (err, address) => {
  if (err) {
    console.error(err);
    process.exit(1);
  }
  console.log(`server is running on ${address}`);
});
