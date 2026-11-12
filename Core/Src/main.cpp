#include "main.h"
#include "ST-LIB.hpp"
#include "ST-LIB_HIGH/Protections/ProtectionMessages.hpp"
#include "ST-LIB_HIGH/Protections/ProtectionTypes.hpp"
#define MAC_ADDRESS "00:80:e1:00:01:07"
#define IP_ADDRESS "192.168.1.8"
#define IP_MASK "255.255.0.0"
#include <string>


#ifdef STLIB_ETH
#if defined(USE_PHY_LAN8742) || defined(USE_PHY_LAN8700)
#define ETHERNET_PINSET ST_LIB::EthernetDomain::PINSET_H10
#elif defined(USE_PHY_KSZ8041)
#define ETHERNET_PINSET ST_LIB::EthernetDomain::PINSET_H11
#else
#error "No PHY selected for Ethernet pinset selection"
#endif

constexpr auto eth_def = ST_LIB::EthernetDomain::Ethernet(
    ETHERNET_PINSET,
    MAC_ADDRESS,
    IP_ADDRESS,
    IP_MASK
);

#endif
// constexpr ST_LIB::DigitalOutputDomain::DigitalOutput led_def_red{ST_LIB::PB14};
// constexpr ST_LIB::DigitalOutputDomain::DigitalOutput led_def_green{ST_LIB::PB0};
// ST_LIB::DigitalOutputDomain::Instance *led_red;
// ST_LIB::DigitalOutputDomain::Instance *led_green;


float sensor_test_val = 0.0f;
void order_1001_cb() {
    INFO("%f", sensor_test_val);
}
HeapOrder *order_1001 = nullptr;
void order_1001_init() {
    order_1001 = new HeapOrder(1001, &order_1001_cb, &sensor_test_val);
}
inline constexpr auto sensor_prot = Protections::protection<"sensor_test_val", 1003, sensor_test_val>(
    Protections::Rules::range(0.0f, 10.0f)
);

// bool emergency_stop = false;
// void order_1010_cb() {}
// HeapOrder *order_1010 = nullptr;
// void order_1010_init() {
//     order_1010 = new HeapOrder(1010, &order_1010_cb);
// }
// inline constexpr auto estop_prot = Protections::protection<"emergency_stop", 1004, emergency_stop>(
//     Protections::Rules::equals(true)
// );    

// float bus_voltage = 24.0f;
// void order_1011_cb() {}
// HeapOrder *order_1011 = nullptr;
// void order_1011_init() {
//     order_1011 = new HeapOrder(1011, &order_1011_cb);
// }
// inline constexpr auto voltage_prot = Protections::protection<"bus_voltage", 1005, bus_voltage>(
//     Protections::Rules::below(12.0f)
// );

// float motor_temperature = 25.0f;
// void order_1012_cb() {}
// HeapOrder *order_1012 = nullptr;
// void order_1012_init() {
//     order_1012 = new HeapOrder(1012, &order_1012_cb);
// }
// inline constexpr auto motor_prot = Protections::protection<"motor_temp", 1006, motor_temperature>(
//     Protections::Rules::time_accumulation(80.0f, 0.000001f)
// );
// float sensor_test_val = 0.0f;
// StackOrder S_order_1001(1001, &sensor_test_val);
// inline constexpr auto sensor_prot = Protections::protection<"sensor_test_val", 1003, sensor_test_val>(
//     Protections::Rules::range(0.0f, 10.0f)
// );
using tmBoard = ST_LIB::Board<ST_LIB::DefaultFaultPolicy,
#ifdef STLIB_ETH
    eth_def,
#endif
    sensor_prot
    //  estop_prot,
    //  voltage_prot,
    //  motor_prot
>;

int main(void) {
    Hard_fault_check();
    tmBoard::init();

    order_1001_init();
    // order_1010_init();
    // order_1011_init();
    // order_1012_init();

    ServerSocket server(IPV4(IP_ADDRESS), 50500);
    Diagnostics::install_ethernet_sink(&server);

    for (;;) {
        Ethernet::update();
        tmBoard::evaluate_protections();
        Diagnostics::Hub::flush();
    }
}
// Tcp funciona perfectamente con protections, mensajes, validacion de hash,
extern "C" void Error_Handler(void) {
    PANIC("HAL error handler triggered");
    while (1) {
    }
}
