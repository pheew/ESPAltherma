// Snapshot test of the Home Assistant device discovery for the selected definition (ERGA E, src/setup.h).
// Home Assistant automations, templates and history depend on the entity IDs: a change here must be on purpose.
// Built natively without a board macro, so like the AtomS3: no battery, M5BatV is sent for removal only.
#include <string>
#include <cstring>
#include <unity.h>

#include "homeassistant.h"
#include "def/Altherma(ERGA E EHV-EHB-EHVZ E_EJ series 04-08kW).h"
#include "../../src/homeassistant.cpp"

struct Entity
{
  const char *key;
  const char *platform;
};

// Snapshot taken 2026-11-30: the 42 entities from before (Home Assistant and meanderlaan use them) and the 9
// added with espa-iry.
static const Entity expected[] = {
    {"wifirssi", "sensor"},
    {"freemem", "sensor"},
    {"operation_mode", "sensor"},
    {"startup_control", "binary_sensor"},
    {"defrost_operation", "binary_sensor"},
    {"demand_signal", "binary_sensor"},
    {"low_noise_control", "binary_sensor"},
    {"error_type", "sensor"},
    {"error_code", "sensor"},
    {"r1toutdoor_air_temp", "sensor"},
    {"discharge_pipe_temp", "sensor"},
    {"suction_pipe_temp", "sensor"},
    {"heat_exchanger_midtemp", "sensor"},
    {"inv_primary_current_a", "sensor"},
    {"inv_secondary_current_a", "sensor"},
    {"inv_frequency_rps", "sensor"},
    {"4_way_valve", "binary_sensor"},
    {"pressure", "sensor"},
    {"iu_operation_mode", "sensor"},
    {"thermostat_onoff", "binary_sensor"},
    {"freeze_protection", "binary_sensor"},
    {"silent_mode", "binary_sensor"},
    {"dhw_setpoint", "sensor"},
    {"lw_setpoint_main", "sensor"},
    {"water_flow_switch", "binary_sensor"},
    {"thermal_protector_q1l_buh", "binary_sensor"},
    {"thermal_protector_bsh", "binary_sensor"},
    {"solar_input", "binary_sensor"},
    {"smartgridcontact2", "binary_sensor"},
    {"smartgridcontact1", "binary_sensor"},
    {"3way_valveondhwoffspace", "binary_sensor"},
    {"bsh", "binary_sensor"},
    {"buh_step1", "binary_sensor"},
    {"buh_step2", "binary_sensor"},
    {"water_pump_operation", "binary_sensor"},
    {"leaving_water_temp_before_buh_r1t", "sensor"},
    {"leaving_water_temp_after_buh_r2t", "sensor"},
    {"refrig_temp_liquid_side_r3t", "sensor"},
    {"inlet_water_tempr4t", "sensor"},
    {"dhw_tank_temp_r5t", "sensor"},
    {"reheat_onoff", "binary_sensor"},
    {"powerful_dhw_operation_onoff", "binary_sensor"},
    {"circulation_pump_operation", "binary_sensor"},
    {"flow_sensor_lmin", "sensor"},
    {"water_pressure", "sensor"},
    {"water_pump_signal_0max100stop", "sensor"},
    {"pressure_sensort", "sensor"},
    {"boiler_dhw_demand", "binary_sensor"},
    {"main_pump", "binary_sensor"},
    {"target_delta_t_heating", "sensor"},
    {"target_delta_t_cooling", "sensor"},
};
static const size_t expectedCount = sizeof(expected) / sizeof(expected[0]);

static void collect(void *ctx, const char *data, size_t len)
{
  static_cast<std::string *>(ctx)->append(data, len);
}

static std::string payload()
{
  std::string out;
  streamDeviceDiscoveryPayload(labelDefs, sizeof(labelDefs) / sizeof(LabelDef), collect, &out);
  return out;
}

static size_t countOf(const std::string &haystack, const std::string &needle)
{
  size_t n = 0;
  for (size_t at = haystack.find(needle); at != std::string::npos; at = haystack.find(needle, at + 1))
    n++;
  return n;
}

void setUp(void) {}
void tearDown(void) {}

void test_every_entity_keeps_its_ids(void)
{
  const std::string p = payload();
  for (size_t i = 0; i < expectedCount; i++)
  {
    const std::string key = expected[i].key;
    const std::string platform = expected[i].platform;
    const std::string start = "\"" + key + "\":{\"p\":\"" + platform + "\"";
    const std::string ids = "\"uniq_id\":\"espaltherma_" + key + "\",\"def_ent_id\":\"" + platform + ".espaltherma_" + key + "\"";
    TEST_ASSERT_TRUE_MESSAGE(p.find(start) != std::string::npos, (key + ": component or platform changed").c_str());
    TEST_ASSERT_TRUE_MESSAGE(p.find(ids) != std::string::npos, (key + ": unique_id or default entity ID changed").c_str());
  }
}

void test_no_unexpected_entities(void)
{
  TEST_ASSERT_EQUAL(expectedCount, countOf(payload(), "\"uniq_id\":"));
}

