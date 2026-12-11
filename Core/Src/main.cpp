#include "main.h"
#include "ST-LIB.hpp"
#include "ST-LIB_HIGH/Protections/ProtectionMessages.hpp"
#include "ST-LIB_HIGH/Protections/ProtectionTypes.hpp"
#include "ST-LIB_HIGH/Messages/Messages.hpp"

#include <cstdint>
#include <type_traits>

// Network configuration (matches boards/TEST/TEST.json)
#define MAC_ADDRESS "68:68:68:68:68:68" 
#define IP_ADDRESS "192.168.1.8"
#define IP_MASK "255.255.0.0"

// Static warehouses required by Packet, Order, and OrderProtocol
const uint16_t MaxTypesPackets = 50;
Packet* Packet::PacketPtrWarehouse[MaxTypesPackets] = {};
#ifdef STLIB_ETH
const uint16_t MaxNumOrders = 50;
Order* Order::OrderPtrWarehouse[MaxNumOrders] = {};
const uint16_t MaxNumSockets = 10;
OrderProtocol* OrderProtocol::sockets[MaxNumSockets] = {};
#endif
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

// ============================================================================
// Measurement variables (boards/TEST/TEST_measurements.json)
// Initialized to safe in-range values so no protection triggers at boot
// ============================================================================
uint8_t state_machine_state = 0;       // 1002 (enum: CONNECTING, CONNECTED, FAULT, HV_ENGAGED)
float sensor_test_val = 5.0f;          // 1003
bool emergency_stop = false;           // 1004
float bus_voltage = 20.0f;             // 1005
int16_t board_temperature = 25;        // 1020
float motor_temperature = 25.0f;       // 1021
float bus_current = 0.0f;              // 1022
float brake_pressure = 7.0f;           // 1023
uint32_t isolation_resistance = 10;    // 1024
uint8_t battery_charge = 50;           // 1025
bool contactor_feedback = true;        // 1026
bool cooling_enabled = true;           // 1027
uint8_t fault_code = 0;                // 1028 (enum: NONE, SENSOR, COMMUNICATION, POWER)
int8_t signal_strength = -50;          // 1029
uint16_t sensor_raw = 2000;            // 1030
int32_t position_offset = 0;           // 1031
int64_t encoder_position = 0;          // 1032
uint64_t uptime_ticks = 0;             // 1033
double distance_travelled = 0.0;       // 1034
float vibration = 0.0f;                // 1035
uint32_t heartbeat_counter = 0;        // 1036
uint8_t test_mode = 0;                 // 1037 (enum: IDLE, MANUAL, AUTOMATIC, DIAGNOSTIC)

#ifdef STLIB_ETH
// Payloads for multi-variable orders
struct PowerValuesPayload {
    float bus_voltage;
    float bus_current;
    uint8_t battery_charge;
    uint32_t isolation_resistance;
} power_values_payload{};

struct ThermalValuesPayload {
    int16_t board_temperature;
    float motor_temperature;
    bool cooling_enabled;
} thermal_values_payload{};

struct SafetyValuesPayload {
    bool emergency_stop;
    float brake_pressure;
    bool contactor_feedback;
    uint8_t fault_code;
} safety_values_payload{};

// Defining orders
void order_1000_cb() {}
Order* order_1000 = nullptr;
void order_1000_init() { order_1000 = new Order(1000, &order_1000_cb); }

void order_1001_cb() {}
Order* order_1001 = nullptr;
void order_1001_init() { order_1001 = new Order(1001, &order_1001_cb, &sensor_test_val); }

void order_1010_cb() {}
Order* order_1010 = nullptr;
void order_1010_init() { order_1010 = new Order(1010, &order_1010_cb, &emergency_stop); }

void order_1011_cb() {}
Order* order_1011 = nullptr;
void order_1011_init() { order_1011 = new Order(1011, &order_1011_cb, &bus_voltage); }

