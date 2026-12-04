#include "main.h"
#include "ST-LIB.hpp"
#include "ST-LIB_HIGH/Protections/ProtectionMessages.hpp"
#include "ST-LIB_HIGH/Protections/ProtectionTypes.hpp"
#include "ST-LIB_HIGH/Messages/Messages.hpp"
#include <string>


//PLS DON'T LOST TIME AND SEE THE MAC_ADDRES OF THE NUCLEO 
#define MAC_ADDRESS "38:a7:46:6e:82:d1" 
#define IP_ADDRESS "192.168.1.8"
#define IP_MASK "255.255.0.0"

// All this values are needed because of the structure how packets and orders work (to optimize memory management)
const uint16_t MaxTypesPackets = 50;
Packet* Packet::PacketPtrWarehouse[MaxTypesPackets] = {};
const uint16_t MaxNumOrders = 50;
Order* Order::OrderPtrWarehouse[MaxNumOrders] = {};
const uint16_t MaxNumSockets = 10;
OrderProtocol* OrderProtocol::sockets[MaxNumSockets] = {};
const ST_LIB::MessageKindValues_t ST_LIB::MessageKindValues = {
    .val = {.INFO = 12, .WARNING = 11, .FAULT = 10, .PANIC = 13}
};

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
// defining orders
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




// Macro done by Andreu to ease protection creation
//ONLY FOR BELOW, ABOVE, EQUAL, NOT, EQUAL
#define Macro_create_protect(name_prote, ID_MEASURAMENT, VAR_TO_MEASUREMENT, \
                            TYPE_PROT, WARNING_OR_FAULT, TIME_US, UNIC_CRITICAL_VAL) \
    inline constexpr auto name_prote =                                        \
        ST_LIB::ProtectionPacket::create_protection<                          \
            (1 << 13) | (ID_MEASURAMENT),                                     \
            VAR_TO_MEASUREMENT>(                                              \
            Protections::RuleKind::TYPE_PROT,                                 \
            WARNING_OR_FAULT,                                                 \
            TIME_US,                                                          \
            UNIC_CRITICAL_VAL)
Macro_create_protect(voltage_prot, 1005, bus_voltage, BELOW, true, 100000, 12.0f);
Macro_create_protect(stop_prot, 1004, emergency_stop, EQUALS, true, 2, true);

//this is for the range_protect 
#define Macro_create_range_protect(name_prote, ID_MEASUREMENT, VAR_TO_MEASUREMENT, \
                                   WARNING_OR_FAULT, TIME_US,                       \
                                   FIRST_CRITICAL_VAL, LAST_CRITICAL_VAL)           \
    inline constexpr auto name_prote =                                              \
        ST_LIB::ProtectionPacket::create_protection<                                \
            (1 << 13) | (ID_MEASUREMENT),                                           \
            VAR_TO_MEASUREMENT>(                                                    \
            Protections::RuleKind::RANGE,                                           \
            WARNING_OR_FAULT,                                                       \
            TIME_US,                                                                \
            FIRST_CRITICAL_VAL,                                                     \
            LAST_CRITICAL_VAL)
Macro_create_range_protect(x_prot, 1003, x_val, true, 1000000, 0.0f, 10.0f);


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

    Scheduler::register_task(20000, []() {
        // Direct message packet examples (uncomment any to test over TCP):
        // ST_LIB::create_message(ST_LIB::MessageKind::INFO, "Main", "Board status: OK");
        // ST_LIB::create_message(ST_LIB::MessageKind::WARNING, "Main", "Test warning message");
        // ST_LIB::create_message(ST_LIB::MessageKind::FAULT, "Main", "Test fault message");
        // ST_LIB::create_message(ST_LIB::MessageKind::PANIC, "Main", "Test panic message");

        // Or via diagnostic macros (FAULT enters fault state, PANIC halts the board):
        INFO("Test message macro"); 
        WARNING("Test warning macro");
         FAULT("Test fault macro");
         PANIC("Test panic macro");
    }); // this is(register_task) obligatory to time accumulation  functioning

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
