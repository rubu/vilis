import { Readable } from 'stream';

export class ByteStream extends Readable {
    private buffers: Buffer[] = [];
    private totalLength: number = 0;
    private pendingReadSize: number = 0;

    constructor(options?: any) {
        super(options);
    }

    write(data: Buffer) {
        this.buffers.push(data);
        this.totalLength += data.length;
        if (this.pendingReadSize > 0) {
            this._read(this.pendingReadSize);
        }
    }

    _read(size: number) {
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