void order_1100_cb() {}
Order* order_1100 = nullptr;
void order_1100_init() { order_1100 = new Order(1100, &order_1100_cb, &board_temperature); }

void order_1101_cb() {}
Order* order_1101 = nullptr;
void order_1101_init() { order_1101 = new Order(1101, &order_1101_cb, &motor_temperature); }

void order_1102_cb() {}
Order* order_1102 = nullptr;
void order_1102_init() { order_1102 = new Order(1102, &order_1102_cb, &bus_current); }

void order_1103_cb() {}
Order* order_1103 = nullptr;
void order_1103_init() { order_1103 = new Order(1103, &order_1103_cb, &brake_pressure); }

void order_1104_cb() {}
Order* order_1104 = nullptr;
void order_1104_init() { order_1104 = new Order(1104, &order_1104_cb, &isolation_resistance); }

void order_1105_cb() {}
Order* order_1105 = nullptr;
void order_1105_init() { order_1105 = new Order(1105, &order_1105_cb, &battery_charge); }

void order_1106_cb() {}
Order* order_1106 = nullptr;
void order_1106_init() { order_1106 = new Order(1106, &order_1106_cb, &contactor_feedback); }

void order_1107_cb() {}
Order* order_1107 = nullptr;
void order_1107_init() { order_1107 = new Order(1107, &order_1107_cb, &cooling_enabled); }

void order_1108_cb() {}
Order* order_1108 = nullptr;
void order_1108_init() { order_1108 = new Order(1108, &order_1108_cb, &fault_code); }

void order_1109_cb() {}
Order* order_1109 = nullptr;
void order_1109_init() { order_1109 = new Order(1109, &order_1109_cb, &signal_strength); }

void order_1110_cb() {}
Order* order_1110 = nullptr;
void order_1110_init() { order_1110 = new Order(1110, &order_1110_cb, &sensor_raw); }

void order_1111_cb() {}
Order* order_1111 = nullptr;
void order_1111_init() { order_1111 = new Order(1111, &order_1111_cb, &position_offset); }

void order_1112_cb() {}
Order* order_1112 = nullptr;
void order_1112_init() { order_1112 = new Order(1112, &order_1112_cb, &encoder_position); }

void order_1113_cb() {}
Order* order_1113 = nullptr;
void order_1113_init() { order_1113 = new Order(1113, &order_1113_cb, &uptime_ticks); }

void order_1114_cb() {}
Order* order_1114 = nullptr;
void order_1114_init() { order_1114 = new Order(1114, &order_1114_cb, &distance_travelled); }

void order_1115_cb() {}
Order* order_1115 = nullptr;
void order_1115_init() { order_1115 = new Order(1115, &order_1115_cb, &vibration); }

void order_1116_cb() {}
Order* order_1116 = nullptr;
void order_1116_init() { order_1116 = new Order(1116, &order_1116_cb, &heartbeat_counter); }

void order_1117_cb() {}
Order* order_1117 = nullptr;
void order_1117_init() { order_1117 = new Order(1117, &order_1117_cb, &test_mode); }

void order_1118_cb() {
    bus_voltage = power_values_payload.bus_voltage;
    bus_current = power_values_payload.bus_current;
    battery_charge = power_values_payload.battery_charge;
    isolation_resistance = power_values_payload.isolation_resistance;
}
Order* order_1118 = nullptr;
void order_1118_init() { order_1118 = new Order(1118, &order_1118_cb, &power_values_payload); }

void order_1119_cb() {
    board_temperature = thermal_values_payload.board_temperature;
    motor_temperature = thermal_values_payload.motor_temperature;
    cooling_enabled = thermal_values_payload.cooling_enabled;
}
Order* order_1119 = nullptr;
void order_1119_init() { order_1119 = new Order(1119, &order_1119_cb, &thermal_values_payload); }