void test_battery_voltage_is_removed_without_a_battery(void)
{
  const std::string p = payload();
  TEST_ASSERT_TRUE(p.find("\"m5batv\":{\"p\":\"sensor\"},") != std::string::npos);
  TEST_ASSERT_TRUE(p.find("espaltherma_m5batv") == std::string::npos);
}

void test_retired_values_are_sent_for_removal(void)
{
  const std::string p = payload();
  for (const RetiredComponent &r : retiredComponents)
  {
    const std::string removal = std::string("\"") + r.key + "\":{\"p\":\"" + r.platform + "\"}";
    TEST_ASSERT_EQUAL_MESSAGE(1, countOf(p, removal), r.key);
    TEST_ASSERT_EQUAL_MESSAGE(0, countOf(p, std::string("espaltherma_") + r.key + "\""), r.key);
  }
}

void test_water_pressure_is_a_pressure_in_bar(void)
{
  // Was converted as a refrigerant temperature (conversion 405): fixed as upstream 57a0535 did on beta
  const std::string p = payload();
  TEST_ASSERT_TRUE(p.find("\"water_pressure\":{\"p\":\"sensor\",\"dev_cla\":\"pressure\",\"unit_of_meas\":\"bar\"") != std::string::npos);
}

void test_length_pass_matches_streamed_payload(void)
{
  // publishHomeAssistantDeviceDiscovery() sends this length in the MQTT header before streaming the payload
  const size_t counted = streamDeviceDiscoveryPayload(labelDefs, sizeof(labelDefs) / sizeof(LabelDef), nullptr, nullptr);
  TEST_ASSERT_EQUAL(payload().size(), counted);
}

void test_device_discovery_follows_the_lwt(void)
{
  const std::string p = payload();
  const size_t cmpsEnd = p.find("},\"avty_t\":");
  TEST_ASSERT_TRUE_MESSAGE(cmpsEnd != std::string::npos, "root options do not follow the cmps object");
  const std::string root = p.substr(cmpsEnd);
  const char *options[] = {
      "\"avty_t\":\"espaltherma/LWT\"",
      "\"pl_avail\":\"Online\"",
      "\"pl_not_avail\":\"Offline\"",
  };
  for (const char *option : options)
  {
    TEST_ASSERT_EQUAL_MESSAGE(1, countOf(p, option), option);
    TEST_ASSERT_EQUAL_MESSAGE(1, countOf(root, option), option);
  }
  // Home Assistant rejects the whole device discovery payload for expire_after at the root
  TEST_ASSERT_EQUAL(0, countOf(root, "exp_aft"));
}

void test_expire_after_is_set_per_sensor_component(void)
{
  const std::string p = payload();
  const size_t cmpsEnd = p.find("},\"avty_t\":");
  TEST_ASSERT_TRUE(cmpsEnd != std::string::npos);
  const std::string cmps = p.substr(0, cmpsEnd);

  // every announced entity carries exactly one exp_aft, and no other component does
  TEST_ASSERT_EQUAL(expectedCount, countOf(p, "\"exp_aft\":90"));
  TEST_ASSERT_EQUAL(countOf(p, "\"uniq_id\":"), countOf(p, "\"exp_aft\":"));
  TEST_ASSERT_EQUAL(countOf(p, "\"uniq_id\":"), countOf(cmps, "\"exp_aft\":90}"));

  // exp_aft on a sensor and on a binary_sensor component
  TEST_ASSERT_TRUE(p.find("\"wifirssi\":{\"p\":\"sensor\"") != std::string::npos);
  TEST_ASSERT_TRUE(p.find("\"exp_aft\":90},\"freemem\"") != std::string::npos);
  const size_t binary = p.find("\"startup_control\":{\"p\":\"binary_sensor\"");
  TEST_ASSERT_TRUE(binary != std::string::npos);
  const size_t binaryExpire = p.find("\"exp_aft\":90}", binary);
  const size_t nextComponent = p.find("\"uniq_id\":", p.find("\"uniq_id\":", binary) + 1);
  TEST_ASSERT_TRUE(binaryExpire != std::string::npos && binaryExpire < nextComponent);

  // removal stubs have only their platform
  TEST_ASSERT_TRUE(p.find("\"m5batv\":{\"p\":\"sensor\"},") != std::string::npos);
  for (const RetiredComponent &r : retiredComponents)
  {
    const std::string removal = std::string("\"") + r.key + "\":{\"p\":\"" + r.platform + "\"}";
    TEST_ASSERT_EQUAL_MESSAGE(1, countOf(p, removal), r.key);
  }
}

int main(int argc, char **argv)
{
  UNITY_BEGIN();
  RUN_TEST(test_every_entity_keeps_its_ids);
  RUN_TEST(test_no_unexpected_entities);
  RUN_TEST(test_battery_voltage_is_removed_without_a_battery);
  RUN_TEST(test_retired_values_are_sent_for_removal);
  RUN_TEST(test_water_pressure_is_a_pressure_in_bar);
  RUN_TEST(test_length_pass_matches_streamed_payload);
  RUN_TEST(test_device_discovery_follows_the_lwt);
  RUN_TEST(test_expire_after_is_set_per_sensor_component);
  return UNITY_END();
}
