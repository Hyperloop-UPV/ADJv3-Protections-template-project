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

bool emergency_stop = false;
#ifdef STLIB_ETH
void order_1010_cb() {}
Order* order_1010 = nullptr;
void order_1010_init() { order_1010 = new Order(1010, &order_1010_cb, &emergency_stop); }
void order_1011_cb() {}
void order_1001_cb() {}
float bus_voltage = 13.0f;
float x_val = 0.0f;
Order* order_1011 = nullptr;
Order* order_1001 = nullptr;
void order_1001_init() { order_1001 = new Order(1001, &order_1001_cb, &x_val); }
void order_1011_init() { order_1011 = new Order(1011, &order_1011_cb, &bus_voltage); }
#endif

/* declare protection outside of main with
 inline constexpr (to have it compile-time and dont have linker errors)
 using syntax
 create_protection<
 protection_id(16 bits),
 measurement(variable)>
 (RuleKind(type of prot),
 is_fault(bool), (if false -> only warning, else fault)
 time in microseconds (if != 0 time accumulation),
 firstCrticalValue,
 secondCriticalVAlue(optional, only for range)

*/
 inline constexpr auto x_prot =
    ST_LIB::ProtectionPacket::create_protection<(1 << 13) | 1003, x_val>(
        Protections::RuleKind::RANGE,
        false,
        1000000,
        0.0f,
        10.0f
    );
 inline constexpr auto stop_prot =
    ST_LIB::ProtectionPacket::create_protection<(1 << 13) | 1004, emergency_stop>(
        Protections::RuleKind::EQUALS,
        true,
        2,
        true
    );
 inline constexpr auto voltage_prot =
    ST_LIB::ProtectionPacket::create_protection<(1 << 13) | 1005, bus_voltage>(
        Protections::RuleKind::BELOW,
        true,
        20000000,
        12.0f
    );

constexpr ST_LIB::DigitalOutputDomain::DigitalOutput led_def{ST_LIB::PB0};
ST_LIB::DigitalOutputDomain::Instance *led;
void on_fault_enter()
{
    led->toggle();
}

using tmBoard = ST_LIB::Board<
    ST_LIB::FaultPolicyNoMachine<on_fault_enter>,
    // ST_LIB::DefaultFaultPolicy,
#ifdef STLIB_ETH
    eth_def,
#endif
    // sensor_prot,
    stop_prot,
    x_prot,
    voltage_prot,
    led_def
    >;

int main(void) {
    Hard_fault_check();
    tmBoard::init();
    led = &tmBoard::instance_of<led_def>();
#ifdef STLIB_ETH
    // Initializing orders
    order_1010_init();
    order_1011_init();
    order_1001_init();

    ServerSocket server(IPV4(IP_ADDRESS), 50500); // IP PORT
    Diagnostics::install_ethernet_sink(&server);  // Obligatory line
        // ST_LIB::create_message(MessageKind, Origin, message) or (ID, Origin, message)
//         ST_LIB::create_message(ST_LIB::MessageKind::INFO, "Main", "Board status: OK");
#endif

    Scheduler::register_task(2000000, []() {
        // ST_LIB::create_message(ST_LIB::MessageKind::INFO, "OH NOO", "STM32 CRASHED");
        // ST_LIB::create_message(ST_LIB::MessageKind::WARNING, "OH NOO", "Ive skipped macroeconomycs classes");


    }); // this is obligatory to time accumulation  functioning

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