void order_1120_cb() {
    emergency_stop = safety_values_payload.emergency_stop;
    brake_pressure = safety_values_payload.brake_pressure;
    contactor_feedback = safety_values_payload.contactor_feedback;
    fault_code = safety_values_payload.fault_code;
}
Order* order_1120 = nullptr;
void order_1120_init() { order_1120 = new Order(1120, &order_1120_cb, &safety_values_payload); }

void order_1121_cb() {}
Order* order_1121 = nullptr;
void order_1121_init() { order_1121 = new Order(1121, &order_1121_cb, &state_machine_state); }

void order_1122_cb() {}
Order* order_1122 = nullptr;
void order_1122_init() { order_1122 = new Order(1122, &order_1122_cb); }

void order_1123_cb() {}
Order* order_1123 = nullptr;
void order_1123_init() { order_1123 = new Order(1123, &order_1123_cb); }
#endif

// Macro done by Andreu to ease protection creation
// ONLY FOR BELOW, ABOVE, EQUALS, NOT_EQUALS
#define Macro_create_protect(                                                                \
    name_prote, POS, ID_MEASUREMENT, VAR_TO_MEASUREMENT, TYPE_PROT, WARNING_OR_FAULT,        \
    TIME_US, UNIC_CRITICAL_VAL                                                               \
)                                                                                            \
    inline constexpr auto name_prote =                                                       \
        ST_LIB::ProtectionPacket::create_protection<                                         \
            (static_cast<uint16_t>(POS) << 13) | static_cast<uint16_t>(ID_MEASUREMENT),      \
            VAR_TO_MEASUREMENT>(                                                             \
            Protections::RuleKind::TYPE_PROT,                                                \
            WARNING_OR_FAULT,                                                                \
            TIME_US,                                                                         \
            static_cast<std::remove_cvref_t<decltype(VAR_TO_MEASUREMENT)>>(UNIC_CRITICAL_VAL)\
        )

// This is for the range_protect
#define Macro_create_range_protect(                                                           \
    name_prote, POS, ID_MEASUREMENT, VAR_TO_MEASUREMENT, WARNING_OR_FAULT, TIME_US,           \
    FIRST_CRITICAL_VAL, LAST_CRITICAL_VAL                                                     \
)                                                                                             \
    inline constexpr auto name_prote =                                                        \
        ST_LIB::ProtectionPacket::create_protection<                                          \
            (static_cast<uint16_t>(POS) << 13) | static_cast<uint16_t>(ID_MEASUREMENT),       \
            VAR_TO_MEASUREMENT>(                                                              \
            Protections::RuleKind::RANGE,                                                     \
            WARNING_OR_FAULT,                                                                 \
            TIME_US,                                                                          \
            static_cast<std::remove_cvref_t<decltype(VAR_TO_MEASUREMENT)>>(FIRST_CRITICAL_VAL),\
            static_cast<std::remove_cvref_t<decltype(VAR_TO_MEASUREMENT)>>(LAST_CRITICAL_VAL) \
        )

// 1002: state_machine_state
Macro_create_protect(state_machine_state_prot_1, 1, 1002, state_machine_state, EQUALS, true, 0, 2);

// 1003: sensor_test_val
Macro_create_range_protect(sensor_test_val_prot_1, 1, 1003, sensor_test_val, true, 0, 0.0f, 10.0f);
Macro_create_range_protect(sensor_test_val_prot_2, 2, 1003, sensor_test_val, false, 0, 1.0f, 9.0f);

// 1004: emergency_stop
Macro_create_protect(emergency_stop_prot_1, 1, 1004, emergency_stop, EQUALS, true, 0, true);

// 1005: bus_voltage
Macro_create_protect(bus_voltage_prot_1, 1, 1005, bus_voltage, BELOW, true, 0, 12.0f);
Macro_create_protect(bus_voltage_prot_2, 2, 1005, bus_voltage, ABOVE, true, 0, 28.0f);
Macro_create_protect(bus_voltage_prot_3, 3, 1005, bus_voltage, BELOW, false, 0, 14.0f);
Macro_create_protect(bus_voltage_prot_4, 4, 1005, bus_voltage, ABOVE, false, 0, 26.0f);

