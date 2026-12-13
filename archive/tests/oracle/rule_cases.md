# Function comparisons affected by product rules

The pinned DOS handoff at c7c0c211 has 2,593 portable cases. Running its
unchanged comparator against the single set of product rules matched 2,509
exactly. These 84 cases first differ at an approved rule. IDs are literal
and scoped by function. No case is selected by a pattern. See
[test_rules.cpp](../../../tests/engine/test_rules.cpp) for the corresponding gameplay
assertions and `dos-anchor` for the DOS comparison build.

| Function | Case IDs | First difference |
|---|---|---|
| DigTileThemB | DigTileThemB-002 | D15 skips smoothing above the nest |
| DigTileThemR | DigTileThemR-002 | D15 skips smoothing above the nest |
| DoAntLions | DoAntLions-014, DoAntLions-015 | D12 omits predator fight frames |
| DoAntMoveY | DoAntMoveY-002, DoAntMoveY-034, DoAntMoveY-035 | D12 omits fight frames |
| DoAntMoveY | DoAntMoveY-041 | D12 completes the entrance order on crossing |
| DoAntSimY | DoAntSimY-004, DoAntSimY-005, DoAntSimY-008, DoAntSimY-009, DoAntSimY-012, DoAntSimY-013 | D12 omits insanity frames |
| DoAttackAnt | DoAttackAnt-005 | D12 omits fight frames |
| DoDigInB | DoDigInB-005 | D12 omits fight frames |
| DoDigInR | DoDigInR-005 | D12 omits fight frames |
| DoDigOutB | DoDigOutB-005 | D12 omits fight frames |
| DoDigOutR | DoDigOutR-005 | D12 omits fight frames |
| DoFoodInB | DoFoodInB-005 | D12 omits fight frames |
| DoFoodInR | DoFoodInR-005 | D12 omits fight frames |
| DoForageAnt | DoForageAnt-005 | D12 omits fight frames |
| DoLifeExchange | DoLifeExchange-031, DoLifeExchange-032, DoLifeExchange-033, DoLifeExchange-035, DoLifeExchange-036, DoLifeExchange-037 | D13 rejects special exchange overrides |
| DoNestAntB | DoNestAntB-029 | D12 omits fight frames |
| DoRandAntA | DoRandAntA-005 | D12 omits fight frames |
| DoRandAntAA | DoRandAntAA-005 | D12 omits fight frames |
| DoRecruitAnt | DoRecruitAnt-005 | D12 omits fight frames |
| DoToAlarm | DoToAlarm-005 | D12 omits fight frames |
| DoToNestAnt | DoToNestAnt-005 | D12 omits fight frames |
| DropMyEgg | DropMyEgg-008, DropMyEgg-009, DropMyEgg-010 | D13 consumes the egg |
| DropMyFood | DropMyFood-010, DropMyFood-011, DropMyFood-012 | D13 consumes the food |
| DropMyObject | DropMyObject-006, DropMyObject-008, DropMyObject-010 | D13 consumes the dropped load |
| DropMyRock | DropMyRock-010, DropMyRock-011, DropMyRock-012 | D13 consumes the rock |
| FollowBoyDir | FollowBoyDir-002 | D12/D14 checks the bark deadline in every view |
| MakeBark | MakeBark-005 | D12/D14 checks the bark deadline in every view |
| MoveSpider | MoveSpider-042 | D12 omits predator fight frames |
| MoveSpider | MoveSpider-050, MoveSpider-052 | D12 omits the chatter draw |
| SimCat | SimCat-010 | D12 tests meowing before sitting in every view |
| SimDog | SimDog-004 | D12/D14 checks the bark deadline in every view |
| SimKidInside | SimKidInside-058, SimKidInside-059, SimKidInside-060, SimKidInside-061, SimKidInside-066, SimKidInside-067 | D12 omits insanity frames |
| YellowDeath | cause-1-events-0, cause-1-events-1, cause-2-events-0, cause-2-events-1, cause-10-events-0, cause-10-events-1 | D12 omits fight frames |
| YellowDeath | cause-7-events-0, cause-7-events-1, cause-8-events-0, cause-8-events-1, cause-9-events-0, cause-9-events-1, YellowDeath-030 | D12 omits insanity frames |
| YellowFight | YellowFight-001, YellowFight-002, YellowFight-003, YellowFight-004, YellowFight-005, YellowFight-006, YellowFight-007, YellowFight-008, YellowFight-009, YellowFight-010, YellowFight-011, YellowFight-012 | D12 omits fight frames |
