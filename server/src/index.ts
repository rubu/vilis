import fastify, { FastifyRequest } from 'fastify';
import { v4 as uuidv4 } from 'uuid';
import { mkdtemp, writeFile } from 'fs/promises';
import { join } from 'path';
import { tmpdir } from 'os';
import { createSessionBuilder } from '../native/node-addon/node-addon.js';

const server = fastify();
server.setErrorHandler(function (error, request, reply) {
    console.error(error);
    reply.status(500).send();
});

interface IceCandidate {
    candidate: string;
    sdpMLineIndex: number;  
    sdpMid: string;
};

interface SessionEntry {
    offers: string[];
    iceCandidates: IceCandidate[];
    answer?: string;
    sessionBuilder?: any;
}

const sessions = new Map<string, SessionEntry>();

server.get('/api/sessions', (req, res) => {
    return { id: uuidv4() };
});

interface LogCallbackParam {
    level: number;
    message: string;
}

enum WebrtcSignallingState {
    Stable = 0,
    Closed = 1,
    HaveLocalOffer = 2,
    HaveRemoteOffer = 3,
    HaveLocalPranswer = 4,
    HaveRemotePranswer = 5,
};

function webrtcSignallingStateToString(state: WebrtcSignallingState) {
    switch (state) {
        case WebrtcSignallingState.Stable:
            return 'stable';
        case WebrtcSignallingState.Closed:
            return 'closed';
        case WebrtcSignallingState.HaveLocalOffer:
            return 'have-local-offer';
        case WebrtcSignallingState.HaveRemoteOffer:
            return 'have-remote-offer';
        case WebrtcSignallingState.HaveLocalPranswer:
            return 'have-local-pranswer';
        case WebrtcSignallingState.HaveRemotePranswer:
            return 'have-remote-pranswer';
        default:
            return 'unknown';
    }
}

server.post('/api/sessions/:sessionId/sdp', async (
    req: FastifyRequest<{
        Params: { sessionId: string };
        Body: { sdp: string };
    }>,
    res
) => {
    return new Promise((resolve, reject) => {
        const remoteOffer = req.body.sdp;
        console.log('received remote offer:\n', remoteOffer);
        let sessionEntry = sessions.get(req.params.sessionId);
        if (sessionEntry) {
            sessionEntry.offers.push(remoteOffer);
        } else {
            sessionEntry = { offers: [remoteOffer], iceCandidates: [] };
            let sessionBuilder = createSessionBuilder({
                remoteOffer,
                whisperModelPath: join(import.meta.dirname, '..', '..', 'data', 'models', 'ggml-lumii.bin'),
                logCallback: ({level, message}: LogCallbackParam) => {
                    console.log(message);
                },
                sessionBuilderCallbacks: {
                    onAnswerCreated: (answer: string) => {
                        console.log('created answer:\n', answer);
                        sessionBuilder.setLocalDescription({sdp: answer, isAnswer: true});
                        resolve({sdp: answer});
                    },
                    onSignallingStateChanged: (state: WebrtcSignallingState) => {
                        console.log('signalling state changed to', webrtcSignallingStateToString(state));
                        if (state === WebrtcSignallingState.HaveRemoteOffer) {
                            sessionBuilder.createAnswer();
                        }
                    }
                },
                sessionCallbacks: {
                    onTranscribedSegment: (segmentText: string) => {
                        console.log('whisper segment created:\n', segmentText);
                    }
                }
            });
            sessionEntry.sessionBuilder = sessionBuilder;
        }
        sessions.set(req.params.sessionId, sessionEntry);
    });
});

server.post('/api/sessions/:sessionId/ice-candidate', async (
    req: FastifyRequest<{
        Params: { sessionId: string };
        Body: IceCandidate;
    }>,
    res
) => {
    let sessionEntry = sessions.get(req.params.sessionId);
    if (!sessionEntry) {
        res.status(404);
        return;
    }
    console.log('received ice candidate:\n', req.body);
    const { candidate, sdpMLineIndex, sdpMid } = req.body;
    sessionEntry.iceCandidates.push({ candidate, sdpMLineIndex, sdpMid });
    sessionEntry.sessionBuilder.addIceCandidate({sdpMLineIndex, candidate});
})

server.listen({ port: 3000 }, (err, address) => {
    if (err) {
        console.error(err);
        process.exit(1);
    }
    console.log(`server is running on ${address}`);
});