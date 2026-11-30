#pragma once

// Values that earlier firmware announced to Home Assistant and that are no longer selected.
// Home Assistant removes an entity only when the device discovery sends its component with nothing but its
// platform ({"p":"sensor"}); a component that is just left out stays as a stale entity.
// When you deselect a value in the definition file, add its key (makeJsonKey() of the label) and platform here.
// A key that is selected again is not sent for removal (see streamDeviceDiscoveryPayload()).

struct RetiredComponent
{
  const char *key;
  const char *platform;
};

// Deselected 2026-11-30 (espa-iry): conversion not proven for this model, or no meaning without a room sensor
static const RetiredComponent retiredComponents[] = {
    {"target_evap_temp", "sensor"},
    {"target_cond_temp", "sensor"},
    {"compressor_outlet_temperature", "sensor"},
    {"fan_1_step", "sensor"},
    {"indoor_ambient_temp_r1t", "sensor"},
    {"rt_setpoint", "sensor"},
};
