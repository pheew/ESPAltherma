// Tests readRegistryWithRetries() (include/registry_read.h): only a valid reply for the requested register may be
// converted and published.
#include <cstring>
#include <unity.h>

#include "registry_read.h"

// A fake heat pump: answers each query with the next planned reply.
struct Reply
{
  bool crcOk;          // what queryRegistry() returns
  unsigned char regID; // register byte of the reply
};

static const Reply *plan;
static int planLength;
static int queries;
static int retries;

static bool fakeQuery(char regID, unsigned char *buff, char protocol)
{
  const Reply &r = plan[queries < planLength ? queries : planLength - 1];
  queries++;
  memset(buff, 0, 64);
  // Protocol I: register byte at index 1. Protocol S: at index 0.
  buff[protocol == 'S' ? 0 : 1] = r.regID;
  return r.crcOk;
}

static void countRetry() { retries++; }

static bool run(char regID, char protocol, const Reply *replies, int count)
{
  plan = replies;
  planLength = count;
  queries = 0;
  retries = 0;
  unsigned char buff[64];
  return readRegistryWithRetries(regID, buff, protocol, fakeQuery, countRetry);
}

void setUp(void) {}
void tearDown(void) {}

void test_first_reply_valid(void)
{
  const Reply replies[] = {{true, 0x61}};
  TEST_ASSERT_TRUE(run(0x61, 'I', replies, 1));
  TEST_ASSERT_EQUAL(1, queries);
  TEST_ASSERT_EQUAL(0, retries);
}

void test_valid_after_two_failures(void)
{
  const Reply replies[] = {{false, 0x61}, {false, 0x61}, {true, 0x61}};
  TEST_ASSERT_TRUE(run(0x61, 'I', replies, 3));
  TEST_ASSERT_EQUAL(3, queries);
  TEST_ASSERT_EQUAL(2, retries);
}

void test_all_failed_is_rejected(void)
{
  // A bad CRC with the right register byte: the case that used to be converted and published
  const Reply replies[] = {{false, 0x61}};
  TEST_ASSERT_FALSE(run(0x61, 'I', replies, 1));
  TEST_ASSERT_EQUAL(4, queries); // 1 query + 3 retries, as before
  TEST_ASSERT_EQUAL(3, retries);
}

void test_reply_for_other_register_is_rejected(void)
{
  const Reply replies[] = {{true, 0x60}};
  TEST_ASSERT_FALSE(run(0x61, 'I', replies, 1));
}

void test_register_a0_and_up_match(void)
{
  // 0xA0 does not fit a signed char: the comparison must still match
  const Reply replies[] = {{true, 0xA0}};
  TEST_ASSERT_TRUE(run((char)0xA0, 'I', replies, 1));
}

void test_protocol_s_reads_register_byte_0(void)
{
  const Reply replies[] = {{true, 0x53}};
  TEST_ASSERT_TRUE(run(0x53, 'S', replies, 1));
}

int main(int argc, char **argv)
{
  UNITY_BEGIN();
  RUN_TEST(test_first_reply_valid);
  RUN_TEST(test_valid_after_two_failures);
  RUN_TEST(test_all_failed_is_rejected);
  RUN_TEST(test_reply_for_other_register_is_rejected);
  RUN_TEST(test_register_a0_and_up_match);
  RUN_TEST(test_protocol_s_reads_register_byte_0);
  return UNITY_END();
}
