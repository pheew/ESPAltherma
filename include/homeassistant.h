#include <string>
#include "labeldef.h"

/*
 * Boards whose sendValues() (include/mqtt.h) adds "M5BatV" to the state message.
 * Discovery announces the M5BatV sensor only on these boards: on other boards the state message
 * has no M5BatV, and Home Assistant logs a template error for each message.
 * Keep this list in sync with sendValues().
 */
#if defined(ARDUINO_M5Stick_C_Plus2) || defined(ARDUINO_M5Stick_C) || defined(ARDUINO_M5Stick_S3)
#define HAS_M5_BATTERY_VOLTAGE
#endif

/*
 * Seconds after which Home Assistant marks the device discovery entities unavailable when no
 * state message arrived ("exp_aft" in each sensor and binary_sensor component of the discovery payload). Three times FREQUENCY (src/setup.h),
 * so two missed messages do not make the entities flap; src/main.cpp checks it against FREQUENCY.
 */
#ifndef HA_EXPIRE_AFTER_S
#define HA_EXPIRE_AFTER_S 90
#endif
#define HA_STRINGIFY_(x) #x
#define HA_STRINGIFY(x) HA_STRINGIFY_(x)

/*
 * Sink callback used to stream the Device Discovery payload one chunk at a time.
 */
typedef void (*DiscoverySink)(void *ctx, const char *data, size_t len);

/*
 * Streams the full Device Discovery payload (see
 * https://www.home-assistant.io/integrations/mqtt/#device-discovery-payload) through `sink`,
 * one chunk at a time, and returns the total payload length in bytes.
 * Pass sink == nullptr to only compute the length (needed up-front for MQTT's beginPublish()).
 * The payload is never materialized as one large buffer, keeping heap usage low on the ESP.
 */
size_t streamDeviceDiscoveryPayload(const LabelDef *labels, size_t count, DiscoverySink sink, void *ctx);

/*
 * Turns a LabelDef into a "component" JSON element for inclusion in the "cmp" array of the Device Discovery payload.
 */
std::string makeSensorJson(const LabelDef &label, bool isDiagnostic);

/*
 * Returns sensor properties "p"(latform), "dev_cla" (device_class) and "unit_of_meas"(urement).
 * Sensors with a recognized measurement unit receive a measurement state class when the
 * component JSON is assembled.
 */
std::string getSensorDeviceAndUnit(const LabelDef &label);

/*
 * Returns an optional conversion for the given label.
 */
std::string getConversion(const LabelDef &label);

/*
 * Turns a label name into a JSON-safe key by lowercasing it and replacing spaces with underscores. Uniqueness not guaranteed.
 */
std::string makeJsonKey(const char *input);
