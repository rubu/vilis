import { defineConfig } from 'vite';

export default defineConfig({
  build: {
    outDir: './dist',
    ssr: true,
    rollupOptions: {
      input: './src/index.ts',
      output: {
        format: 'es',
        entryFileNames: 'index.js',
      },
    },
    // Don't bundle node_modules - they'll be resolved at runtime
    ssrExternal: ['fastify', 'uuid'],
  },
  resolve: {
    // Allow extension-less imports
    extensions: ['.ts', '.js'],
  },
});

