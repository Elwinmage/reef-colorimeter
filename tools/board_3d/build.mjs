// Makes doc/3d/main-board.html, one file that works without network:
//
//     cd tools/board_3d && npm install && node build.mjs
//
// scene.js   the scene: camera, modules drawn in code, views, buttons
// board.glb  the board with its soldered parts, from `kicad-cli pcb export step`
// f.png b.png  both faces of the board, drawn from the Gerber files
// case.glb   the printed parts of cad/ (deck_power = 2), in place
// The four of them are snapshots of the board v1.2: make them again when it changes.
import { build } from 'esbuild';
import { mkdirSync, readFileSync, writeFileSync } from 'node:fs';

const out = await build({ entryPoints: ['scene.js'], bundle: true, minify: true, format: 'esm', write: false,
  loader: { '.png': 'dataurl', '.glb': 'binary' } });
const code = out.outputFiles[0].text.replaceAll('</script', '<\\/script');
const page = readFileSync('index.html', 'utf8').replace('<!-- scene -->', () => `<script type="module">${code}</script>`);
mkdirSync('../../doc/3d', { recursive: true });
writeFileSync('../../doc/3d/main-board.html', page);
console.log('doc/3d/main-board.html', Math.round(page.length / 1024), 'KB');
