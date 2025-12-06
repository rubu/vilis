
import { FastifyRequest, FastifyReply } from 'fastify'
import { ByteStream } from './byte-stream.js'
import { Readable } from 'stream'

/*
    TODO

    move to streams:  https://lirantal.com/blog/avoid-fastify-reply-raw-and-reply-hijack-despite-being-a-powerful-http-streams-tool
*/
export class ServerSentEventResponse<T> {
    stream: ByteStream

    constructor(request: FastifyRequest) {
        this.stream = new ByteStream()
    }

    static create<T>(request: FastifyRequest, reply: FastifyReply): ServerSentEventResponse<T> {
        const acceptHeaders = request.headers['accept']
        if (!acceptHeaders.includes('text/event-stream')) {
            throw new Error('the request does not accept server sent events')
        }
        reply.code(200)
        reply.headers({
            'Content-Type': 'text/event-stream',
            'Transfer-Encoding': 'identity',
            'Cache-Control': 'no-cache'
        })
        let serverSentEventResponse = new ServerSentEventResponse(request)
        reply.send(serverSentEventResponse.stream)
        return serverSentEventResponse
    }

    sendEvent(event: string, data: T) {
        this.stream.write(Buffer.from(`event: ${event}\n`))
        if (data) {
            this.stream.write(Buffer.from(`data: ${JSON.stringify(data)}\n\n`))
        }
    }
}
