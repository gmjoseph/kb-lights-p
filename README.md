# kb-lights

OS X program to toggle LED lights on a specific keyboard.
In this case, a Kinesis Freestyle Pro.

The lights are toggled on or off depending on some ASCII text,
where the bits of the text are taken in big endian form.

For example, the `H` character (binary `01001000`) results in the
following on-off pattern for lights over time:
```
010
010
00[0]
```

## Build + Run

```sh
./build.sh
```

##  Example Output

```
HIDManager reference created
HIDManager set matching criteria
HIDManager opened
IOHIDDevice not matching Kinesis, continuing
    transport: SPI
    manufacturer: Apple Inc.
    product: Apple Internal Keyboard / Trackpad

IOHIDDevice not matching Kinesis, continuing
    transport: USB
    manufacturer: Logitech
    product: MX Vertical Advanced Ergonomic Mouse

IOHIDDevice matched Kinesis, set _kb_device
	transport: USB
	manufacturer: Kinesis
	product: Freestyle Edge Keyboard

ascii 'H', hex: 0x48, oct: 0110
	bit chunk 0: 010
	bit chunk 1: 010
	bit chunk 2: 000

ascii 'e', hex: 0x65, oct: 0145
	bit chunk 0: 110
	bit chunk 1: 100
	bit chunk 2: 100

ascii 'l', hex: 0x6c, oct: 0154
	bit chunk 0: 110
	bit chunk 1: 110
	bit chunk 2: 000

ascii 'l', hex: 0x6c, oct: 0154
	bit chunk 0: 110
	bit chunk 1: 110
	bit chunk 2: 000

ascii 'o', hex: 0x6f, oct: 0157
	bit chunk 0: 110
	bit chunk 1: 110
	bit chunk 2: 110

ascii ' ', hex: 0x20, oct: 040
	bit chunk 0: 100
	bit chunk 1: 000
	bit chunk 2: 000

ascii 'w', hex: 0x77, oct: 0167
	bit chunk 0: 110
	bit chunk 1: 101
	bit chunk 2: 110

ascii 'o', hex: 0x6f, oct: 0157
	bit chunk 0: 110
	bit chunk 1: 110
	bit chunk 2: 110

ascii 'r', hex: 0x72, oct: 0162
	bit chunk 0: 110
	bit chunk 1: 001
	bit chunk 2: 010

ascii 'l', hex: 0x6c, oct: 0154
	bit chunk 0: 110
	bit chunk 1: 110
	bit chunk 2: 000

ascii 'd', hex: 0x64, oct: 0144
	bit chunk 0: 110
	bit chunk 1: 100
	bit chunk 2: 000
...
```