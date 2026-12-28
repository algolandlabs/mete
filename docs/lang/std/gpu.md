# std.gpu {#std-gpu}

`std.gpu` is the graphics processor: compute, drawing, and functions of
Mete that run on it (`@gpu fn`). It uses Metal on macOS, Vulkan on
Linux, WebGPU in a browser. `mete doc std.gpu` lists every item;
[the GPU](#gpu) explains it.

A `@gpu fn` is run with `dev.run`, or given to a pipeline or a variable of
the type `gpu.Kernel`. It is not called, and it is not a function value:
`let f := saxpy` is an error.

| You want | Read |
|---|---|
| to know whether there is one | [the device](#gpu.device): opening it is an error when there is none |
| the same work on every item of a large array | [compute](#gpu.compute), or [arrays on the GPU](#ndarray.gpu) with no kernel written |
| triangles in a window | [render](#gpu.render), [std.window](#std-window) |
| to know what is slow | copying to the GPU and back: keep data there between steps |
