/**
 * test_vsresults_spot_rules.c - unit tests of the results screen rows (mn/mnvsmode/mnvsresultsspotrules.c). The expected
 * values are those of the N64 code at 0x80133810, with its stack layout.
 */

#include "test_check.h"

#include "mn/mnvsmode/mnvsresultsspotrules.h"

static void testAFreeForAllKeepsOneRowPerPlace(void)
{
    CHECK_EQ(0, mnVSResultsSpotRulesGet(0, 0, 1));
    CHECK_EQ(1, mnVSResultsSpotRulesGet(1, 1, 1));
    CHECK_EQ(2, mnVSResultsSpotRulesGet(2, 2, 1));
    CHECK_EQ(3, mnVSResultsSpotRulesGet(3, 3, 1));
}

static void testTheLosersOfATwoAgainstTwoReadTheWordBelowAheads(void)
{
    CHECK_EQ(1, mnVSResultsSpotRulesGet(0, 0, 2));
    CHECK_EQ(3, mnVSResultsSpotRulesGet(1, 2, 2));
}

static void testTheLoserOfAThreeAgainstOneReadsTwoWordsBelowAheads(void)
{
    CHECK_EQ(1, mnVSResultsSpotRulesGet(0, 0, 3));
    CHECK_EQ(2, mnVSResultsSpotRulesGet(1, 3, 1));
}

static void testTheLastOfThreeTeamsStaysInTheTables(void)
{
    CHECK_EQ(2, mnVSResultsSpotRulesGet(1, 2, 1));
    CHECK_EQ(3, mnVSResultsSpotRulesGet(2, 3, 1));
}

/** Every way to split 2 to 4 players into ordered places gives a row of the four row position tables. */
static void testEverySplitOfThePlayersStaysInTheTables(void)
{
    int a, b, c, d;

    for (a = 1; a <= 4; a++)
    {
        for (b = 0; (a + b) <= 4; b++)
        {
            for (c = 0; ((a + b + c) <= 4) && ((b > 0) || (c == 0)); c++)
            {
                for (d = 0; ((a + b + c + d) <= 4) && ((c > 0) || (d == 0)); d++)
                {
                    int counts[4];
                    int ahead = 0;
                    int place;

                    counts[0] = a;
                    counts[1] = b;
                    counts[2] = c;
                    counts[3] = d;

                    for (place = 0; (place < 4) && (counts[place] > 0); place++)
                    {
                        int spot = mnVSResultsSpotRulesGet(place, ahead, counts[place]);

                        CHECK_TRUE((spot >= 0) && (spot < 4));
                        ahead += counts[place];
                    }
                }
            }
        }
    }
}

void remixTestVSResultsSpotRules(void)
{
    printf("vs results spot rules\n");
    RUN_TEST(testAFreeForAllKeepsOneRowPerPlace);
    RUN_TEST(testTheLosersOfATwoAgainstTwoReadTheWordBelowAheads);
    RUN_TEST(testTheLoserOfAThreeAgainstOneReadsTwoWordsBelowAheads);
    RUN_TEST(testTheLastOfThreeTeamsStaysInTheTables);
    RUN_TEST(testEverySplitOfThePlayersStaysInTheTables);
}
