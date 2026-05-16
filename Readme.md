# UART Communication using termios API

![program output](output_ss.png)

This project demonstrates UART communication in Linux using the `termios` API.  
The program configures a UART interface, sends a test message, waits for incoming data using a timeout mechanism, and prints received data to the terminal.
---

## Testing Using socat (Virtual UART)

The project can be tested without physical hardware using `socat`, which creates a pair of connected virtual UART devices.

### Install socat

```bash
sudo apt update
sudo apt install socat
```

### Create Virtual UART Pair

Run:

```bash
socat -d -d PTY,raw,echo=0 PTY,raw,echo=0
```

Example output:

```txt
PTY is /dev/pts/3
PTY is /dev/pts/4
```

These two ports behave like connected UART interfaces.

### Run the UART Program

Open a second terminal and run:

```bash
./uart_comm /dev/pts/3
```

### Send Test Data

Open a third terminal and send data:

```bash
echo "hello back" > /dev/pts/4
```

Expected output:

```txt
sent: hello from uart via termios!
waiting for data (5 sec timeout)...
received (11 bytes):
hello back
```

This testing method is useful for verifying UART transmission and reception without requiring a hardware board.

---

## Testing with Arduino (COM13)

The UART program was also tested using an Arduino board connected through `COM13` on Windows.

### Finding the COM Port

In Windows Device Manager, the Arduino appeared as:

```txt
COM13
```

Since the program runs in WSL, the serial port must be connected to Linux using serial forwarding or direct serial device support.

### Arduino Test Setup

The Arduino was programmed to send serial messages continuously using the following sketch:

```cpp
void setup()
{
    Serial.begin(115200);
}

void loop()
{
    Serial.println("hello from arduino");
    delay(1000);
}
```

Baud rate was kept at:

```txt
115200
```

to match the UART configuration used in the Linux program.

### Running the Program

After identifying the mapped serial device in Linux:

```bash
ls /dev/tty*
```

the UART program can be run as:

```bash
./uart_comm /dev/ttyS0
```

or the detected UART device:

```bash
./uart_comm /dev/ttyUSB0
```

Example output:

```txt
sent: hello from uart via termios!
waiting for data (5 sec timeout)...
received (20 bytes):
hello from arduino
```

This test verifies that the UART interface can successfully communicate with an external hardware board and receive serial data correctly.