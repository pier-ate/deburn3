// Validates a folder of WGSL shaders with a real WGSL front end: Dawn's Tint through the `webgpu` npm package (the
// same compiler Chrome uses), run by tools/wgslcheck.py. Usage: node wgslcheck.mjs <dir> [--pipelines] [--limit N]
//
// Phase 1: device.createShaderModule + getCompilationInfo for every *.wgsl (errors only; warnings listed with -v).
// Phase 2 (--pipelines): a render pipeline per shader against the WebGPU binding contract (docs/research/pc-port-web.md
// "Shaders: WGSL"): bind group 0 = 0 VSC uniform (vertex), 1 PSC uniform (fragment), 2..5 textures (2d, or cube where
// the shader declares texture_cube), 6..9 filtering samplers; a vertex shader gets a generic fragment partner, a pixel
// shader a generic vertex partner, so stage-interface and binding-type mismatches show up.
// Output: one JSON line per shader {file, ok, phase, errors[]}, then a summary line.
import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';

const args = process.argv.slice(2);
const dir = args.find(a => !a.startsWith('--'));
const pipelines = args.includes('--pipelines');
const limitArg = args.indexOf('--limit');
const limit = limitArg >= 0 ? parseInt(args[limitArg + 1]) : 1e9;
const dawnDir = process.env.WGSLCHECK_WEBGPU || 'D:/Tools/wgslcheck/node_modules/webgpu/index.js';
const { create, globals } = await import(pathToFileURL(dawnDir).href);
Object.assign(globalThis, globals);
const gpu = create([]);
const adapter = await gpu.requestAdapter();
if (!adapter) { console.log(JSON.stringify({ summary: true, error: 'no adapter' })); process.exit(2); }
const device = await adapter.requestDevice();

const VOUT = `struct VOut {
    @builtin(position) pos: vec4f,
    @location(0) d0: vec4f, @location(1) d1: vec4f, @location(2) t0: vec4f, @location(3) t1: vec4f,
    @location(4) t2: vec4f, @location(5) t3: vec4f, @location(6) fog: vec4f,
};\n`;
const GENERIC_FS = VOUT + `@fragment fn main(i: VOut) -> @location(0) vec4f { return i.d0 + i.d1 + i.t0 + i.t1 + i.t2 + i.t3 + i.fog; }\n`;
const GENERIC_VS = VOUT + `@vertex fn main(@builtin(vertex_index) vi: u32) -> VOut {
    var o: VOut; let f = f32(vi); o.pos = vec4f(f, 0.0, 0.0, 1.0); o.d0 = vec4f(f); o.d1 = o.d0; o.t0 = o.d0; o.t1 = o.d0;
    o.t2 = o.d0; o.t3 = o.d0; o.fog = o.d0; return o; }\n`;

async function compile(code) {
    device.pushErrorScope('validation');
    const m = device.createShaderModule({ code });
    const info = await m.getCompilationInfo();
    const err = await device.popErrorScope();
    const errors = info.messages.filter(x => x.type === 'error').map(x => `${x.lineNum}:${x.linePos} ${x.message}`);
    if (!errors.length && err) errors.push(err.message.split('\n')[0]);
    return { module: m, errors, warnings: info.messages.filter(x => x.type !== 'error').map(x => x.message) };
}

const layouts = new Map();
function layoutFor(cubeMask) {
    if (layouts.has(cubeMask)) return layouts.get(cubeMask);
    const entries = [
        { binding: 0, visibility: GPUShaderStage.VERTEX, buffer: { type: 'uniform' } },
        { binding: 1, visibility: GPUShaderStage.FRAGMENT, buffer: { type: 'uniform' } },
    ];
    for (let i = 0; i < 4; i++)
        entries.push({ binding: 2 + i, visibility: GPUShaderStage.FRAGMENT,
                       texture: { sampleType: 'float', viewDimension: (cubeMask >> i) & 1 ? 'cube' : '2d' } });
    for (let i = 0; i < 4; i++)
        entries.push({ binding: 6 + i, visibility: GPUShaderStage.FRAGMENT, sampler: { type: 'filtering' } });
    const bgl = device.createBindGroupLayout({ entries });
    const pl = device.createPipelineLayout({ bindGroupLayouts: [bgl] });
    layouts.set(cubeMask, pl);
    return pl;
}

async function pipelineCheck(isVs, code, module) {
    const cubeMask = [...Array(4).keys()].reduce((m, i) =>
        m | (new RegExp(`@binding\\(${2 + i}\\)\\s+var\\s+tex${i}\\s*:\\s*texture_cube`).test(code) ? 1 << i : 0), 0);
    const partner = await compile(isVs ? GENERIC_FS : GENERIC_VS);
    const desc = { layout: layoutFor(cubeMask), primitive: { topology: 'triangle-list' } };
    if (isVs) {
        const attrs = [...code.matchAll(/@location\((\d+)\)\s+v\d+\s*:\s*(vec4f|u32)/g)].map(m => ({
            shaderLocation: +m[1], offset: +m[1] * 16, format: m[2] === 'u32' ? 'uint32' : 'float32x4' }));
        desc.vertex = { module, entryPoint: 'main', buffers: [{ arrayStride: 256, attributes: attrs }] };
        desc.fragment = { module: partner.module, entryPoint: 'main', targets: [{ format: 'rgba8unorm' }] };
    } else {
        desc.vertex = { module: partner.module, entryPoint: 'main' };
        desc.fragment = { module, entryPoint: 'main', targets: [{ format: 'rgba8unorm' }] };
    }
    device.pushErrorScope('validation');
    device.createRenderPipeline(desc);
    const err = await device.popErrorScope();
    return err ? [err.message.split('\n')[0]] : [];
}

const offArg = args.indexOf('--offset');
const offset = offArg >= 0 ? parseInt(args[offArg + 1]) : 0;
const files = fs.readdirSync(dir).filter(f => f.endsWith('.wgsl')).sort().slice(offset, offset + limit);
let pass = 0, fail = 0;
for (const f of files) {
    const code = fs.readFileSync(path.join(dir, f), 'utf8');
    const r = await compile(code);
    let ok = r.errors.length === 0, phase = 'module', errors = r.errors;
    if (ok && pipelines) {
        phase = 'pipeline';
        errors = await pipelineCheck(f.includes('.vs.'), code, r.module);
        ok = errors.length === 0;
    }
    ok ? pass++ : fail++;
    console.log(JSON.stringify({ file: f, ok, phase, errors, warnings: r.warnings.length }));
}
console.log(JSON.stringify({ summary: true, total: files.length, pass, fail, pipelines }));
process.exit(fail ? 1 : 0);
