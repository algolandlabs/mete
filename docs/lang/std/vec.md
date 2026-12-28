# std.vec {#std-vec}

`std.vec` is small vectors, matrices and quaternions for graphics and
games: `Vec2`, `Vec3`, `Vec4`, `Mat3`, `Mat4`, `Quat` of `f32`, and the
same of `f64` with a `D` in front (`DVec3`). `mete doc std.vec` lists every
item. For long arrays and matrices of any size take
[n-dimensional arrays](#ndarray).

```mete
const vec := @import("std").vec

fn main() {
	let a := vec.Vec3.new(1.0, 2.0, 3.0)
	let x := vec.Vec3.unit_x()
	print(a + x * 2.0)                          // (3.0, 2.0, 3.0)
	print(a.dot(x))                             // 1.0
	print(a.cross(x))                           // (0.0, 3.0, -2.0)
	let m := vec.Mat4.translation(x) @ vec.Mat4.from_scale(vec.Vec3.splat(2.0))
	print(m.transform_point(a))                 // (3.0, 4.0, 6.0)
}
```

`*` takes a number; item by item is `mul_each`. Matrices are kept by
columns and multiply a vector on their right, so in `a @ b` the transform
`b` comes first.

| You want | Take |
|---|---|
| length, direction | `v.length()`, `v.normalize()`, `v.try_normalize()` |
| between two | `a.distance(b)`, `a.lerp(b, 0.5)`, `a.angle_to(b)` |
| a camera | `Mat4.look_at(eye, target, up)`, `Mat4.perspective(fov_y, aspect, near, far)` |
| a turn | `Quat.from_axis_angle(axis, angle)`, `q.slerp(r, t)`, `q.to_mat4()` |
| move, turn and scale in one | `Mat4.from_trs(t, r, s)` |

## Edge cases {#std-vec.edges}

| Case | What happens |
|---|---|
| angles | radians: `math.PI / 2.0` |
| `normalize` of a zero vector | the zero vector; `try_normalize` gives `none` |
| the depth of `perspective` | 0 to 1, as `std.gpu`, Metal and Vulkan have it; `perspective_gl` is -1 to 1 |
| `==` | exact: compare results of arithmetic with `a.approx(b)` |
| `m.inverse()` | `none` for a matrix that flattens space |
