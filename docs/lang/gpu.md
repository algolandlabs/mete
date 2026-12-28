# The GPU {#gpu}

Level: advanced. Read first: [memory](#memory), [std.gpu](#std-gpu).

`std.gpu` runs work on the GPU. It has WebGPU's shape with Mete's
conventions: a device and its queue; buffers, textures and samplers;
shader modules in WGSL; compute and render pipelines; bind groups;
command encoders with passes; submit; read back.

The blocks of this page run on the machine's GPU. Without one, each
prints `no GPU here` instead of what it promises.

## The device {#gpu.device}

`gpu.available()` says whether there is a GPU (and a backend for it on
this system). `gpu.request_device()` gives a `gpu.Device`, or
`GpuError.NoAdapter` without one. There is no instance object to make
first.

The API is WebGPU's: `create_*` functions take descriptor structs,
commands are recorded in command encoders with compute and render
passes and handed to `dev.queue.submit`. Short helpers sit on top
(`buffer_from`, `run`). Reading back is a module function,
`gpu.read[T](buffer)` / `gpu.read_texture[T](texture)`, because a method
cannot be given a type argument.

### Backends {#gpu.backends}

- Metal on macOS, opened at run time: a program that does not use
  `std.gpu` loads nothing of it.
- Vulkan on Linux (the system's `libvulkan.so.1`), on Windows
  (`vulkan-1.dll`, which the card's driver brings), and on macOS through
  MoltenVK when the program is built with `METE_GPU=vulkan` in the
  compiler's environment (`METE_GPU=vulkan mete run`).
  A program has one backend: a macOS program built without it holds
  nothing of Vulkan, and one built with it gives `NoAdapter` where there
  is no Vulkan, never Metal instead. The device needs Vulkan 1.3
  with `uniformBufferStandardLayout`. `METE_VULKAN_LOADER` names the
  loader's file when it is not where it usually is. On a discrete card
  buffers are in the card's own memory and `gpu.read` copies them out;
  `METE_VULKAN_MEMORY=separate` does the same on a GPU that shares the
  CPU's memory (for tests). Every std.gpu test
  runs on both (`Device.pipeline_from_msl`, MSL text of another
  translator, is Metal's alone). A surface on a native view is
  macOS's (an NSView), iOS's (a UIView), Windows' (a window's `HWND`) and
  Android's for now; an
  offscreen one works everywhere.
- The browser's WebGPU in a `web` module ([WebAssembly](#wasm)); WGSL
  goes to the browser as it is.
- D3D12 comes later. A program cannot tell the backends apart.

The same work runs in a browser as an export of a `web` module, with
`web.console.log` where a desktop program prints:

```mete {.fragment}
const gpu := @import("std").gpu
const web := @import("std").web

export fn run() -> gpu.GpuError! {
	if not gpu.available() {
		web.console.log("no GPU here")
		return
	}
	let dev := try gpu.request_device()
	web.console.log("got a device")
}
```

## Compute {#gpu.compute}

Buffers have a size and a set of usage bits saying what they are for
(WebGPU's: `STORAGE`, `COPY_SRC`, `COPY_DST`, `MAP_READ`, `VERTEX`,
`INDEX`, `INDIRECT`, `QUERY_RESOLVE`, ...). A shader module is checked
when it is made. A pipeline's `constants` set the shader's `override`
values. A bind group is what `@group(n)` of the shader holds.

Commands are recorded, then submitted. A pass ends with its block (or
`end()`), and one pass is open per encoder at a time.

Reading back (`read`, `read_texture`) and writing (`write_buffer`,
`write_texture`) wait for the work submitted before them; the waiting
task is parked meanwhile. There are no callbacks.

`dev.dispatch(pipeline, buffers, n)` does it all at once: one group, one
dispatch, submitted.

```mete
const gpu := @import("std").gpu

// y = a * x + y over a whole array; `a` is fixed when the pipeline is made.
const SAXPY := `
override a: f32 = 1.0;
@group(0) @binding(0) var<storage, read> x: array<f32>;
@group(0) @binding(1) var<storage, read_write> y: array<f32>;

@compute @workgroup_size(64)
fn main(@builtin(global_invocation_id) id: vec3u) {
	if id.x < arrayLength(&y) {
		y[id.x] = a * x[id.x] + y[id.x];
	}
}
`

fn main() -> ! {
	if not gpu.available() {
		print("no GPU here")
		return
	}
	let dev := try gpu.request_device()
	let n := 1000
	let mut xs: [..]f32
	let mut ys: [..]f32
	for i in 0..n {
		xs.append(i as f32)
		ys.append(1.0)
	}
	let x := try dev.buffer_from(xs, gpu.STORAGE)
	let y := try dev.buffer_from(ys, gpu.STORAGE | gpu.COPY_SRC)

	let module := try dev.create_shader_module(SAXPY)
	let mut constants: map[str]f64
	constants["a"] = 2.0                          // the `override a`
	let pipeline := try dev.create_compute_pipeline(gpu.ComputePipelineDesc{module: module, entry: "main", constants: constants})
	let group := dev.create_bind_group(pipeline, 0, [x.clone(), y.clone()])

	let mut enc := dev.create_command_encoder()
	{
		let mut pass := enc.begin_compute_pass()
		pass.set_pipeline(pipeline)
		pass.set_bind_group(0, group)
		pass.dispatch_workgroups(((n + 63) / 64) as u32, 1, 1)
	}                                             // the pass ends with its block
	dev.queue.submit(enc.finish())

	let out := gpu.read[f32](y)                   // waits for the GPU
	print("saxpy: {out[0]} {out[1]} {out[999]}")  // saxpy: 1.0 3.0 1999.0

	dev.dispatch(pipeline, [x.clone(), y.clone()], 16)
	print("again: {gpu.read[f32](y)[1]}")         // again: 5.0
}
```

### Handles {#gpu.handles}

GPU objects are handles. `.clone()` is another reference to the same
object, and the object goes with its last reference. A bind group keeps
what it binds. A handle has one owner, and it has no zero value: a
handle starts with an object.

```mete
const gpu := @import("std").gpu

fn main() -> ! {
	if not gpu.available() {
		print("no GPU here")
		return
	}
	let dev := try gpu.request_device()
	let y := try dev.buffer_from([1.0 as f32, 2.0], gpu.STORAGE)
	let also := y.clone()                         // the same buffer
	let y2 := y
	print("{y2.size()} {also.size()}")            // 8 8
	// print("{y.size()}")                       // ERROR: `y` was moved to `y2`: a handle has one owner, `.clone()` is another reference
	// let mut none_yet: gpu.Buffer               // ERROR: `Buffer` has no zero value: a handle starts with an object
}
```

## Render {#gpu.render}

A render pipeline names a vertex and a fragment entry point, the color
format it writes and the layout of its vertex buffers. A render pass
draws into a texture view; `load: gpu.Load.Clear(color)` clears it
first.

```mete
const gpu := @import("std").gpu

// A triangle with a color per corner.
const TRIANGLE := `
struct VOut {
	@builtin(position) pos: vec4f,
	@location(0) color: vec3f,
}

@vertex fn vs(@location(0) p: vec2f, @location(1) c: vec3f) -> VOut {
	return VOut(vec4f(p, 0.0, 1.0), c);
}

@fragment fn fs(v: VOut) -> @location(0) vec4f {
	return vec4f(v.color, 1.0);
}
`

fn main() -> ! {
	if not gpu.available() {
		print("no GPU here")
		return
	}
	let dev := try gpu.request_device()
	let target := try dev.create_texture(gpu.TextureDesc{
		width: 4,
		height: 4,
		format: gpu.TextureFormat.Rgba8Unorm,
		usage: gpu.RENDER_ATTACHMENT | gpu.TEX_COPY_SRC,
	})
	// x, y, then r, g, b per corner: the right half of the target.
	let corners := try dev.buffer_from([
		0.0 as f32, -1.0, 0.0, 1.0, 0.0,
		1.0, -1.0, 0.0, 1.0, 0.0,
		1.0, 1.0, 0.0, 1.0, 0.0,
		0.0, -1.0, 0.0, 1.0, 0.0,
		1.0, 1.0, 0.0, 1.0, 0.0,
		0.0, 1.0, 0.0, 1.0, 0.0,
	], gpu.VERTEX)
	let module := try dev.create_shader_module(TRIANGLE)
	let pipeline := try dev.create_render_pipeline(gpu.RenderPipelineDesc{
		module: module,
		vertex_entry: "vs",
		fragment_entry: "fs",
		color_format: gpu.TextureFormat.Rgba8Unorm,
		buffers: [..][gpu.VertexBufferLayout{stride: 20, attributes: [..][
			gpu.VertexAttribute{location: 0, format: gpu.VertexFormat.Float32x2, offset: 0},
			gpu.VertexAttribute{location: 1, format: gpu.VertexFormat.Float32x3, offset: 8},
		]}],
	})
	let mut enc := dev.create_command_encoder()
	{
		let black := gpu.Color{r: 0.0, g: 0.0, b: 0.0, a: 1.0}
		let mut pass := enc.begin_render_pass(gpu.RenderPassDesc{target: target.create_view(), load: gpu.Load.Clear(black)})
		pass.set_pipeline(pipeline)
		pass.set_vertex_buffer(0, corners)
		pass.draw(6)
	}
	dev.queue.submit(enc.finish())
	let pixels := gpu.read_texture[u32](target)
	// RGBA bytes of a pixel: left half black, right half green.
	print("{pixels[0] & 0xFF00 == 0} {pixels[3] & 0xFF00 == 0xFF00}")  // true true
}
```

A window's frames come from a surface on its view:

```mete {.fragment}
let mut surface := try dev.create_surface(ns_view)
surface.configure(gpu.TextureFormat.Bgra8Unorm, w, h)
let frame := try surface.get_current_texture()
// ... a render pass into frame.texture.create_view() ...
frame.present()
```

A frame can be copied (`TEX_COPY_SRC`) unless `configure` is told
`usage: gpu.RENDER_ATTACHMENT`: it can then only be drawn into, which lets some
GPUs keep it in a form that suits them better.

## Shaders {#gpu.shaders}

Shaders are WGSL, WebGPU's language, checked by `std.gpu.wgsl` before
any GPU sees them (the whole language: types, constant evaluation,
uniformity, validation) and translated for the backend (Metal's MSL,
Vulkan's SPIR-V, both written by `std.gpu.wgsl`). WGSL's defined
behaviour (division by zero, overflow, out-of-range indices and
conversions) is kept on every GPU. Raw strings (backticks) keep the
shader's braces.

## Mistakes {#gpu.errors}

Misuse of the API is a mistake in the program: wrong usage bits, a
binding of the wrong kind or size, a copy past the end, a dispatch
without a pipeline. It is a panic at the call, in `--release` too
(WebGPU validates every call).

A `GpuError` is only what a program cannot know in advance:
`NoAdapter`, `OutOfMemory`, and `Shader(message)` for WGSL that does not
compile (a shader read from a file, or a user's text).

What the GPU finds wrong in work already handed to it comes later,
outside any call: `dev.on_error(fn(e: gpu.GpuError) { ... })` gets it as
a `Validation`, `OutOfMemory` or `Internal`, and
`dev.on_lost(fn(reason: str) { ... })` a lost device (WebGPU's
`uncapturederror` and `lost`; on Metal a failed command buffer, seen at
the next submit or wait). Without a handler it is printed to stderr (a
browser's console).

```mete
const gpu := @import("std").gpu

fn main() -> ! {
	if not gpu.available() {
		print("no GPU here")
		return
	}
	let dev := try gpu.request_device()
	match dev.create_shader_module("fn f() -> i32 \{ return 1.5; \}") {
		ok(_) => print("compiled?")
		err(e) => match e {
			Shader(message) => print("bad shader: {message.contains("error")}")  // bad shader: true
			_ => print("other: {e}")
		}
	}
	let plain := dev.create_buffer(gpu.BufferDesc{size: 16, usage: gpu.STORAGE}) else return
	print("plain buffer: {plain.size()} bytes")   // plain buffer: 16 bytes
	// let _ := gpu.read[f32](plain)               // PANIC: reading a buffer needs COPY_SRC or MAP_READ
	// dev.queue.write_buffer(plain, 0, [1.0 as f32])  // PANIC: write_buffer needs a buffer with COPY_DST
	// let _ := dev.create_buffer(gpu.BufferDesc{size: 16, usage: 0})  // PANIC: a buffer's usage must be a non-empty set
}
```

## Tests that need a GPU {#gpu.tests}

Tests of programs that need a GPU go in a `gpu` folder: without a GPU
they are reported as skipped, not passed.

## Drawing {#gpu.drawing}

The short forms stay and gain optional fields, instead of WebGPU's
nested descriptors. Everything below is WebGPU's drawing model under
those short forms.

### Indices {#gpu.indices}

`pass.set_index_buffer(buffer, gpu.IndexFormat.Uint16, offset: 0)` (a
buffer with `gpu.INDEX`), then `pass.draw_indexed(index_count,
instance_count: 1, first_index: 0, base_vertex: 0, first_instance: 0)`.
A strip drawn with indices names their format in its pipeline
(`strip_index_format`); the largest index of that format starts a new
strip.

### Blending {#gpu.blend}

A pipeline's `blend: gpu.Blend{color, alpha}` says how a fragment is
combined with what the target holds, each half a
`gpu.BlendComponent{src, dst, op}` of WebGPU's factors and operations.
`gpu.Blend.straight()`, `premultiplied()` and `additive()` are the usual
ones; without `blend` the fragment replaces the target.
`write_mask: gpu.WRITE_RED | ...` picks the channels written;
`pass.set_blend_constant(color)` sets what the `Constant` factors stand
for. 32-bit float targets do not blend.

### Depth and stencil {#gpu.depth}

Textures of the formats `Depth16Unorm`, `Depth24Plus`,
`Depth24PlusStencil8`, `Depth32Float`, `Depth32FloatStencil8` and
`Stencil8` are what a pass tests against. A pass names one as
`depth: gpu.DepthAttachment{view, clear: 1.0}` (`none` keeps what is
there; `stencil_clear`; `read_only`), and a pipeline its tests as
`depth: gpu.DepthState{format, compare: gpu.Compare.Less, write: true}`
with a depth bias and `stencil: gpu.StencilState{front, back,
read_mask, write_mask}` of `gpu.StencilFace{compare, fail, depth_fail,
pass}`; `pass.set_stencil_reference(value)`. The pipeline's formats are
the pass's.

Without `target` (and without `color_format` and `fragment_entry`) a
pass and its pipelines only write depth: a shadow map. A depth texture
is read by sampling it (`texture_depth_2d`), also through a comparison
sampler (`SamplerDesc.compare`, `sampler_comparison`); the CPU does not
read or write it, and a pass may read its own depth attachment only
when it is `read_only`.

### Several color targets {#gpu.targets}

For a fragment entry point with `@location(0)`, `@location(1)`, ...: a
pipeline's `targets: [gpu.ColorTarget{format, blend, write_mask}, ...]`
instead of `color_format`, `blend` and `write_mask`, and a pass's
`targets: [gpu.ColorAttachment{view, load}, ...]` instead of `target`
and `load`. At most 8, of one size, the pipeline's formats being the
pass's. What the shader writes at a location fits its target, and a
target it writes nothing to has a write mask of 0.

### Mip levels {#gpu.mips}

`TextureDesc.mip_levels`: each level half the one before, down to 1 x 1
at most; `texture.mip_levels()`. `queue.write_texture(texture, data,
mip: 1)` and `gpu.read_texture[T](texture, mip: 1)` are one level.
`texture.create_view_of(gpu.ViewDesc{base_mip: 1, mip_count: 1})` is a
view of some levels: a binding sees `base_mip` as its level 0; a render
target is one level, and another level of the texture may be read in
that pass. A sampler's `mipmap_filter`, `lod_min_clamp`, `lod_max_clamp`
and `max_anisotropy` say how it picks between them.
`dev.generate_mipmaps(texture)` fills the levels below 0, each from the
one above (a helper: WebGPU has none).

### Multisampling {#gpu.msaa}

A texture with `sample_count: 4` holds four samples per pixel (one mip
level; filled by passes only). A pipeline with `sample_count: 4` draws
into such targets (the pipeline's count is the pass's, the depth
attachment's too), and a pass's `resolve: view`
(`ColorAttachment.resolve`) names the one-sample texture the samples are
resolved into when it ends. `alpha_to_coverage` lets a fragment's alpha
decide how many samples it covers. A shader reads the samples as
`texture_multisampled_2d`. A pipeline's `sample_mask` says which samples
it writes (bit `i` for sample `i`), together with the mask a fragment
shader writes itself (`@builtin(sample_mask)`).

The samples are seldom wanted once they are resolved, nor the depths once
the pass has ended. A texture with
`usage: gpu.RENDER_ATTACHMENT | gpu.TRANSIENT_ATTACHMENT` says so: each pass
clears it, and nothing of it is kept. On Apple's GPUs it takes no memory (in
the full screen of a phone, four samples of color and depth are about 100 MB);
elsewhere it is a texture like any other. It has one mip level and one layer.

### Layouts {#gpu.layouts}

`dev.create_bind_group_layout([gpu.LayoutEntry{binding, visibility:
gpu.FRAGMENT_STAGE | ..., kind: gpu.BindingKind.Uniform(min_size)},
...])` says what a group's bindings are, `dev.create_pipeline_layout(
[group 0's, ...])` what a pipeline's groups are (`layout:` of a
pipeline; without it the shader says, and
`pipeline.get_bind_group_layout(g)` gives either one).

`dev.create_bind_group_with(layout, [gpu.BindingEntry{binding,
resource, offset: 256, size: 16}, ...])` makes a bind group of a layout,
checked there: it goes with every pipeline whose group has that layout,
as any group number, and a buffer entry may show a part of its buffer
(from a multiple of 256 bytes). A pipeline made with a layout takes bind
groups made with it; the short forms (`create_bind_group`,
`create_bind_group_of`) go with pipelines without one.

### Faces {#gpu.faces}

A pipeline's `front_face: gpu.FrontFace.Ccw` says which way round a
triangle's vertices go, as one looks at the picture, when its front is
seen, and `cull: gpu.Cull.Back` (`Front`, `None`) which side is not
drawn. The stencil state's `front` and `back` are those faces.

### Copies {#gpu.copies}

Copies with a texture on a side are an encoder's, like
`copy_buffer_to_buffer`: `enc.copy_texture_to_texture(src, dst, region:
gpu.TextureCopy{src_mip, src_x, src_y, dst_mip, dst_x, dst_y, width,
height})` (without a region: all of level 0), and
`enc.copy_buffer_to_texture(buffer, texture, region:
gpu.BufferCopy{offset, bytes_per_row, mip, x, y, width, height})` and
`copy_texture_to_buffer` the other way (`bytes_per_row`: a multiple of
256, needed for more than one row). The formats go together (an sRGB
format and its plain one do), the sample counts are the same, and a
depth, stencil or multisampled texture is copied whole and not to or
from a buffer.

### Layers, depth and views {#gpu.layers}

A texture with `layers: n` is an array of 2D pictures; one with
`dimension: gpu.TextureDim.D3` is a block of texels whose depth is
`layers` (its mip levels halve in depth too). `write_texture` and
`read_texture` take `layer:` (a layer, or a depth slice); copies take
`src_layer`, `dst_layer` and `layers`.

A view says what a shader sees: `create_view()` is a 2D picture, an
array (`texture_2d_array`) or a 3D texture (`texture_3d`), and
`create_view_of(gpu.ViewDesc{dimension: gpu.ViewDim.Cube, base_layer,
layer_count})` picks layers and a dimension: `D2`, `D2Array`, `Cube`
(six layers of a square texture: +x, -x, +y, -y, +z, -z), `CubeArray`,
`D3`. The view's dimension is the binding's. A render target is one
layer of one level (`dimension: D2, base_layer: i, layer_count: 1`); a
3D texture is filled by writes, copies and compute shaders. A sampler's
`address_w` is for the third coordinate.

A texture with `dimension: gpu.TextureDim.D1` is one row of texels
(`height: 1`, one layer, level and sample), a lookup table for
`texture_1d`: written, read, copied and sampled, not drawn into.

### Indirect {#gpu.indirect}

`pass.draw_indirect(buffer, offset: 0)`,
`pass.draw_indexed_indirect(buffer, offset: 0)` and a compute pass's
`dispatch_workgroups_indirect(buffer, offset: 0)` take their numbers
(the arguments of `draw`, `draw_indexed`, `dispatch_workgroups`, as
`u32`s in that order) from a buffer with `gpu.INDIRECT` when the GPU
runs them: another pass may have written them. What the numbers say is
not checked at the call.

### Occlusion queries {#gpu.queries}

`dev.create_query_set(gpu.QuerySetDesc{count})` makes queries a pass
writes (`occlusion_queries:` of the pass): what is drawn between
`pass.begin_occlusion_query(i)` and `pass.end_occlusion_query()` is
counted as query `i` (each once in a pass, one at a time), and
`enc.resolve_query_set(set, first, count, buffer, offset: 0)` writes one
`u64` each into a buffer with `gpu.QUERY_RESOLVE` (the offset a multiple
of 256): 0 when no sample passed the depth and stencil tests.

Timestamp queries are not built: Metal's GPU clock needs a conversion
that depends on the device.

### Render bundles {#gpu.bundles}

`dev.create_render_bundle_encoder(gpu.RenderBundleDesc{color_formats,
depth_format, sample_count})` records a pass's `set_pipeline`,
`set_bind_group`, `set_vertex_buffer`, `set_index_buffer` and draws;
`finish()` gives a `gpu.RenderBundle`, and `pass.execute_bundles([...])`
runs bundles in a pass of those formats, any number of times.
Afterwards the pass has no pipeline, bind group, vertex or index buffer
set. The commands are kept by std.gpu and run again, on every backend.

### Compressed textures {#gpu.compressed}

The BC formats (`Bc1RgbaUnorm` ... `Bc7RgbaUnormSrgb`), ETC2 / EAC
(`Etc2Rgb8Unorm` ... `EacRg11Snorm`) and ASTC (`Astc4x4Unorm` ...
`Astc12x12UnormSrgb`), with WebGPU's names. Each family is there when
`dev.has(gpu.Feature.TextureCompressionBc)` (`...Etc2`, `...Astc`) says
so; `create_texture` of a family the device does not have panics.

A compressed texture is a 2D texture of whole blocks (`format.block()`
texels, `format.bytes()` bytes each), sampled and copied: no render
target, no storage texture. `write_texture` and `read_texture` take a
level's blocks, row of blocks by row (the last block of a small level
hangs over its edge); a copy's box is whole blocks and a buffer's rows
are rows of blocks. std.gpu does not compress or decompress.
