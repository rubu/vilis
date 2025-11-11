import fastify from "fastify";
import { v4 } from "uuid";
import { createRequire } from "node:module";
const require$1 = createRequire(import.meta.url);
const {
  getNapiVersion,
  testCppException,
  createSession
} = require$1("../bin/native-addon.node");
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
    console.info(`NAPI version: ${getNapiVersion()}`);
  }
}
const server = fastify();
const sessions = /* @__PURE__ */ new Map();
server.get("/api/sessions", (req, res) => {
  return { id: v4() };
});
server.post("/api/sessions/:sessionId/sdp", (req, res) => {
  console.log("sdp", req.body);
  sessions.set(req.params.sessionId, { sdp: req.body.sdp });
  createSession();
  return {};
});
server.listen({ port: 3e3 }, (err, address) => {
  if (err) {
    console.error(err);
    process.exit(1);
  }
  console.log(`server is running on ${address}`);
});