// 1020: board_temperature
Macro_create_range_protect(board_temperature_prot_1, 1, 1020, board_temperature, true, 0, -20, 85);
Macro_create_range_protect(board_temperature_prot_2, 2, 1020, board_temperature, false, 0, -10, 70);

// 1021: motor_temperature
Macro_create_protect(motor_temperature_prot_1, 1, 1021, motor_temperature, ABOVE, true, 0, 100.0f);
Macro_create_protect(motor_temperature_prot_2, 2, 1021, motor_temperature, ABOVE, false, 0, 80.0f);

// 1022: bus_current
Macro_create_range_protect(bus_current_prot_1, 1, 1022, bus_current, true, 0, -100.0f, 100.0f);
Macro_create_range_protect(bus_current_prot_2, 2, 1022, bus_current, false, 0, -80.0f, 80.0f);

// 1023: brake_pressure
Macro_create_protect(brake_pressure_prot_1, 1, 1023, brake_pressure, BELOW, true, 0, 4.0f);
Macro_create_protect(brake_pressure_prot_2, 2, 1023, brake_pressure, ABOVE, true, 0, 10.0f);
Macro_create_protect(brake_pressure_prot_3, 3, 1023, brake_pressure, BELOW, false, 0, 5.0f);
Macro_create_protect(brake_pressure_prot_4, 4, 1023, brake_pressure, ABOVE, false, 0, 9.0f);

// 1024: isolation_resistance
Macro_create_protect(isolation_resistance_prot_1, 1, 1024, isolation_resistance, BELOW, true, 0, 1);
Macro_create_protect(isolation_resistance_prot_2, 2, 1024, isolation_resistance, BELOW, false, 0, 2);

// 1025: battery_charge
Macro_create_protect(battery_charge_prot_1, 1, 1025, battery_charge, BELOW, true, 0, 10);
Macro_create_protect(battery_charge_prot_2, 2, 1025, battery_charge, ABOVE, true, 0, 100);
Macro_create_protect(battery_charge_prot_3, 3, 1025, battery_charge, BELOW, false, 0, 20);

// 1026: contactor_feedback
Macro_create_protect(contactor_feedback_prot_1, 1, 1026, contactor_feedback, EQUALS, true, 0, false);

// 1027: cooling_enabled
Macro_create_protect(cooling_enabled_prot_1, 1, 1027, cooling_enabled, EQUALS, false, 0, false);

// 1028: fault_code
Macro_create_protect(fault_code_prot_1, 1, 1028, fault_code, EQUALS, false, 0, 1);
Macro_create_protect(fault_code_prot_2, 2, 1028, fault_code, EQUALS, true, 0, 2);
Macro_create_protect(fault_code_prot_3, 3, 1028, fault_code, EQUALS, true, 0, 3);

// 1029: signal_strength
Macro_create_range_protect(signal_strength_prot_1, 1, 1029, signal_strength, true, 0, -100, -20);
Macro_create_protect(signal_strength_prot_2, 2, 1029, signal_strength, BELOW, false, 0, -80);

// 1030: sensor_raw
Macro_create_range_protect(sensor_raw_prot_1, 1, 1030, sensor_raw, true, 0, 100, 4000);
Macro_create_range_protect(sensor_raw_prot_2, 2, 1030, sensor_raw, false, 0, 200, 3900);

// 1031: position_offset
Macro_create_range_protect(position_offset_prot_1, 1, 1031, position_offset, true, 0, -10000, 10000);

// 1032: encoder_position
Macro_create_range_protect(encoder_position_prot_1, 1, 1032, encoder_position, true, 0, -1000000, 1000000);

// 1033: uptime_ticks
Macro_create_protect(uptime_ticks_prot_1, 1, 1033, uptime_ticks, ABOVE, false, 0, 1000000000ULL);

