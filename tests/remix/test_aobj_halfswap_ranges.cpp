/**
 * test_aobj_halfswap_ranges.cpp - unit tests of the fighter animation regions (port/port_aobj_fixup.cpp).
 */

extern "C" {
#include "test_check.h"

#include "port_aobj_fixup.h"

void remixTestAobjHalfswapRanges(void);
}

#include <cstdint>

/** Stands in for the pointer table: these tests follow no token. */
extern "C" void *portRelocTryResolvePointer(uint32_t token)
{
    (void)token;
    return nullptr;
}

static unsigned char sArena[256];

static void testARegionEndsWithItsMemory(void)
{
    port_aobj_register_halfswapped_range(&sArena[64], 32);
    CHECK_EQ(1, port_aobj_is_in_halfswapped_range(&sArena[70]));
    port_aobj_evict_range(sArena, sizeof(sArena));
    CHECK_EQ(0, port_aobj_is_in_halfswapped_range(&sArena[70]));
}

static void testALoadOverTheTailDropsTheWholeRegion(void)
{
    port_aobj_register_halfswapped_range(&sArena[64], 32);
    port_aobj_evict_range(&sArena[90], 16);
    CHECK_EQ(0, port_aobj_is_in_halfswapped_range(&sArena[70]));
}

static void testARegionOutsideTheMemoryStays(void)
{
    port_aobj_register_halfswapped_range(&sArena[128], 32);
    port_aobj_evict_range(sArena, 128);
    CHECK_EQ(1, port_aobj_is_in_halfswapped_range(&sArena[128]));
    port_aobj_evict_range(sArena, sizeof(sArena));
}

static void testAFixupVerdictEndsWithItsMemory(void)
{
    CHECK_EQ(0, port_aobj_unhalfswap_visit(&sArena[8]));
    CHECK_EQ(1, port_aobj_unhalfswap_visit(&sArena[8]));
    port_aobj_evict_range(sArena, sizeof(sArena));
    CHECK_EQ(0, port_aobj_unhalfswap_visit(&sArena[8]));
    port_aobj_evict_range(sArena, sizeof(sArena));
}

static void testAReloadAtAnotherBaseReplacesTheRegionItOverlaps(void)
{
    port_aobj_register_halfswapped_range(&sArena[64], 64);
    port_aobj_register_halfswapped_range(&sArena[96], 16);
    CHECK_EQ(0, port_aobj_is_in_halfswapped_range(&sArena[70]));
    CHECK_EQ(1, port_aobj_is_in_halfswapped_range(&sArena[100]));
    port_aobj_evict_range(sArena, sizeof(sArena));
}

void remixTestAobjHalfswapRanges(void)
{
    printf("aobj halfswap ranges\n");
    RUN_TEST(testARegionEndsWithItsMemory);
    RUN_TEST(testALoadOverTheTailDropsTheWholeRegion);
    RUN_TEST(testARegionOutsideTheMemoryStays);
    RUN_TEST(testAFixupVerdictEndsWithItsMemory);
    RUN_TEST(testAReloadAtAnotherBaseReplacesTheRegionItOverlaps);
}
