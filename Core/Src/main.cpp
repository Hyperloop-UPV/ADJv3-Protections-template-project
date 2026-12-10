
#include "main.h"
#include "ST-LIB.hpp"

#include "ST-LIB_HIGH/Protections/ProtectionMessages.hpp"
#include "ST-LIB_HIGH/Protections/ProtectionTypes.hpp"
#include "ST-LIB_HIGH/Messages/Messages.hpp"
#include <cstring>
#include <string>

//PLS DON'T LOST TIME AND SEE THE MAC_ADDRES OF THE NUCLEO 
#define MAC_ADDRESS "38:a7:46:6e:82:d2" 
#define IP_ADDRESS "192.168.1.9"
#define IP_MASK "255.255.0.0"
#define FRECUENCIA_CUIDADO 100000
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
constexpr uint16_t battery_telemetry_packet_count = 10;
constexpr size_t battery_telemetry_payload_size = sizeof(uint16_t) + sizeof(float);
uint8_t battery_telemetry_payloads[battery_telemetry_packet_count]
                                  [battery_telemetry_payload_size] = {};
Packet* battery_telemetry_packets[battery_telemetry_packet_count] = {};
DatagramSocket* telemetry_udp = nullptr;
Order* order_1011 = nullptr;
Order* order_1001 = nullptr;
void order_1001_init() { order_1001 = new Order(1001, &order_1001_cb, &x_val); }
void order_1011_init() { order_1011 = new Order(1011, &order_1011_cb, &bus_voltage); }
#endif



//dada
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
    //./hyper build main --preset board-debug-eth-ksz8041
    ServerSocket server(IPV4(IP_ADDRESS), 50500); // IP PORT
    Diagnostics::install_ethernet_sink(&server);  // Obligatory line

    for (uint16_t i = 0; i < battery_telemetry_packet_count; ++i) {
        const uint16_t packet_id = static_cast<uint16_t>(1551U + i);
        std::memcpy(battery_telemetry_payloads[i], &packet_id, sizeof(packet_id));
        battery_telemetry_packets[i] = new Packet(
            packet_id,
            battery_telemetry_payloads[i],
            battery_telemetry_payload_size
        );
    }

    telemetry_udp =
        new DatagramSocket(IPV4(IP_ADDRESS), 50400, IPV4("192.168.0.9"), 50400);
    Scheduler::register_task(FRECUENCIA_CUIDADO, []() {
        bool send_failed = false;
        for (uint16_t i = 0; i < battery_telemetry_packet_count; ++i) {
            const float telemetry_value = bus_voltage + static_cast<float>(i + 1);
            std::memcpy(
                battery_telemetry_payloads[i] + sizeof(uint16_t),
                &telemetry_value,
                sizeof(telemetry_value)
            );
            if (!telemetry_udp->send_packet(*battery_telemetry_packets[i])) {
                send_failed = true;
            }
        }
        if (send_failed) {
            WARNING("Failed to send one or more UDP battery telemetry packets");
        }
    });
#endif

    Scheduler::register_task(20000, []() {

        //INFO("Test message macro"); 
        //WARNING("Test warning macro";

    }); // this is(register_task) obligatory to time accumulation  functioning
    HAL_Delay(10000);

    FAULT("hola buenas tardes");
#ifdef STLIB_ETH
    Ethernet::update();
#endif
    Diagnostics::Hub::flush();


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
