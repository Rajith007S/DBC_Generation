#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#include <sys/socket.h>
#include <sys/ioctl.h>

#include <linux/can.h>
#include <linux/can/raw.h>

#include <net/if.h>

#define CAN_INTERFACE "vcan0"

#define CAN_ID_VEHICLE_DATA   0x100
#define CAN_ID_VEHICLE_STATUS 0x101
#define CAN_ID_AMBIENT_DATA   0x102


static int can_socket_setup(void)
{
    int sock;
    struct ifreq ifr;
    struct sockaddr_can addr;

    sock = socket(PF_CAN, SOCK_RAW, CAN_RAW);

    if (sock < 0)
    {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    strcpy(ifr.ifr_name, CAN_INTERFACE);

    if (ioctl(sock, SIOCGIFINDEX, &ifr) < 0)
    {
        perror("ioctl");
        close(sock);
        exit(EXIT_FAILURE);
    }

    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;

    if (bind(sock,
             (struct sockaddr *)&addr,
             sizeof(addr)) < 0)
    {
        perror("bind");
        close(sock);
        exit(EXIT_FAILURE);
    }

    return sock;
}


static void send_can_frame(int sock,
                           uint32_t can_id,
                           uint8_t *data,
                           uint8_t dlc)
{
    struct can_frame frame;

    memset(&frame, 0, sizeof(frame));

    frame.can_id = can_id;
    frame.can_dlc = dlc;

    memcpy(frame.data, data, dlc);

    if (write(sock, &frame, CAN_MTU) != CAN_MTU)
    {
        perror("CAN write");
    }
}


int main(void)
{
    int sock;

    /*
     * Vehicle values
     */
    double speed = 0.0;
    int rpm = 800;
    double coolant_temperature = 25.0;

    double fuel_level = 100.0;
    double battery_voltage = 13.5;

    double ambient_temperature = 25.0;

    /*
     * Used to make values change smoothly.
     */
    int speed_direction = 1;
    int rpm_direction = 1;
    int temperature_direction = 1;


    sock = can_socket_setup();

    printf("CAN Vehicle Transmitter started on %s\n",
           CAN_INTERFACE);

    printf("Sending DBC-defined vehicle data...\n\n");


    while (1)
    {
        uint8_t data[8];


        /*
         * =====================================================
         * Generate realistic vehicle values
         * =====================================================
         */


        /*
         * Vehicle speed
         */

        speed += 1.0 * speed_direction;

        if (speed >= 120.0)
        {
            speed = 120.0;
            speed_direction = -1;
        }

        if (speed <= 0.0)
        {
            speed = 0.0;
            speed_direction = 1;
        }


        /*
         * Engine RPM follows vehicle speed approximately.
         */

        rpm += 100 * rpm_direction;

        if (rpm >= 5000)
        {
            rpm = 5000;
            rpm_direction = -1;
        }

        if (rpm <= 800)
        {
            rpm = 800;
            rpm_direction = 1;
        }


        /*
         * Coolant temperature
         */

        coolant_temperature +=
            0.2 * temperature_direction;

        if (coolant_temperature >= 95.0)
        {
            coolant_temperature = 95.0;
            temperature_direction = -1;
        }

        if (coolant_temperature <= 70.0)
        {
            coolant_temperature = 70.0;
            temperature_direction = 1;
        }


        /*
         * Fuel slowly decreases.
         */

        fuel_level -= 0.01;

        if (fuel_level <= 0.0)
        {
            fuel_level = 100.0;
        }


        /*
         * Battery voltage varies slightly.
         */

        battery_voltage += 0.01;

        if (battery_voltage >= 14.2)
        {
            battery_voltage = 13.0;
        }


        /*
         * Ambient temperature changes slowly.
         */

        ambient_temperature += 0.1;

        if (ambient_temperature >= 35.0)
        {
            ambient_temperature = 20.0;
        }


        /*
         * =====================================================
         * 0x100 - VehicleData
         *
         * Byte 0-1 : Vehicle Speed
         *            Resolution = 0.1 km/h
         *
         * Byte 2-3 : Engine RPM
         *            Resolution = 1 rpm
         *
         * Byte 4-5 : Coolant Temperature
         *            Resolution = 0.1 °C
         *
         * Byte 6-7 : Reserved
         * =====================================================
         */

        uint16_t speed_raw =
            (uint16_t)(speed * 10.0);

        uint16_t rpm_raw =
            (uint16_t)rpm;

        uint16_t coolant_raw =
            (uint16_t)(coolant_temperature * 10.0);


        memset(data, 0, sizeof(data));


        /*
         * Speed
         */

        data[0] = speed_raw & 0xFF;
        data[1] = (speed_raw >> 8) & 0xFF;


        /*
         * RPM
         */

        data[2] = rpm_raw & 0xFF;
        data[3] = (rpm_raw >> 8) & 0xFF;


        /*
         * Coolant temperature
         */

        data[4] = coolant_raw & 0xFF;
        data[5] = (coolant_raw >> 8) & 0xFF;


        send_can_frame(sock,
                       CAN_ID_VEHICLE_DATA,
                       data,
                       8);


        /*
         * =====================================================
         * 0x101 - VehicleStatus
         *
         * Byte 0   : Fuel Level
         *            Resolution = 0.5 %
         *
         * Byte 1-2 : Battery Voltage
         *            Resolution = 0.01 V
         *
         * Byte 3   : Reserved
         * =====================================================
         */

        uint8_t fuel_raw =
            (uint8_t)(fuel_level / 0.5);

        uint16_t voltage_raw =
            (uint16_t)(battery_voltage / 0.01);


        memset(data, 0, sizeof(data));


        /*
         * Fuel level
         */

        data[0] = fuel_raw;


        /*
         * Battery voltage
         */

        data[1] = voltage_raw & 0xFF;
        data[2] = (voltage_raw >> 8) & 0xFF;


        send_can_frame(sock,
                       CAN_ID_VEHICLE_STATUS,
                       data,
                       4);


        /*
         * =====================================================
         * 0x102 - AmbientData
         *
         * Byte 0-1 : Ambient Temperature
         *            Resolution = 0.1 °C
         * =====================================================
         */

        uint16_t ambient_raw =
            (uint16_t)(ambient_temperature * 10.0);


        memset(data, 0, sizeof(data));


        data[0] = ambient_raw & 0xFF;
        data[1] = (ambient_raw >> 8) & 0xFF;


        send_can_frame(sock,
                       CAN_ID_AMBIENT_DATA,
                       data,
                       2);


        /*
         * Print engineering values.
         */

        printf("Speed: %.1f km/h | "
               "RPM: %d | "
               "Coolant: %.1f C | "
               "Fuel: %.1f %% | "
               "Battery: %.2f V | "
               "Ambient: %.1f C\n",
               speed,
               rpm,
               coolant_temperature,
               fuel_level,
               battery_voltage,
               ambient_temperature);

        fflush(stdout);


        /*
         * 100 ms transmission cycle.
         */

        usleep(100000);
    }


    close(sock);

    return 0;
}
