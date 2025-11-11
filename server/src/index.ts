import fastify, { FastifyRequest } from 'fastify';
import { createRequire } from 'module';
import { v4 as uuidv4 } from 'uuid';
import { createSession } from '../native-addon/native-addon.js';

const server = fastify();

const sessions = new Map<string, { sdp: string }>();

server.get('/api/sessions', (req, res) => {
    return { id: uuidv4() };
});

server.post('/api/sessions/:sessionId/sdp', (
    req: FastifyRequest<{
        Params: { sessionId: string };
        Body: { sdp: string };
    }>,
    res
) => {
    console.log('sdp', req.body);
    sessions.set(req.params.sessionId, { sdp: req.body.sdp });
    createSession();
    return {};
});

server.listen({ port: 3000 }, (err, address) => {
    if (err) {
        console.error(err);
        process.exit(1);
    }
    console.log(`server is running on ${address}`);
});