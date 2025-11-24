import { createRequire } from 'node:module';
import { join } from 'node:path';

const require = createRequire(import.meta.url);
export const {
    getGstVersion,
    getNapiVersion,
    getLibavFormatVersion,
    testCppException,
    createSessionBuilder,
} = require(join(import.meta.dirname, '../../bin/node-addon.node'));

console.info('loading native addon');
let cppExceptionThrown = false;
try {
    testCppException();
} catch (error) {
    if (error instanceof Error && error.message === 'This is a test cpp exception') {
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