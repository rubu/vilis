import fastify, { FastifyRequest, FastifyReply } from 'fastify';
import { v4 as uuidv4 } from 'uuid';
import { join } from 'path';
import { createSessionBuilder } from './node-addon.js';
import { ServerSentEventResponse } from './server-sent-events-response.js';
import { encode } from 'wav-encoder';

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

interface Session {
    offers: string[];
    iceCandidates: IceCandidate[];
    answer?: string;
    sessionBuilder?: any;
    response: ServerSentEventResponse<any>;
    transcriptions: { id: string, text: string, samples: number[] }[];
}

const sessions = new Map<string, Session>();

server.get('/api/sessions', (request: FastifyRequest, reply: FastifyReply) => {
    const id = uuidv4();
    const session: Session = {
        offers: [],
        iceCandidates: [],
        answer: undefined,
        sessionBuilder: undefined,
        response: ServerSentEventResponse.create(request, reply),
        transcriptions: []
    };
    sessions.set(id, session);
    session.response.sendEvent('id', id);
    return reply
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
    request: FastifyRequest<{
        Params: { sessionId: string };
        Body: { sdp: string };
    }>,
    reply
) => {
    return new Promise((resolve, reject) => {
        const remoteOffer = request.body.sdp;
        console.log('received remote offer:\n', remoteOffer);
        let session = sessions.get(request.params.sessionId);
        if (!session) {
            reply.status(404);
            return;
        }
        let sessionBuilder = createSessionBuilder({
            remoteOffer,
            whisperModelPath: join(import.meta.dirname, '..', '..', 'data', 'models', 'ggml-lumii.bin'),
            whisperVadModelPath: join(import.meta.dirname, '..', '..', 'data', 'models', 'ggml-silero-v6.2.0.bin'),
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
                onTranscribedSegment: ({text, samples}: {text: string, samples: number[]}) => {
                    console.log('transcribed segment:\n', text);
                    const id = uuidv4();
                    session.transcriptions.push({id, text, samples});
                    session.response.sendEvent('transcription', {text, id });
                }
            }
        });
        session.sessionBuilder = sessionBuilder;
    });
});

server.get('/api/sessions/:sessionId/transcriptions/:transcriptionId/audio.wav', async (
    request: FastifyRequest<{
        Params: { sessionId: string, transcriptionId: string };
    }>,
    reply: FastifyReply
) => {
    let session = sessions.get(request.params.sessionId);
    if (!session) {
        reply.status(404);
        return;
    }
    let transcription = session.transcriptions.find(t => t.id === request.params.transcriptionId);
    if (!transcription) {
        reply.status(404);
        return;
    }
    let buffer = await encode({ sampleRate: 16000, float: true, channelData: [ transcription.samples ] })
    reply.header('Content-Type', 'audio/wav');
    reply.send(Buffer.from(buffer));
});

server.post('/api/sessions/:sessionId/ice-candidate', async (
    request: FastifyRequest<{
        Params: { sessionId: string };
        Body: IceCandidate;
    }>,
    reply
) => {
    let sessionEntry = sessions.get(request.params.sessionId);
    if (!sessionEntry) {
        reply.status(404);
        return;
    }
    console.log('received ice candidate:\n', request.body);
    const { candidate, sdpMLineIndex, sdpMid } = request.body;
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