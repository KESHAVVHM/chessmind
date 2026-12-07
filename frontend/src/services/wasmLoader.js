/**
 * Loads the Emscripten-compiled WebAssembly module (`chess_core.js` + `chess_core.wasm`)
 * from `frontend/public/wasm/` via a classic <script> tag so Vite serves it as a static
 * asset without applying JS module transforms.
 */

let modulePromise = null;

function loadScriptOnce(src) {
  if (typeof window.createChessModule === 'function') {
    return Promise.resolve();
  }

  return new Promise((resolve, reject) => {
    const existing = document.querySelector(`script[data-wasm-loader="${src}"]`);
    if (existing) {
      existing.addEventListener('load', () => resolve(), { once: true });
      existing.addEventListener(
        'error',
        () => reject(new Error(`Failed to load WebAssembly script at "${src}".`)),
        { once: true }
      );
      return;
    }

    const script = document.createElement('script');
    script.src = src;
    script.async = true;
    script.dataset.wasmLoader = src;
    script.onload = () => resolve();
    script.onerror = () =>
      reject(
        new Error(
          `Could not load WebAssembly glue script at "${src}". ` +
            'Please compile the C++ core with Emscripten (run scripts/build_wasm.ps1 or scripts/build_wasm.sh).'
        )
      );
    document.head.appendChild(script);
  });
}

export async function loadChessWasmModule() {
  if (!modulePromise) {
    modulePromise = (async () => {
      const base = import.meta.env.BASE_URL || '/';
      const wasmJsUrl = `${base}wasm/chess_core.js`;

      await loadScriptOnce(wasmJsUrl);

      if (typeof window.createChessModule !== 'function') {
        throw new Error(
          'Invalid chess_core.js: expected global factory function `window.createChessModule`.'
        );
      }

      return window.createChessModule({
        locateFile: (path) => `${base}wasm/${path}`
      });
    })().catch((err) => {
      modulePromise = null;
      throw err;
    });
  }

  return modulePromise;
}