// 1034: distance_travelled
Macro_create_protect(distance_travelled_prot_1, 1, 1034, distance_travelled, BELOW, true, 0, 0.0);
Macro_create_protect(distance_travelled_prot_2, 2, 1034, distance_travelled, ABOVE, false, 0, 10000.0);

// 1035: vibration
Macro_create_protect(vibration_prot_1, 1, 1035, vibration, ABOVE, true, 0, 5.0f);
Macro_create_protect(vibration_prot_2, 2, 1035, vibration, ABOVE, false, 0, 2.0f);

// 1037: test_mode
Macro_create_protect(test_mode_prot_1, 1, 1037, test_mode, EQUALS, false, 0, 3);

constexpr ST_LIB::DigitalOutputDomain::DigitalOutput led_def{ST_LIB::PB0};
ST_LIB::DigitalOutputDomain::Instance* led = nullptr;

void on_fault_enter() {
    led->toggle();
}

using tmBoard = ST_LIB::Board<
    ST_LIB::FaultPolicyNoMachine<on_fault_enter>,
#ifdef STLIB_ETH
    eth_def,
#endif
    state_machine_state_prot_1,
    sensor_test_val_prot_1,
    sensor_test_val_prot_2,
    emergency_stop_prot_1,
    bus_voltage_prot_1,
    bus_voltage_prot_2,
    bus_voltage_prot_3,
    bus_voltage_prot_4,
    board_temperature_prot_1,
    board_temperature_prot_2,
    motor_temperature_prot_1,
    motor_temperature_prot_2,
    bus_current_prot_1,
    bus_current_prot_2,
    brake_pressure_prot_1,
    brake_pressure_prot_2,
    brake_pressure_prot_3,
    brake_pressure_prot_4,
    isolation_resistance_prot_1,
    isolation_resistance_prot_2,
    battery_charge_prot_1,
    battery_charge_prot_2,
    battery_charge_prot_3,
    contactor_feedback_prot_1,
    cooling_enabled_prot_1,
    fault_code_prot_1,
    fault_code_prot_2,
    fault_code_prot_3,
    signal_strength_prot_1,
    signal_strength_prot_2,
    sensor_raw_prot_1,
    sensor_raw_prot_2,
    position_offset_prot_1,
    encoder_position_prot_1,
    uptime_ticks_prot_1,
    distance_travelled_prot_1,
    distance_travelled_prot_2,
    vibration_prot_1,
    vibration_prot_2,
    test_mode_prot_1,
    led_def>;

int main(void) {
    Hard_fault_check();
    tmBoard::init();
    led = &tmBoard::instance_of<led_def>();

#ifdef STLIB_ETH
    // Initializing orders
    order_1000_init();
    order_1001_init();
    order_1010_init();
    order_1011_init();
    order_1100_init();
    order_1101_init();
    order_1102_init();
    order_1103_init();
    order_1104_init();
    order_1105_init();
    order_1106_init();
    order_1107_init();
    order_1108_init();
    order_1109_init();
    order_1110_init();
    order_1111_init();
    order_1112_init();
    order_1113_init();
    order_1114_init();
    order_1115_init();
    order_1116_init();
    order_1117_init();
    order_1118_init();
    order_1119_init();
    order_1120_init();
    order_1121_init();
    order_1122_init();
    order_1123_init();

    ServerSocket server(IPV4(IP_ADDRESS), 50500);
    Diagnostics::install_ethernet_sink(&server);
#endif

    // Obligatory for Scheduler time accumulation / global tick updates
    Scheduler::register_task(20000, []() {});

    for (;;) {
        Scheduler::update();
#ifdef STLIB_ETH
        Ethernet::update();
#endif
        tmBoard::evaluate_protections();
        Diagnostics::Hub::flush();
    }
}

extern "C" void Error_Handler(void) {
    PANIC("HAL error handler triggered");
    while (1) {
    }
}
