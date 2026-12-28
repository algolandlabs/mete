# std.mmio {#std-mmio}

`std.mmio` is the registers of a device: memory whose every read and write
must happen, once and in order.

```mete {.skip}
const mmio := @import("std").mmio

const GPIO_OUT := mmio.Reg[u32].at(0x5000_0504)

fn led_on() {
	GPIO_OUT.write(GPIO_OUT.read() | 0x2000)
}
```

`read` and `write` are never left out, joined or moved past one another by
the compiler. `T` is the width of the access: a register of 32 bits is
`Reg[u32]`. An address that is no device's stops the program (a fault), so
this is for firmware and kernels: [profiles](#profiles).
