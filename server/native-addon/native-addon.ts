import { createRequire } from 'node:module';

const require = createRequire(import.meta.url);
export const {
    getNapiVersion,
    getLibavFormatVersion,
    testCppException,
    createSessionBuilder,
} = require('../bin/native-addon.node');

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
        console.info(`NAPI version: ${getNapiVersion()}`);
    }
}

console.info(`libaformat version: ${getLibavFormatVersion()}`)