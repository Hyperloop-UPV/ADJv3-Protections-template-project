#include "main.h"
#include "ST-LIB.hpp"
#include "ST-LIB_HIGH/Protections/ProtectionMessages.hpp"
#include "ST-LIB_HIGH/Protections/ProtectionTypes.hpp"
#include "ST-LIB_HIGH/Messages/Messages.hpp"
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

constexpr auto eth_def =
    ST_LIB::EthernetDomain::Ethernet(ETHERNET_PINSET, MAC_ADDRESS, IP_ADDRESS, IP_MASK);

#endif

float sensor_test_val = 0.0f;
#ifdef STLIB_ETH
void order_1001_cb() {}
HeapOrder* order_1001 = nullptr;
void order_1001_init() { order_1001 = new HeapOrder(1001, &order_1001_cb, &sensor_test_val); }
#endif
// inline constexpr auto sensor_prot =
//     ST_LIB::ProtectionADJv3Packet::create_protection<(1 << 13) | 1003, sensor_test_val>(
//         Protections::RuleKind::RANGE, true, 0, 0.0f, 10.0f
//     );

bool emergency_stop = false;
#ifdef STLIB_ETH
void order_1010_cb() {}
HeapOrder* order_1010 = nullptr;
void order_1010_init() { order_1010 = new HeapOrder(1010, &order_1010_cb, &emergency_stop); }
#endif

/* declate protection outside of main with
 inline constexpr, create_protection<
 protection_id(16 bits),
 measurement(variable)>
 (RuleKind(type of prot),
 is_fault(bool), (if faluse -> warning)
 time in microseconds (if != 0 time accumulation),
 firstCrticalValue,
 secondCriticalVAlue(optional, only for range)

*/
 inline constexpr auto stop_prot =
    ST_LIB::ProtectionADJv3Packet::create_protection<(1 << 13) | 1004, emergency_stop>(
        Protections::RuleKind::EQUALS,
        true,
        2'000'000,
        true
    );

float bus_voltage = 24.0f;
#ifdef STLIB_ETH
void order_1011_cb() {}
HeapOrder* order_1011 = nullptr;
void order_1011_init() { order_1011 = new HeapOrder(1011, &order_1011_cb, &bus_voltage); }
#endif
// inline constexpr auto voltage_prot =
//     ST_LIB::ProtectionADJv3Packet::create_protection<(1 << 13) | 1005, bus_voltage>(
//         Protections::RuleKind::BELOW, true, 0, 12.0f
//     );
//    ### TimeAccumulation sensor  ###
// float motor_temperature = 25.0f;
// void order_1012_cb() {}
// HeapOrder *order_1012 = nullptr;
// void order_1012_init() {
//     order_1012 = new HeapOrder(1012, &order_1012_cb);
// }
// inline constexpr auto motor_prot =
//     ST_LIB::ProtectionADJv3Packet::create_protection<1006, motor_temperature>(
//         Protections::RuleKind::ABOVE, true, 1, 80.0f
//     );
// float sensor_test_val = 0.0f;
// StackOrder S_order_1001(1001, &sensor_test_val);
// inline constexpr auto sensor_prot = Protections::protection<"sensor_test_val", 1003,
// sensor_test_val>(
//     Protections::Rules::range(0.0f, 10.0f)
// );
using tmBoard = ST_LIB::Board<
    ST_LIB::DefaultFaultPolicy,
#ifdef STLIB_ETH
    eth_def,
#endif
    // sensor_prot,
    stop_prot
    // voltage_prot
    >;

int main(void) {
    Hard_fault_check();
    tmBoard::init();

#ifdef STLIB_ETH
    // Initializing orders
    order_1001_init();
    order_1010_init();
    order_1011_init();

    ServerSocket server(IPV4(IP_ADDRESS), 50500); // IP PORT
    Diagnostics::install_ethernet_sink(&server);  // Obligatory line

    Scheduler::register_task(2'000'000, []() {
        static uint32_t counter = 0;
        counter++;
        // create_message(TYPE, Origin , message)
        create_message(ST_LIB::MessageType::INFO, "Main", "Board status: OK");
        if (counter % 3 == 0) {
            create_message(ST_LIB::MessageType::WARNING, "Power", "Voltage check: 24.0V");
        }
    });
#endif

    Scheduler::register_task(1000, []() {}); // this is obligatory to time accumulation  functioning

    for (;;) {
        Scheduler::update(); // this is obligatory to time accumulation  functioning
#ifdef STLIB_ETH
        Ethernet::update();
#endif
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
