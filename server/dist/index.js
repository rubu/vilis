import fastify from "fastify";
import { v4 } from "uuid";
import { join as join$1 } from "path";
import { createRequire } from "node:module";
import { join } from "node:path";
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
const server = fastify();
server.setErrorHandler(function(error, request, reply) {
  console.error(error);
  reply.status(500).send();
});
const sessions = /* @__PURE__ */ new Map();
server.get("/api/sessions", (req, res) => {
  return { id: v4() };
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
server.post("/api/sessions/:sessionId/sdp", async (req, res) => {
  return new Promise((resolve, reject) => {
    const remoteOffer = req.body.sdp;
    console.log("received remote offer:\n", remoteOffer);
    let sessionEntry = sessions.get(req.params.sessionId);
    if (sessionEntry) {
      sessionEntry.offers.push(remoteOffer);
    } else {
      sessionEntry = { offers: [remoteOffer], iceCandidates: [] };
      let sessionBuilder = createSessionBuilder({
        remoteOffer,
        whisperModelPath: join$1(import.meta.dirname, "..", "..", "data", "models", "ggml-lumii.bin"),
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
          onTranscribedSegment: (segmentText) => {
            console.log("received transcribed segment:\n", segmentText);
          }
        }
      });
      sessionEntry.sessionBuilder = sessionBuilder;
    }
    sessions.set(req.params.sessionId, sessionEntry);
  });
});
server.post("/api/sessions/:sessionId/ice-candidate", async (req, res) => {
  let sessionEntry = sessions.get(req.params.sessionId);
  if (!sessionEntry) {
    res.status(404);
    return;
  }
  console.log("received ice candidate:\n", req.body);
  const { candidate, sdpMLineIndex, sdpMid } = req.body;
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
