import fastify, { FastifyRequest } from 'fastify';
import { createRequire } from 'module';
import { v4 as uuidv4 } from 'uuid';
import { mkdtemp, writeFile } from 'fs/promises';
import { join } from 'path';
import { tmpdir } from 'os';
import { createSessionBuilder } from '../native-addon/native-addon.js';

const server = fastify();

interface SessionEntry {
    offers: string;
    answer?: string;
    directory: string;
    sessionBuilder?: any;
}
const sessions = new Map<string, SessionEntry>();

server.get('/api/sessions', (req, res) => {
    return { id: uuidv4() };
});

server.post('/api/sessions/:sessionId/sdp', async (
    req: FastifyRequest<{
        Params: { sessionId: string };
        Body: { sdp: string };
    }>,
    res
) => {
    console.log('sdp', req.body);
    const directory = await mkdtemp(join(tmpdir(), 'vilis-'));
    const entry: SessionEntry = { offers: req.body.sdp, directory };
    sessions.set(req.params.sessionId, entry);
    const offerPath = join(directory, 'offer');
    await writeFile(offerPath, req.body.sdp);
    entry.sessionBuilder = createSessionBuilder(offerPath);
    const answer = entry.sessionBuilder.getAnswer();
    entry.answer = answer;
    const answerPath = join(directory, 'answer');
    await writeFile(answerPath, answer);
    return { answer };
});

server.listen({ port: 3000 }, (err, address) => {
    if (err) {
        console.error(err);
        process.exit(1);
    }
    console.log(`server is running on ${address}`);
});