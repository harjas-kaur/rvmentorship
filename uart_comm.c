#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <termios.h>
#include <sys/select.h>

#define BUFFER_SIZE 256
#define READ_TIMEOUT_SEC 5

int configure_uart(int fd)
{
    struct termios tty;

    /*
       uses tcgetattr() to get the current UART settings from the device.
       This is done first so that existing settings can be modified instead
       of creating everything from scratch, which helps avoid unexpected issues.
    */
    if (tcgetattr(fd, &tty) != 0)
    {
        perror("error getting uart attributes");
        return -1;
    }

    /*
       uses cfsetispeed() and cfsetospeed() to set UART baud rate to 115200.
       The UART is configured in 8N1 mode, meaning 8 data bits, no parity,
       and 1 stop bit, which is commonly used in UART communication.
    */
    cfsetispeed(&tty, B115200);
    cfsetospeed(&tty, B115200);

    tty.c_cflag &= ~PARENB;
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;

    /*
       uses CLOCAL and CREAD to make UART communication work properly.
       CREAD allows the system to receive incoming data, while CLOCAL
       ignores modem-related control signals which are usually not needed
       for UART devices like USB-to-serial adapters or development boards.
       CRTSCTS is disabled because most UART devices use simple TX/RX communication.
    */
    tty.c_cflag |= (CLOCAL | CREAD);
    tty.c_cflag &= ~CRTSCTS;

    /*
       uses raw input mode by disabling canonical mode, echo, and signals.
       This helps the UART read incoming bytes directly without waiting
       for line endings or showing characters on the terminal.
    */
    tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);

    /*
       uses software flow control disable settings to stop XON/XOFF handling.
       This keeps UART communication simple and prevents software-based
       pausing of data transfer.
    */
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);

    /*
       uses raw output mode so that outgoing UART data is sent directly
       without any extra processing or formatting by the terminal driver.
    */
    tty.c_oflag &= ~OPOST;

    /*
       uses timeout settings to control UART read behavior.
       VMIN is set to 0 so reads do not wait for a fixed number of bytes,
       and VTIME adds a timeout to avoid blocking forever.
    */
    tty.c_cc[VMIN] = 0;
    tty.c_cc[VTIME] = 10;

    /*
       uses tcsetattr() to apply all UART settings immediately.
       If configuration fails, the program prints an error and exits safely.
    */
    if (tcsetattr(fd, TCSANOW, &tty) != 0)
    {
        perror("error setting uart attributes");
        return -1;
    }

    return 0;
}

int main(int argc, char *argv[])
{
    int fd;
    const char *device_path;
    const char *test_message =
        "hello from uart via termios!\n";

    char buffer[BUFFER_SIZE];

    /*
       uses command-line argument checking to make sure the user
       provides a UART device path. This prevents the program from
       running without knowing which serial device to communicate with.
    */
    if (argc != 2)
    {
        fprintf(stderr,
                "usage: %s <uart_device>\n"
                "example: %s /dev/ttyUSB0\n",
                argv[0], argv[0]);
        return EXIT_FAILURE;
    }

    device_path = argv[1];

    /*
       uses open() to access the UART device in read and write mode.
       O_NOCTTY prevents the serial port from becoming the controlling terminal,
       and O_NONBLOCK avoids the program getting stuck while opening the device.
    */
    fd = open(device_path,
              O_RDWR | O_NOCTTY | O_NONBLOCK);

    if (fd < 0)
    {
        fprintf(stderr,
                "failed to open uart device '%s': %s\n",
                device_path,
                strerror(errno));

        /*
           uses extra error handling for permission problems because
           serial devices may require dialout group access in Linux.
        */
        if (errno == EACCES)
        {
            fprintf(stderr,
                    "permission denied\n"
                    "try: sudo usermod -a -G dialout $USER\n");
        }

        return EXIT_FAILURE;
    }

    /*
       uses configure_uart() to apply all UART communication settings
       before starting transmission and reception of data.
    */
    if (configure_uart(fd) != 0)
    {
        close(fd);
        return EXIT_FAILURE;
    }

    /*
       uses write() to transmit a simple test message over UART.
       This helps verify that the UART connection is working
       and that data can be sent successfully.
    */
    ssize_t bytes_written =
        write(fd,
              test_message,
              strlen(test_message));

    if (bytes_written < 0)
    {
        perror("uart write failed");
        close(fd);
        return EXIT_FAILURE;
    }

    printf("sent: %s", test_message);

    /*
       uses select() to wait for incoming UART data with a timeout.
       fd_set stores the UART file descriptor and timeval sets how long
       the program should wait. This avoids the program waiting forever
       if no incoming data is received.
    */
    fd_set readfds;
    struct timeval timeout;

    FD_ZERO(&readfds);
    FD_SET(fd, &readfds);

    timeout.tv_sec = READ_TIMEOUT_SEC;
    timeout.tv_usec = 0;

    printf("waiting for data (%d sec timeout)...\n",
           READ_TIMEOUT_SEC);

    int activity =
        select(fd + 1,
               &readfds,
               NULL,
               NULL,
               &timeout);

    if (activity < 0)
    {
        perror("select failed");
        close(fd);
        return EXIT_FAILURE;
    }
    else if (activity == 0)
    {
        printf("no data received (timeout)\n");
    }
    else
    {
        /*
           uses read() to receive incoming UART data into a buffer.
           If reading fails, perror() prints the error and the program
           exits safely. '\0' is added so the received bytes become
           a proper string before printing to the console.
        */
        ssize_t bytes_read =
            read(fd,
                 buffer,
                 sizeof(buffer) - 1);

        if (bytes_read < 0)
        {
            perror("uart read failed");
            close(fd);
            return EXIT_FAILURE;
        }

        buffer[bytes_read] = '\0';

        printf("received (%zd bytes):\n%s\n",
               bytes_read,
               buffer);
    }

    /*
       uses close() to release the UART device after communication
       is finished so that system resources are cleaned up properly.
    */
    close(fd);

    return EXIT_SUCCESS;
}