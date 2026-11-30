#pragma once

// Reads one register of the heat pump, with retries.
// No Arduino calls here, so a native unit test can drive it (test/test_registry_read).

/*
 * Calls query(regID, buff, protocol) up to 1 + retries times, and onRetry() before each retry.
 * Returns true only when a query succeeded (valid CRC) and the reply is for regID.
 * On false, buff holds a failed reply or a reply for another register: it must not be converted,
 * or wrong values would be published.
 */
template <typename Query, typename OnRetry>
bool readRegistryWithRetries(char regID, unsigned char *buff, char protocol, Query query, OnRetry onRetry, int retries = 3)
{
  int tries = 0;
  bool valid;
  while (!(valid = query(regID, buff, protocol)) && tries++ < retries)
  {
    onRetry();
  }
  if (!valid)
  {
    return false;
  }
  // The register byte of the reply: compared as unsigned, so 0xA0 and up also match where char is signed
  unsigned char received = protocol == 'S' ? buff[0] : buff[1];
  return received == (unsigned char)regID;
}
