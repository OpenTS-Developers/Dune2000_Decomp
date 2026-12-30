"""Compile the PC source for the PlayStation and compare each function with the PlayStation program."""
import argparse
import bisect
import csv
import difflib
import hashlib
import json
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import re
import struct
import subprocess

from psx_layout import adapt, contracts, checked, CHECKS

BASE = 0x80019000
END = 0x80088450
GP = 0x80176938
DIGEST = '4df69a7f2cefddfce60578fc31e6960bf7dea17955ed41c366adc4cd2342cc53'

HERE = Path(__file__).resolve().parent
GAME = HERE.parents[1]
CODE = GAME / 'code'
ROOT = next(p for p in GAME.parents if (p / 'ws.cmd').exists())
WORK = ROOT / 'local' / 'scratch' / ('psx-' + GAME.name)

# Headers of the network, movie and Windows sides. psx-compat.h declares what the shared code needs of them.
SKIPPED_HEADERS = ('networkcode/', 'moviecode/', 'lib/', 'wolapi/', 'sdk/', 'layoutcheck.h')
KEPT_HEADERS = ('moviecode/soscodec.h',)

# Calls the PlayStation program does not have. Arguments are still evaluated.
DEBUG_CALLS = (
    'AIDebugPrint', 'DebugFatal', 'DebugWarning', 'DebugPathQueue', 'DebugBlitTileGrid', 'DebugBlitFlaggedTiles',
    'DebugBlitPath', 'DebugPrintOnScreen', 'OutputDebugStringA', 'NetLog', 'debugprintf',
)

# Small variables that their defining module addresses with addiu from gp. Other modules use high/low pairs.
GP_TABLES = {
    'gRightProbePathStartIndex': 0x10, 'gRightProbePathCount': 0x14, 'gLeftProbePathStartIndex': 0x18, 'gLeftProbePathCount': 0x1c,
    'gPlayerCheatReportFlags': 0x88, 'gMapDenseSpiceTiles': 0xf0, 'gMapCrateTypeThresholds': 0xf8,
    '_5TSide.freeObjectTail': 0x118, '_5TSide.freeObjectHead': 0x11c,
    'gTileSearchOffsetsX': 0x120, 'gTileSearchOffsetsY': 0x124, 'gTileSearchLegGrowth': 0x128,
    'gUsedSpawnLocations': 0x1e8, 'gUnitsExist': 0x260, 'gBuildingsExist': 0x268, 'gMissionSidePresenceFlags': 0x270,
}

# Known PlayStation addresses, by GCC linkage name.
DATA = {
    'unitScore': 0x1f800000,
    'gPsxTextOffsets': 0x80176d54,
    'gPsxText': 0x80176d50,
    'rightProbeSavedCount': 0x1f8000f0,
    'rightProbeSavedStartIndex': 0x1f8000f4,
    'leftProbeSavedCount': 0x1f8000f8,
    'leftProbeSavedStartIndex': 0x1f8000fc,
    'minorIncrement': 0x1f800100,
    'diagonalIncrement': 0x1f800104,
    'error': 0x1f800108,
    'diagonalX': 0x1f80010c,
    'diagonalY': 0x1f800110,
    'majorX': 0x1f800114,
    'majorY': 0x1f800118,
    'gGameState': 0x80176992, 'gSidesToProcess': 0x80176a64, 'sprintf': 0x80073a28, 'SquareRoot0': 0x8007c4c0,
    'gSinValues': 0x80122ef4, 'gCosValues': 0x80132ef4, 'gGameTicks': 0x801769fc, 'gSideArray': 0x800e03f8, 'gAIArray': 0x8008845c,
    'gGameMap': 0x800997c8, 'gCellRows': 0x1f800200, 'gSideId': 0x1f8003d8, 'gLose': 0x80176b95,
    'gBulletTemplateAttributes': 0x800f2c90, 'gOrderQueue': 0x800f9e48, 'gMissionSettings': 0x800f77e0,
    'gExplosionAttributes': 0x800f3390, '_5TSide.objectArray': 0x800b9938,
    'gTacticalData': 0x80098260, 'rand': 0x80072f58,
    'gTotalPlayers': 0x80176b44, 'gIsNetworkGame': 0x80176b45,
    'gBuildingTemplateAttributes': 0x800ec3e0, 'gUnitTemplateAttributes': 0x800e87e0,
    'gCrates': 0x800b97d0,
    'gOverlayExplosions': 0x80097e04, 'gTemplateGroupIDs': 0x800e72dc, 'gExplosionArtFrameCounts': 0x800f38d4, 'gMessageData': 0x800fa0ac,
    '__fixsfsi': 0x80077778, '__fixunssfsi': 0x800787b8,
    'gGameType': 0x80176a89, 'gBuildupArtFrames': 0x800f3870,
    **{name: GP + offset for name, offset in GP_TABLES.items()},
    'PSXAudio_Voice_Play': 0x80063468, 'DrawUpdateShroud': 0x800653ec, 'PsxResetShroud': 0x80065558,
    'PlaySoundAt__FiUcUc': 0x800639a4, 'QueueSound__FiUcUiUi': 0x80063a60, 'PSXAudio_Q': 0x80063ad0,
    'PsxClearBuildIcons': 0x8006e070, 'PsxAddBuildingIcon': 0x8006e18c, 'PsxAddUnitIcon': 0x8006e1cc,
    'PsxBlitStringPal': 0x80064a14,
}

# Comparison-only declarations. Psx* names describe calls whose original spellings are unknown.
CONSOLE = """
#define DUNE_PSX 1
extern "C" int SquareRoot0(int);
extern "C" void PSXAudio_Voice_Play(int, unsigned int);
extern "C" void PSXAudio_Q(int, unsigned char, unsigned int, unsigned int);
extern "C" void DrawUpdateShroud(int, int, unsigned char);
extern "C" void PsxResetShroud();
extern "C" int PsxBlitStringPal(char *, int, int, int, int, int);
extern "C" void PsxClearBuildIcons();
extern "C" void PsxAddBuildingIcon(unsigned char);
extern "C" void PsxAddUnitIcon(unsigned char);
"""

# Positional and queued effects take the sample number directly. Unit responses use a different queue.
SAMPLES = dict(S_STEALTHUP=38, S_CRUSHMAN=40, S_BUILDUP=41, S_BUILDCONC=42, S_MONEYTICK=43,
               S_POWERDOWN=46, S_POWERUP=47, S_RADARONLINE=48, S_SPICEMOUND=50)

# 80063468 takes a voice number and repeat interval. Several branches share a call tail.
VOICES = dict(FRIGATEIN1=113, FRIGATEIN2=112, FRIGATEIN3=111, FRIGATEIN4=110, FRIGATEIN5=109,
              SILOSNEEDED=119, LOWPOWER=120, LOWMONEY=121, CAPTURE=122, SELL=123, REPAIRUNIT=124, UNITREPAIRED=125,
              DEATHPREPPING=126, DEATHLAUNCHED=128, REINFORCE=129, BUILDING=132, TRAINING=133, ONHOLD=134,
              CANCELLED=135, BUILDREADY=136, NEWOPTIONS=137, UNDERATTACK=138, UNITLOST=139, BUILDINGLOST=140,
              UNITREADY=141, BUILDUPGRADE=145, WORMSIGN=147, WORMATTACK=148, HARVATTACK=150)


def console_bodies(module, kept):
    """Sites are module.function or module.function*count. Each selected site must match exactly that many times."""
    bodies = {d: d.body for d in kept}
    if module == 'ai':
        for name in ('CEnemyAI::BuildUnit', 'CEnemyAI::GetMyBaseWaypoint'):
            if sum(d.body.count('#ifdef DUNE_PSX') for d in kept if d.name == name) != 1:
                raise ValueError(f'{name}: expected one DUNE_PSX branch')

    def sub(sites, pattern, replacement, flags=0):
        for site in sites.split():
            owner, _, target = site.partition('.')
            if owner != module:
                continue
            name, _, count = target.partition('*')
            matches = [d for d in kept if d.name.split('::')[-1] == name]
            if len(matches) != 1:
                raise ValueError(f'{site}: expected one definition, found {len(matches)}')
            d = matches[0]
            bodies[d] = checked(d.name, bodies[d], pattern, replacement, int(count or 1), flags)

    def literal(sites, old, new):
        sub(sites, re.escape(old), lambda m: new)

    def voice(m):
        if m[1] not in VOICES:
            raise ValueError(f'Unexpected sound at {m[0]}')
        return f'PSXAudio_Voice_Play({VOICES[m[1]]}, {m[2]});'

    def effect(m):
        if m[2] not in SAMPLES:
            raise ValueError(f'Unexpected sound at {m[0]}')
        call = 'PSXAudio_Q' if m[1] == 'QueueSound' else m[1]
        return f'{call}({SAMPLES[m[2]]},'

    # QueueMessage plays the alert itself at 8005A5C4, with no PC font-width check.
    sub('mission.HandleEvent model.ProcessOrder*2',
        r'^[ \t]*QueueSound\(GetSampleID\("S_CHATMSG"\), eQueuedSoundRequireEmptyQueue, 0, 0\);\n', '', flags=re.M)
    sub('main.DoPower*4 map.SpiceMound model.ProcessOrder*3 '
        'side.UpdateCashDrip*2 unit.CrushUnit unit.UpdateUnit', r'(QueueSound|PlaySoundAt)\(GetSampleID\("(\w+)"\),', effect)
    sub('display.QueueMessage', r'(?:\t/// #BUG [^\n]+\n)?\tif \(GL_GetStringWidth[^\n]+\n\t\twhile \(GL_GetStringWidth[^\n]+\n'
        r'\t\t\tgMessageData.text\[slot\]\[strlen\(buffer\) - 1\] = 0;\n\t\t\}\n\t\}', '\tPSXAudio_Q(52, 0, 0, 0);')
    # Death Hand ready uses the effects queue, unlike the other completion messages.
    literal('main.DoIconBuild', 'QueueHouseSound(HOUSE_SAMPLES("DEATHREADY"), eQueuedSoundAvoidDuplicates, 0, 0);', 'PSXAudio_Q(127, 1, 0, 0);')
    sub('main.DoIconBuild*7 model.ModelUpgradeCancel*2 model.ModelUpgradePick*3 model.ModelStarportPick model.ModelBuildingSell '
        'model.ModelBuildBuildingCancel*2 model.ModelBuildBuildingPick*3 model.ModelUnitCancel*2 model.ModelUnitPick*5 '
        'side.UpdateDeliveries*6 side.RecalcBuildings unit.LaunchDeathHand unit.DamageTiles*4 unit.UpdateUnit*13',
        r'QueueHouseSound\(HOUSE_SAMPLES\("(\w+)"\), eQueuedSound\w+,\s*([^,;\n]+), [01]\);', voice)
    # Infantry death selects one of nine consecutive samples, with the same single random draw.
    sub('unit.DestroyUnit',
        r'ch soundName\[20\];\n\s*sprintf\(soundName, "S_MANDYING%d", (Random\([^\n]+\) % 9) \+ 1\);\n\s*PlaySoundAt\(GetSampleID\(soundName\),',
        r'PlaySoundAt(\1 + 29,')
    # Console spice tiles and two ticks per buildup frame.
    literal('setup.SetupMapStuff*6 unit.UpdateUnit*2', 'tileIndex = kSparseSpiceTile;', 'tileIndex = 33;')
    literal('setup.SetupMapStuff unit.UpdateUnit*3', 'tileIndex = kDenseSpiceTile;', 'tileIndex = 47;')
    literal('unit.UpdateBullet*2', 'tileIndex = 794;', 'tileIndex = 34;')
    literal('unit.UpdateBuilding*2', 'buildupFrame / 3', 'buildupFrame / 2')
    literal('unit.UpdateBuilding', 'buildupFrame == 60', 'buildupFrame == 40')
    literal('model.ModelBuildingSell', '3 * gBuildupArtFrames[', '2 * gBuildupArtFrames[')
    # 8002BBDC passes two POINTs to 8002BB24 and copies a separate result slot.
    literal('pathfind.GetNextSquareOnLineToTarget', 'GetGridFacing(start.x, start.y, target.x, target.y)', 'GetGridFacing(start, target)')
    literal('pathfind.GetNextSquareOnLineToTarget',
        'target = GetNextSquareInDirection(start, facing);', 'POINT next;\n\tnext = GetNextSquareInDirection(start, facing);')
    sub('pathfind.GetNextSquareOnLineToTarget',
        r'\tif \(target.x < 0 [^\n]+\n\t\tDebugFatal\("GetNextSquareOnLineToTarget",[^\n]+\n\t\}\n\treturn target;', '\treturn next;')
    # 8001B9A0 allows at most two loop passes, then repeats the detour scan without straightening.
    literal('pathfind.SimplifyPath', 'bf changed = false;', 's4 passes = 0;')
    # The delay slot at +3c increments passes. The equality branch at +48 precedes the limit test.
    literal('pathfind.SimplifyPath', '\t} while (previousCount != *count);',
            '\t\tpasses++;\n\t} while (previousCount != *count && passes < 2);\n\tpasses = 0;')
    literal('pathfind.SimplifyPath', '\t\tpoints = StraightenPathCorners(square, unit, side, points, *count, &changed, routeMode);\n', '')
    # +5c sets s1 to one. +84 still tests it after the count comparison. The second pass limit never advances.
    literal('pathfind.SimplifyPath', 'previousCount != *count || changed', 'previousCount != *count && passes < 2')
    # GetBuilding tests the sentinel, active bit and record kind only. Keep the two failure returns.
    sub('world.GetBuilding*2', r'\tif \((?:side >= kMaxSides|objIndex >= kMaxUnitsPerSide)\)\n\t\tDebugFatal\([^\n]+\n', '')
    # The console returns on overflow and has no network desync report after processing the queue.
    literal('network.AddOrderQueueEntry', '\tReportFullOrderQueue();\n\tStoreOverflowMiscOrder(order);\n', '')
    # The saves start at sp+d8, leaving the same 200 bytes above the outgoing arguments. Only the diagnostic calls are absent.
    sub('network.ProcessOrderQueue', r'(\tif \(node->order.timing < gGameTicks && gIsNetworkGame\) \{\n\t\tch buffer\[200\];\n)'
        r'\t\tsprintf\(buffer, [^\n]+\n\t\tModelNetworkError\(buffer\);\n\t\}\n', r'\1\t}\n')
    # +7c and +ac exit on an empty queue and on reaching the end of the chain.
    literal('network.ProcessOrderQueue', '\t\tprevious = 0;\n\t\tfor (;;) {\n\t\t\tif (!node) return;',
            '\t\tif (node == NULL) return;\n\t\tprevious = NULL;\n\t\tfor (;;) {')
    literal('network.ProcessOrderQueue', '\t\t\tnode = node->next;', '\t\t\tnode = node->next;\n\t\t\tif (node == NULL) return;')
    # Only aggregate statistics remain in TSide. Keep the buildableBuildings clear in the shared loop.
    sub('map.MarkBuildingTileData model.ModelAddBuilding model.ModelAddUnit side.UpdateDeliveries*2 '
        'side.TransferBuildingToSide side.Init*6 unit.CrushUnit*2 unit.DamageTiles*4 unit.UpdateUnit*5',
        r'^[ \t]*(?:(?:GetSide\([\w>.-]+\)|owner)->)?f(?:Units|Buildings)(?:Built|Lost|Killed|Destroyed)ByType(?:AndSide)?'
        r'\[[\w>.-]+\](?:\[[\w>.-]+\])?(?:\+\+|--| = 0);\n', '', flags=re.M)
    # The simulation no longer writes either desktop radar surface.
    sub('map.RemoveBuildingTileData map.MarkBuildingTileData unit.UpdateBullet unit.UpdateUnit',
        r'(?m)^(\t+)if \(gBitsPerPixel == eImageBitDepthRGB16\) \{\n\1\tSetPixelOnRadar16\([^\n]+;\n\1\} else \{\n\1\tSetPixelOnRadar8\([^\n]+;\n\1\}\n', '')
    sub('setup.SetupMapStuff unit.PickupCrate*2',
        r'(?m)^\t+(?:BlitClipTImage|ClearTImage)\(gRadarRevealedMap,[^\n]+;\n|^[ \t]+GenerateRadarMap\(\);\n', '')
    # Preserve the order of the two signed byte guards for either a success test or an early rejection.
    bounds = {
        'tileX < gGameMap.width && tileY < gGameMap.height': '(s1)tileX >= 0 && tileX < gGameMap.width && (s1)tileY >= 0 && tileY < gGameMap.height',
        'tileX >= gGameMap.width || tileY >= gGameMap.height': '(s1)tileX < 0 || tileX >= gGameMap.width || (s1)tileY < 0 || tileY >= gGameMap.height',
    }
    sub('unit.SetTileAirborneOccupancy unit.ClearTileAirborneOccupancy', '|'.join(map(re.escape, bounds)), lambda m: bounds[m[0]])
    literal('world.FindEnemyBuildingInRange world.FindEnemyUnitInRange*3',
        'x < gGameMap.width && y < gGameMap.height', '(s1)x >= 0 && x < gGameMap.width && (s1)y >= 0 && y < gGameMap.height')
    # 8003DADC adds 50 to each construction rate, with unchanged power thresholds.
    sub('main.GetBuildingProductionRate*5', r'\brate (==|=) (100|150|200)\b', lambda m: f'rate {m[1]} {int(m[2]) + 50}')
    # Full reveal notifies the same renderer as MapRevealArea after each byte clear.
    literal('main.RevealMap', 'gGameMap.map[x + gCellRows[y]].shroudIndex = 0;',
        'gGameMap.map[x + gCellRows[y]].shroudIndex = 0;\n\t\t\tDrawUpdateShroud(x, y, 0);')
    # There is no playerID slot in the 56-byte queue. Overlay initialization uses 5 even though AddOverlayExplosion reads the bank.
    literal('main.InitOrder', '\t\tgOrderQueue[slot].playerID = 0;\n', '')
    literal('main.InitOverlayExplosions', 'gExplosionArtFrameCounts[gTemplateGroupIDs.overlayExplosionBank];',
        '5;')
    # A single traversal clears the previous group even with an empty selection.
    literal('main.AssignSelectedUnitGroup', '\tu4 selected = 0;\n', '')
    literal('main.AssignSelectedUnitGroup', 'for (unitObject = player->unitHead; unitObject != NULL; unitObject = unitObject->next) {\n'
        '\t\tif (unitObject->unit.selectedGroup) {\n\t\t\tselected++;\n\t\t}\n\t}\n\tif (selected != 0) {', '{')
    # The sentinel comparison at 800527EC reads entry byte zero with lb. All three template arguments use lbu.
    literal('setup.SetupMapStuff', 'if (gMissionTechPositions[gNetTechLevel][other].atreidesUnit != -1)',
        'if ((s1)gMissionTechPositions[gNetTechLevel][other].atreidesUnit != -1)')
    sub('ai.ClearConcrete ai.PlaceBuilding*5 ai.RebuildBuildings*6', r'(?m)^\s+wsprintfA\((\w+), [^;]+;\n\s+AIDebugPrint\(\1, 0\);\n', '')
    sub('ai.ClearConcrete ai.PlaceBuilding*2 ai.RebuildBuildings*5', r'(?m)^\s+ch (?:text|checkText|lowerText|rightText|status)\[200\];\n', '')
    # ClearConcrete compares the incremented count with 11, without reading network latency.
    literal('ai.ClearConcrete', 'u4 latency = gGameTicksLatency;\n\t\tif (latency <= 1) latency = 1;\n\t\tif (count > latency * 10)',
        'if (count > 10)')
    sub('ai.MonitorHarvesters*2', r'([\w.]+->(?:unit\.)?[xy]) / kMapTilePixels / kPositionOnePixel', r'((u4)\1 >> 21)')
    sub('ai.GetUnitInBase*2 ai.AttackObject*2 ai.GetBestUnit*2', r'([\w.]+->(?:unit\.)?[xy]) / kMapTilePixels / kPositionOnePixel', r'(\1 >> 21)')
    # AttackObject proceeds straight from storing the enemy to reading the shared slot kind.
    literal('ai.AttackObject', '\tif (side >= kMaxSides || index >= kMaxUnitsPerSide) return;\n', '')
    # Side polling is less frequent. The offset timer in MonitorHarvesters still uses 31.
    literal('ai.CheckForBerserk ai.DoOverrides ai.MonitorBuildings', '(gGameTicks & 7) != fSide', '(gGameTicks & 31) != fSide')
    literal('ai.GroupNewUnits', '(gGameTicks & 31) == fSide', '(gGameTicks & 127) == fSide')
    literal('ai.DoSpecialWeapons', '((gGameTicks + fSide) & 31) != 0', '((gGameTicks + fSide) & 63) != 0')
    literal('ai.MonitorGroups ai.RecalculateSideToAttack ai.GetBestUnit ai.GetBestBuilding', 'sqrt(', 'SquareRoot0(')
    literal('ai.CreateSplinterGroup ai.DoAttackBuildings '
        'ai.GetBestBuilding ai.FindBestUnitToBuild ai.ActivateAI*2', '/ 100.0f', '* 0.01f')
    # Building fire has no muzzle effect on PSX. Unit fire still has both effects.
    sub('unit.BuildingShootTarget', r'\t\tu1 explosionType = gBuildingTemplateAttributes\[building->type\]\.firingExplosion;\n'
        r'\t\tif \(explosionType != kNoExplosion\) \{\n(?:\t{3}[^\n]*\n)+\t\t\}\n', '')
    literal('unit.DestroyBuilding unit.UpdateBuilding', '\t\tTImage *image;\n', '')
    literal('unit.UpdateBuilding', '\t\ts4 art;\n', '')
    literal('unit.UpdateBuilding', '\t\t\tart = gBuildingTemplateAttributes[building->type].buildingArtIndex;\n', '')
    sub('unit.DestroyBuilding unit.UpdateBuilding',
        r'(?m)^(\t+)image = gBuildingElements\[[^\n]+\n\1if \((?:!image|image == NULL)\) \{\n\1\timage = gBuildingDataImages\[[^\n]+\n\1\}\n', '')
    literal('unit.DestroyBuilding*2 unit.UpdateBuilding', 'image->original', 'gBuildingTemplateAttributes[building->type].art')
    # The PSX sign branches at +1c/+48 precede the spice loads. PC checks both balances first.
    for amount in ('cash', 'spice'):
        literal('side.UpdateCashDrip', f'\tif ({amount}Real + {amount}Drip < 0) {{\n'
                f'\t\tDebugFatal("UpdateCashDrip", "Invalid {amount} amount real %d + drip %d", {amount}Real, {amount}Drip);\n\t}}\n', '')
    # MoveUnitSimple +44 branches on movementSteps before the first target read at +50.
    sub('unit.MoveUnitSimple', r'\tif \(unit->targetX >= gGameMap.width \|\| unit->targetY >= gGameMap.height\) \{\n'
        r'\t\tDebugFatal\("MoveUnitSimple", "targetX = %d, targetY = %d", unit->targetX, unit->targetY\);\n\t\}\n', '')
    # MoveUnit +70 goes straight to the template. The two PC position diagnostics leave dead abs calculations.
    for axis in 'XY':
        literal('unit.MoveUnit', f'\ts4 tile{axis} = POSITION_TO_TILE(unit->{axis.lower()});\n'
                + ('\n' if axis == 'X' else '')
                + f'\tif (abs(tile{axis} - unit->blockFrom{axis}) > 1) {{\n'
                  f'\t\tif (abs(tile{axis} - unit->blockTo{axis}) > 1) {{\n'
                  f'\t\t\tDebugFatal("MoveUnit", "Invalid pos.{axis.lower()}");\n\t\t}}\n\t}}\n', '')
    # The occupancy diagnostic has no console text lookup.
    sub('unit.MoveUnit', r'\t+DebugFatal\("MoveUnit", "Invalid blockTo by %s,[^\n]+\n\t+GetTextString\(gUnitTooltipTextIDs[^\n]+\n', '')
    # No local text notifications follow the diplomacy stores or the engineered-building voice.
    sub('unit.MakeSidesHostile',
        r'\tif \(secondSide == gSideId\) \{\n\t\tch textKey\[100\];\n\t\twsprintfA\(textKey, "NeutralBecomeHostile%d"[^\n]+\n'
        r'\t\tQueueMessage\(GetTextString\(GetTextID\(textKey\), true\), -1\);\n\t\}\n', '')
    literal('unit.UpdateUnit', '\t\t\t\t\t\tQueueMessage(GetTextString(GetTextID("BuildingEngineered"), true), -1);\n', '')
    # Only the two weapon ranges use SquareRoot0. DamageTiles retains floating square roots.
    literal('unit.BuildingShootTarget unit.UnitShootTarget', 'u2 distance = sqrt(', 'u2 distance = SquareRoot0(')
    death = 'UnitAdjustState(unit, esDestroyed);\n\t\t\t\tModelAddExplosion(side, gTemplateGroupIDs.devastatorDeathExplosion,'
    literal('unit.UpdateUnit', death, 'PlaySoundAt(26, unit->blockToX, unit->blockToY);\n\t\t\t\t' + death)
    # Devastator spark and death effects use fixed explosion numbers at +44f0 and +45a4.
    sub('unit.UpdateUnit', r'gTemplateGroupIDs\.devastatorSpark\[(Random\([^\n]+\) % 3)\]', r'\1 + 21')
    literal('unit.UpdateUnit', 'gTemplateGroupIDs.devastatorDeathExplosion', '8')
    # Transfer uses the shared object slot without the desktop index diagnostic.
    literal('side.TransferBuildingToSide', '\tif (index >= kMaxUnitsPerSide) {\n\t\tDebugFatal("SIDE.CPP", "Index out of range (3) ");\n\t}\n', '')
    # All three icon operations notify the local interface after updating the side.
    literal('side.ClearBuildIcons',
        'unitIcons[i] = kUnusedBuildIcon;\n\t}', 'unitIcons[i] = kUnusedBuildIcon;\n\t}\n\tif (this == GetSide(gSideId)) PsxClearBuildIcons();')
    literal('side.AddUnitIcon', 'unitIconCount++;', 'unitIconCount++;\n\t\tif (this == GetSide(gSideId)) PsxAddUnitIcon(icon);')
    literal('side.AddBuildingIcon', 'buildingIconCount++;', 'buildingIconCount++;\n\t\tif (this == GetSide(gSideId)) PsxAddBuildingIcon(icon);')
    # The side initializer has no extra memset or per-type clearing passes.
    literal('side.Init', '\tmemset(fUnknown26890, 0, sizeof(fUnknown26890));\n', '')
    sub('side.Init*5', r'(?m)^(\t+)for \(i = 0; i < kMaxAllowable(?:Unit|Building)Types; i\+\+\) \{\n\1\}\n', '')
    literal('side.Init', '\tfor (s4 lane = 0; lane < kMaxSides; lane++) {\n\t}\n', '')
    # Both base averages and fallback unit coordinates clamp negative low bytes to zero.
    sub('side.FindBestBasePosition*6', r'(?m)^(\t+)if \(\*([xy]) > gGameMap\.(?:width|height) - 1\) \{', r'\1if ((s1)*\2 < 0) *\2 = 0;\n\g<0>')
    # Pool exhaustion returns the sentinel silently. The console identifies the Stealth Raider by type.
    sub('model.ModelAddBuilding model.ModelAddUnit',
        r'(?: else \{\n\t\t\t|\n\t)QueueMessage\(GetTextString\(GetTextID\("ReachedUnitLimit"\), true\), -1\);(?:\n\t\t\})?', '')
    literal('model.ModelAddUnit', '!strcmpi(gUnitResourceNames[unit->type], "Stealth Raider")', 'unit->type == 28')
    # After exhausting the infantry masks, the console still applies the placement writes.
    literal('model.ModelAddUnit', 'if (!mask) {\n\t\t\t\t\tDebugFatal("Model.cpp", "Couldn\'t find free slot for bloke");\n\t\t\t\t} else {', '{')
    # No model validation branches for these pure tests. Preserve the delivery advance and all failure returns.
    literal('model.ModelAddBuilding', 'if (++delivery >= kMaxDeliveries) DebugFatal("Model.Cpp", "Too many deliveries (New harv.)");', 'delivery++;')
    sub('model.ModelAddBullet model.ModelAddUnit*3',
        r'(?m)^(\t+)if \((?:\(targetIndex > kMaxUnitsPerSide|spawnX >=|unit->state == esMovingSimple|gGameMap.map\[gCellRows\[unit->blockFromY\])'
        r'[^\n]+\) \{\n\1\tDebugFatal\([^\n]+\n\1\}\n', '')
    sub('model.ModelUpgradePick model.ModelBuildBuildingCancel '
        'model.ModelBuildBuildingPick model.ModelAddUnit model.ModelUnitPick',
        r'(?m)^\t+if \((?:unit->state == esDestroyed|position >= MAX_BUILDABLE_UNITS|index < 0|(?:buildingType|buildingGroupType) >= kMaxAllowableBuildingTypes)'
        r'\) DebugFatal\([^\n]+\n', '')
    literal('map.MapRevealArea',
        'for (row = 0; row < spanY; row++) {', 's4 left = rect->left;\n\ts4 top = rect->top;\n\tfor (row = 0; row < spanY; row++) {')
    sub('map.MapRevealArea', r'if \(cell->shroudIndex % kMapShroudVariantStride != kMapHiddenShroudShape\) \{\n'
        r'\t{4}if \(gRadarRevealedMap->bitDepth == 16\) \{\n(?:\t{4}[^\n]*\n)+\t{3}\}',
        'DrawUpdateShroud(left + column, top + row, cell->shroudIndex);')
    # The centre validation and the three diagnostic object queries have no calls on PSX.
    sub('map.ResolveWall '
        'map.CheckAllMarkedTilesHaveUnitOnThem*2',
        r'(?m)^(\t+)if \((?:!IsWallBlockValid\(x, y\)|!GetUnitOnTile\(x \* kMapTilePixels,[^\n]+)\) \{\n\1\tDebugFatal\([^\n]+\n\1\}\n', '')
    # The building check also vanishes when expressed as a single-statement null test.
    sub('map.CheckAllMarkedTilesHaveBuildingOnThem',
        r'\t{3}if \(\(gGameMap\.map\[x \+ gCellRows\[y\]\]\.flags & CFLAGS_HASBUILDING\) && '
        r'(?:!GetBuildingOnTile\(x, y\)\) \{\n\t{4}DebugFatal\([^\n]+\n\t{3}\}\n|GetBuildingOnTile\(x, y\) == NULL\)(?:\n\t{4}| )DebugFatal\([^\n]+\n)', '')
    # As in the neighbouring tile checks, omit the diagnostics with their guards. Keep both coordinate and flag reads.
    sub('map.CheckAllUnitsAreMarkingTiles*13',
        r'(?m)^(\t+)if \([^\n]+\) \{\n\1\tDebugFatal\("CheckAllUnitsAreMarkingTiles", [^\n]+\);\n\1\}\n', '')
    # The AI uses unsigned conversion at 800787B8, distinct from signed 80077778 in DoRepairs.
    literal('ai.ActivateAI', 'fStarportPriceFactor /= 100.0f;', 'fStarportPriceFactor *= 0.01f;')
    sub('ai.ActivateAI*2 ai.DoAttackBuildings ai.CreateSplinterGroup',
        r'(?m)^(\s+(?:f(?:Building|Unit)AttackCountdown|strength) = )([^;\n]*variation[^;\n]*);', r'\1(u4)(\2);')
    # DoAI tests the side before four calls, offsets the harvester phase, and runs just one group pass.
    literal('ai.DoAI', '\tMonitorHarvesters();', '\tif ((gGameTicks & 15) == fSide + 7) MonitorHarvesters();')
    literal('ai.DoAI', '\tDoBuildBuildings();\n', '')
    literal('ai.DoAI', '\tMonitorGroups(16);\n', '')
    sub('ai.DoAI*3', r'(?m)^\t(DoBuildUnits|DoBuildCarryalls|CheckForBerserk)\(\);', r'\tif ((gGameTicks & 7) == fSide) \1();')
    literal('ai.DoAI', 'if (fRepairUnitsEnabled &&', 'if ((gGameTicks & 7) == fSide && fRepairUnitsEnabled &&')
    # At 8001FAE0 the group selector uses a word load, then the low five bits.
    literal('ai.DoAI', 'u1 group = gGameTicks & 31;', 'u4 group = gGameTicks & 31;')
    literal('ai.MonitorGroups*3 ai.GroupNearTarget', 'GroupStable(group, 0, 0)', 'GroupStable(group, 0)')
    # Both axes use sra 21 without the negative-position correction.
    sub('ai.GroupNearTarget*2', r'POSITION_TO_TILE\((unit->[xy])\)', r'(\1 >> 21)')
    if module == 'ai':
        # Only AttackBestBuilding uses bare shifts at +e4/+104. The other three callers round towards zero.
        helpers = [d for d in kept if d.name == 'TargetBuilding']
        if len(helpers) != 1:
            raise ValueError('ai: expected one TargetBuilding definition')
        target = helpers[0]
        body = checked(target.name, bodies[target],
            r'^static inline void TargetBuilding\(CEnemyAI \*ai, u1 group, TObject \*buildingObject, u1 side\)\n', '')
        body = checked(target.name, body, r'\bai->', 'this->', 6)
        body = checked(target.name, body, r'POSITION_TO_TILE\((building->[xy])\)', r'(\1 >> 21)', 2)
        literal('ai.AttackBestBuilding', 'TargetBuilding(this, group, buildingObject, side);', body)
    # The first age pair is compared with 21 at +3a4/+3b8. The later separate test still compares with 11.
    literal('ai.DoStopStartStuff', 'blockFromAge <= 10 || unit->firingAge <= 10', 'blockFromAge <= 20 || unit->firingAge <= 20')
    literal('ai.DoStopStartStuff', '(((u4)gGameTicks >> 5) & 7)', '(gGameTicks & 31)')
    sub('ai.DoStopStartStuff*2', r'(unitObject->unit\.[xy]) / kMapTilePixels / kPositionOnePixel', r'\1 >> 21')
    # 8002B7D4 subtracts in fixed point before shifting each delta. Endpoint rounding would give a different distance.
    for axis in 'xy':
        letter = axis.upper()
        for which in ('first', 'second'):
            literal('ai.GetSquaredTileDistanceBetweenUnits',
                    f'\ts4 {which}{letter} = {which}->{axis} / kMapTilePixels / kPositionOnePixel;\n', '')
        literal('ai.GetSquaredTileDistanceBetweenUnits*2', f'(first{letter} - second{letter})', f'((first->{axis} - second->{axis}) >> 21)')
    # 80021B28 saves and clears every selection. There is no duplicate warning or first-selection guard.
    sub('ai.GetSelected', r'\t\t\tif \(fSelectedUnitIndex != -1\) \{\n\s+DebugWarning\([^\n]+\n\t\t\t\} else \{\n'
        r'\t\t\t\t(fSelectedUnitIndex = unitObject->index;)\n\t\t\t\t(unit->selectedGroup = false;)\n\t\t\t\}', r'\t\t\t\1\n\t\t\t\2')
    # Only one waypoint step survives. There is no hostile-range call or back edge.
    literal('ai.GetEnemyBaseWaypoint', '\tdo {\n', '\t{\n')
    sub('ai.GetEnemyBaseWaypoint', r'\t\} while \(!NoHostileUnitsWithinRange\(\*x, \*y, 4\)\);[^\n]*', '\t}')
    # No image or yOffset read between conversion and viewport centring at 80046148+108.
    sub('side.GetBattleFieldPos', r'\t\tif \(gBuildingElements\[[^\n]+\n\t\t\tpixelY -= gBuildingElements[^\n]+\n\t\t\} else \{\n'
        r'\t\t\tpixelY -= gBuildingDataImages[^\n]+\n\t\t\}\n', '')
    # The delivery path goes from x/y loads to facing without validating map bounds or the first payload byte.
    sub('side.UpdateDeliveries*2', r'\t{3}if \((?:x < 0 \|\| x >= gGameMap.width|deliveries\[i\].unitTypes\[0\] == kDeliveryUnitTerminator)[^\n]+\n'
        r'\t{4}DebugFatal\("Side.cpp", "Delivery [^\n]+\n\t{3}\}\n', '')
    # No debug-only weapon, source-index or route guards on the console. Keep all state changes and gameplay tests.
    literal('model.ModelAddBullet', '\t\t\tif (sourceIndex == kNoPoolIndex) DebugFatal("Model.cpp", "Firer was illegal");\n', '')
    sub('unit.BuildingShootTarget', r'\tif \(gBuildingTemplateAttributes\[building->type\].primaryWeapon == kNoWeapon\) \{\n'
        r'\t\tDebugFatal\("ShootTarget", "Building [^\n]+\n\t\}\n', '')
    # GetNextSquare copies the reversed suffix without the two fullscreen debug passes.
    sub('unit.GetNextSquare*2', r'(?m)^(\t+)if \(gDebugOn \|\| !gFullscreen\) \{\n\1\tDebugPathQueue\(unit, points, status\);\n\1\}\n', '')
    sub('unit.GetNextSquare', r'\t{3}if \(!gFullscreen\) \{\n\t{4}for [^\n]+\n\t{5}unit->routeX\[i\] = 0;\n'
        r'\t{5}unit->routeY\[i\] = 0;\n\t{4}\}\n\t{3}\}\n', '')
    sub('unit.GetNextSquare', r'\t{3}if \(!gFullscreen && unit->routeCount > 0\) \{\n\t{4}for [^\n]+\n'
        r'(?:\t{5}if \(abs\(unit->route[XY][^\n]+\n\t{6}DebugFatal\("GetNextSquare", "Invalid unit->route"\);\n\t{5}\}\n){2}\t{4}\}\n\t{3}\}\n', '')

    sub('unit.GetNextSquare*5', r'(?m)^(\t+)if \([^\n]+\) \{\n\1\tDebugFatal\("GetNextSquare(?: \(2\))?", [^;]+;\n\1\}\n', '')
    # DoCash +34 and DoPower +1c use slti, unlike the unsigned desktop side loops.
    literal('main.DoCash main.DoPower', 'for (u4 side = 0; side < kMaxSides; side++)', 'for (s4 side = 0; side < kMaxSides; side++)')
    # All four surviving type-table traversals use unsigned limits (Init +274/+2ec/+308 and RecalcBuildings +470).
    sub('side.Init*3 side.RecalcBuildings', r'i < (kMaxAllowable(?:Unit|Building)Types);', r'i < (u4)\1;')
    # CanUnitBeBuilt goes directly to the special-weapon test. The PC validates the type first.
    sub('main.CanUnitBeBuilt', r'\tif \(type >= kMaxAllowableUnitTypes\) \{\n\t\tDebugFatal\("CanUnitBeBuilt", "Invalid unitType"\);\n\t\}\n', '')
    # The PSX event switch goes from the victory path to the timer handlers without calling MapRevealCircle.
    literal('mission.HandleEvent', '\t\t\tMapRevealCircle(event->x, event->y, event->unitCount);\n', '')
    # The console goes directly from each next pointer to its update call, without the desktop object checks.
    sub('model.ModelUpdates*4', r'\t\t\tif \(object->(?:recordKind != eObjectKind(?:Unit|Bullet|Explosion)|index == kNoPoolIndex)\) DebugFatal\([^\n]+\n', '')
    sub('model.ModelUpdates', r'\t\t\tif \(object->recordKind != eObjectKindBuilding\) \{\n\t\t\t\tDebugFatal\([^\n]+\n'
        r'\t\t\t\tif \(object->recordKind != eObjectKindBuilding\) DebugFatal\([^\n]+\n\t\t\t\}\n', '')
    # The bullet checksum walks 72 bytes of the object slot at +468. That alone does not establish sizeof(TBullet).
    literal('model.ModelUpdates', 'i < sizeof(TBullet);', 'i < 72U;')
    # 800204D4 compares unsigned priority before adding the integer distance. No distance-weight multiply.
    literal('ai.GetBestUnit', 'float bestValue = 0.0f;', 'u4 bestValue = 0;')
    sub('ai.GetBestUnit', r'if \(bestValue < fUnitTargetPriority\[((?:unit->|unitObject->unit\.)type)\]\) \{',
        r'u4 priority = fUnitTargetPriority[\1];\n\t\tif (bestValue < priority) {')
    sub('ai.GetBestUnit', r'bestValue = distance \* fUnitTargetDistanceWeight \+ fUnitTargetPriority\[(?:unit->|unitObject->unit\.)type\];',
        'bestValue = priority + distance;')
    # The random remainder at +45c uses div, not divu.
    sub('ai.DoStopStartStuff', r'findTarget && (Random\([^\n]+?\)) % interval', r'findTarget && (s4)\1 % interval')
    # Impact checks use signed halfword tests (+cd8/+d00), then unsigned loads for the actual coordinates.
    for axis in 'XY':
        literal('unit.UpdateBullet', f'bullet->target{axis} >= 0', f'(s2)bullet->target{axis} >= 0')
    # 80065558 fills the map-sized buffers after the checksum check, before resetting the cell bytes.
    literal('unit.PickupCrate', '\t\t\t\t\ts4 x;\n\t\t\t\t\tfor (s4 y = 0; y < gGameMap.height; y++) {',
            '\t\t\t\t\tPsxResetShroud();\n\t\t\t\t\ts4 x;\n\t\t\t\t\tfor (s4 y = 0; y < gGameMap.height; y++) {')
    # The console reads the cached side's harvester count at +cc, with no second side lookup.
    literal('ai.DoBuildCarryalls', 'if (ShouldIBuildCarryall())', 'if (side->harvesterCount != 0)')
    # FindPath copies its points through the word routine at 80019744. The general memcpy at 800196c8 also handles unaligned blocks.
    literal('pathfind.FindPath*8', 'memcpy(g', 'PsxCopyWords(g')
    # The weapon check vanishes with its diagnostic. Each branch at +70 extends the primary weapon again.
    literal('world.FindEnemyUnitInRange', '\tif (primaryWeapon == kNoWeapon)\n\t\tDebugFatal("EnemyUnitInRange", "Primary bullet invalid");\n', '')
    # Both enemy scans compare the side counter with slti at +5b4 and +950.
    literal('world.FindEnemyUnitInRange*2', 'for (u4 enemySide = 0;', 'for (s4 enemySide = 0;')
    # BlitMessages calls only the console text renderer and FreeMessageSlot. The renderer returns the next y.
    sub('display.BlitMessages', r'\tDrawDrawOfferStatus\(image\);\n\tif \(gMissionTimerTicks != kMissionTimerDisabled\) \{\n'
        r'\t\tch buffer\[80\];\n\t\ts4 minutes = [^\n]+\n\t\ts4 seconds = [^\n]+\n\t\tsprintf\(buffer,[^\n]+\n\t\tGL_DrawStringPal\([^\n]+\n\t\}\n', '')
    literal('display.BlitMessages', 's4 y = gTabHeight + 4;\n\t\tif (IsCurrentlyShown("PAGE_INGAME") || IsCurrentlyShown("GAMEMESSAGE")) y += 20;',
            's4 y = 40;')
    literal('display.BlitMessages', 'GL_DrawStringPal(image, gMessageData.text[slot], 8, y, gFontIndex, gFontPalIndex1);\n\t\t\ty += 20;',
            'y = PsxBlitStringPal(gMessageData.text[slot], 16, y, 4, 0x988, 0);')
    # SetupMapStuff +410..440 stores two for a network game before considering single-player skirmish.
    literal('setup.SetupMapStuff', '\t\tif (gGameType == GameTypeSkirmish) {\n\t\t\tgTotalPlayers = 1;',
            '\t\tif (gIsNetworkGame) {\n\t\t\tgTotalPlayers = 2;\n\t\t} else {\n\t\t\tgTotalPlayers = 1;')
    # Grenadier destruction compares type 27 at +2cec, just as the console tests the Stealth Raider by number.
    literal('unit.UpdateUnit', '!strcmpi(gUnitResourceNames[unit->type], "Grenadier")', 'unit->type == 27')
    # No particle call before the worm draw. The warning returns straight to the common tail at +3ffc.
    literal('unit.UpdateUnit', '\t\t\tCreateParticles(unit->x / kPositionOnePixel, unit->y / kPositionOnePixel);\n', '')
    literal('unit.UpdateUnit', '\t\t\t\t\tif (!IsSoundPlaying(gExplosionAttributes[explosion].sound)) {\n'
            '\t\t\t\t\t\tPlaySoundAt(gExplosionAttributes[explosion].sound, POSITION_TO_TILE(unit->x), POSITION_TO_TILE(unit->y));\n\t\t\t\t\t}\n', '')
    # The thumper goes directly from the shroud test to the sound load at +47d0.
    literal('unit.UpdateUnit', ' &&\n\t\t\t\t\t!IsSoundPlaying(gExplosionAttributes[gTemplateGroupIDs.thumperPuffExplosion].sound)', '')
    # The thumper checks shroud at +4784 without the desktop viewport test.
    literal('unit.UpdateUnit',
            'if ((unit->x / kPositionOnePixel >= gViewportX && unit->x / kPositionOnePixel <= gViewportX +'
            ' gViewportWidth && unit->y / kPositionOnePixel >= gViewportY &&\n'
            '\t\t\t\t\tunit->y / kPositionOnePixel <= gViewportY + gViewportHeight &&\n'
            '\t\t\t\t\t',
            'if ((')
    # No sign extension across scatter after NewBestBullet. The check is desktop-only.
    literal('unit.UnitShootTarget unit.BuildingShootTarget',
            '\t\tif (bullet < 0) {\n'
            '\t\t\tDebugFatal("ShootTarget", "NewBestBullet failed to find weapon");\n'
            '\t\t}\n',
            '')
    # +ac and +100 set up the side loop directly on both approaches to radius lookup.
    literal('unit.DamageTiles',
            '\tif (bulletType >= gBulletTypeNum) {\n'
            '\t\tDebugFatal("DamageTiles", "Invalid bulletType %d", bulletType);\n'
            '\t}\n',
            '')
    literal('unit.DamageTiles',
            '\tif (tileX < 0 || tileX >= gGameMap.width || tileY < 0 || tileY >= gGameMap.height) {\n'
            '\t\tDebugFatal("Unit.cpp", "DamageTiles - out of range (%d, %d)", tileX, tileY);\n'
            '\t}\n',
            '')
    literal('unit.UnitShootTarget',
            '\tif (gUnitTemplateAttributes[unit->type].primaryWeapon == kNoWeapon) {\n'
            '\t\tDebugFatal("ShootTarget", "Unit %s told to shoot", gUnitResourceNames[unit->type]);\n'
            '\t}\n'
            '\t/// #BUG Index 1000 passes the signed test and can reach a homing missile as a target outside the pool.\n'
            '\tif (targetIndex > kMaxUnitsPerSide) {\n'
            '\t\tDebugFatal("UNIT.CPP", "enemyIndex > kMaxUnitsPerSide");\n'
            '\t}\n',
            '')
    # The multiplies at +15c/+394/+7b8 scale the converted cost before multiplying by rate.
    literal('main.DoIconBuild*3', 'cost * (rate * kBuildProgressFraction)', 'cost * kBuildProgressFraction * rate')
    # +4c0, +4f8 and +530 use halfword offsets into the same text bank as HandleEvent.
    for key, index in (('AirStrikeReady', 187), ('SaboteurReady', 189), ('FremenReady', 188)):
        literal('main.DoIconBuild', f'QueueTextMessage("{key}");', f'QueueMessage(psxText + psxTextOffsets[{index}], -1);')
    # +544 skips ordinary units. Only the completed-job path at +5e0 tries to place them.
    literal('main.DoIconBuild',
            '\t\t\t\t\t\t\t\t} else {\n'
            '\t\t\t\t\t\t\t\t\tif (FindUnitArrivalBuilding(player->fUnitBuildJobs[slot].itemType, side, &entryX, &entryY,'
            ' &exitX, &exitY, true) != NULL) {\n'
            '\t\t\t\t\t\t\t\t\t\tModelAddUnit(side, player->fUnitBuildJobs[slot].itemType, entryX, entryY, exitX, exitY, 0, 0);\n'
            '\t\t\t\t\t\t\t\t\t\tplayer->fUnitBuildJobs[slot].itemType = -1;\n'
            '\t\t\t\t\t\t\t\t\t\tif (side == gSideId) {\n'
            '\t\t\t\t\t\t\t\t\t\t\tPSXAudio_Voice_Play(141, 0);\n'
            '\t\t\t\t\t\t\t\t\t\t}\n'
            '\t\t\t\t\t\t\t\t\t}\n'
            '\t\t\t\t\t\t\t\t\tarrival->flags &= ~BFLAGS_ANIMATIONLOOPING;\n',
            '')
    # +424 and +430 sign extend the message ID and the index returned by 80064670.
    literal('mission.HandleEvent', 'GetTextString(event->textId, true)', 'psxText + psxTextOffsets[(s2)PsxMessageIndex((s2)event->textId)]')
    # Both binary readers pass a resource name and destination to 80063d9c.
    for name, key, dest, size in (('ReadVariables', 'psxVarsKey', '&gMissionVariables', 'TMissionVariables'),
                                  ('LoadTechPos', 'psxTechPosKey', 'gMissionTechPositions', 'gMissionTechPositions')):
        sub('mission.' + name, r'bf ' + name + r'\(void\)\n\{\n[^{}]*?\tif \(!gReadBinaries\) \{.*?'
            + re.escape(f'FileRead({dest}, 1, sizeof({size}), file);') + r'\n\t\tFileClose\(file\);\n\t\}\n\treturn true;\n\}',
            f'bf {name}(void)\n{{\n\tPsxLoadResource({key}, {dest});\n}}', re.S)

    # At 8003fb8c the caller discards the result. The wrapper has no byte mask at +14.
    literal('mission.CreateSide', 'u1 CreateSide(s4 unusedIndex)\n{\n\treturn CreateSide();', 'u1 CreateSide(s4 unusedIndex)\n{\n\tCreateSide();')
    # Placement reads the console cursor at 80101de4 + 24/28, then scans each footprint twice.
    # The marker renderer at 800672bc takes map coordinates and a style (clear, blocked, concrete).
    for kind, mask, lower in (('Building', 'skirtMask', 1), ('Concrete', 'mask', 0)):
        site = f'display.Handle{kind}Placement'
        literal(site,
                '\tRECT clip = {0, gTabHeight, gViewportWidth, gTabHeight + gViewportHeight};\n'
                '\ts4 mouseY = gMousePos.y;\n'
                '\tif (mouseY < gTabHeight) return false;\n'
                '\tworldX = gViewportX + gMousePos.x;\n'
                '\tcellX = worldX / kMapTilePixels;\n'
                '\tcellY = (u4)(mouseY - gTabHeight + gViewportY) / kMapTilePixels;\n'
                '\tscreenX = gMousePos.x - worldX % kMapTilePixels;\n'
                '\tscreenY = mouseY - (u4)(mouseY - gTabHeight + gViewportY) % kMapTilePixels - gTabHeight;\n'
                '\tif (gViewportY <= kMapTilePixels && kMapTilePixels - gViewportY > screenY) screenY = kMapTilePixels - gViewportY;\n'
                '\tif (cellY <= 1) cellY = 1;\n',
                f"""	cellX = psxCursor.x / 256;
	cellY = -psxCursor.y / 256;
	s4 width = 0;
	s4 height = 0;
	s4 i;
	for (i = 0; i < 16; i++) {{
		if (({mask} & (1 << i)) && width < i % 4 + 1) width = i % 4 + 1;
	}}
	for (i = 0; i < 16; i++) {{
		if (({mask} & (1 << i)) && height < i / 4 + 1) height = i / 4 + 1;
	}}
	if (cellX < 0) cellX = 0;
	if (cellY < {lower}) cellY = {lower};
	if (cellX + width > psxCursor.columns) cellX = psxCursor.columns - width;
	if (cellY + height > psxCursor.rows) cellY = psxCursor.rows - height;
""")
        literal(site, '\ts4 screenY;\n\ts4 screenX;\n\ts4 worldX;\n', '')
        anchor = '\treturn allValid;' if lower else '\tif (anyValid)\n\t\treturn someValid;'
        cond = 'allValid == true' if lower else 'allValid == true || anyValid == true'
        literal(site, anchor, f'\tif ({cond}) {{\n\t\tpsxCursor.placementX = cellX;\n\t\tpsxCursor.placementY = cellY;\n\t}}\n' + anchor)
    site = 'display.HandleBuildingPlacement'
    literal(site, '\ts4 column;\n', '')
    literal(site, '\ts4 count;\n', '')
    literal(site, 'TImage *marker;', 's4 marker;')
    literal(site, '\t\tcolumn = 0;\n\t\tfor (count = kPlacementFootprintSideCells; count; count--) {',
            '\t\tfor (dx = 0; dx < kPlacementFootprintSideCells; dx++) {')
    literal(site, '\t\t\tcolumn++;\n', '')
    sub(site + '*3', r'\bcolumn\b', 'dx')
    literal(site, 'gBuildingPlacementConcreteImage : gBuildingPlacementClearImage', '2 : 0')
    literal(site + '*2', 'marker = gBuildingPlacementBlockedImage;', 'marker = 1;')
    for kind, marker, value in (('Building', 'marker', 'marker'), ('Concrete', 'gBuildingPlacementClearImage', '0'),
                                ('Concrete', 'gBuildingPlacementConcreteImage', '2'), ('Concrete', 'gBuildingPlacementBlockedImage', '1')):
        literal(f'display.Handle{kind}Placement', 'BlitClipTImage(image, &clip, screenX + dx * kMapTilePixels, '
                f'gTabHeight + screenY + dy * kMapTilePixels, {marker}, true, true);', f'PsxDrawMarker(cellX + dx, cellY + dy, {value});')
    literal('display.HandleConcretePlacement',
            'if (!(flags & CFLAGS_CONCRETE) && (newConcreteMask & bit))\n\t\t\t\t\t\t\tPsxDrawMarker(cellX + dx, cellY + dy, 0);\n'
            '\t\t\t\t\t\telse\n\t\t\t\t\t\t\tPsxDrawMarker(cellX + dx, cellY + dy, 2);',
            'if ((flags & CFLAGS_CONCRETE) || !(newConcreteMask & bit))\n\t\t\t\t\t\t\tPsxDrawMarker(cellX + dx, cellY + dy, 2);\n'
            '\t\t\t\t\t\telse\n\t\t\t\t\t\t\tPsxDrawMarker(cellX + dx, cellY + dy, 0);')
    # +f48 reads the Y byte directly from the carrier, without the desktop reference local.
    literal('unit.UpdateUnit', '\t\t\tu1 &targetY = unit->targetY; // FORCED: unit->targetY\n', '')
    literal('unit.UpdateUnit', 'target.y = targetY;', 'target.y = unit->targetY;')
    literal('unit.UpdateUnit', '&unit->targetX, &targetY, kCarrierLandingSearchRadius', '&unit->targetX, &unit->targetY, 8')
    literal('unit.UpdateUnit', 'toY = targetY;', 'toY = unit->targetY;')
    # No early side mask in the +a4 delay slot. The first call masks side at +114.
    literal('unit.MoveUnit',
            '\tif (side >= kMaxSides) {\n'
            '\t\tDebugFatal("MoveUnit", "Invalid Side");\n'
            '\t}\n', '')
    # Carrier and refinery paths go directly to the flag test and the pool lookup.
    literal('unit.UpdateUnit',
            '\t\t\tif (unit->enemyIndex == kNoPoolIndex) {\n'
            '\t\t\t\tDebugFatal("Unit.cpp", "EnemyIndex out of range (1)");\n'
            '\t\t\t}\n', '')
    literal('unit.UpdateUnit',
            '\t\t\t\t\t\tif (unit->refineryIndex == kNoPoolIndex) {\n'
            '\t\t\t\t\t\t\tDebugFatal("Unit.cpp", "refineryIndex out of range (1)");\n'
            '\t\t\t\t\t\t}\n', '')
    # These entry points consist of jr ra and its empty delay slot.
    for site in ('side.TSide::LetAITakeOver', 'network.ProcessMiscOrderQueue'):  # 80048480, 8005491C
        owner, name = site.split('.')
        if module == owner:
            d, = [d for d in kept if d.name == name]
            bodies[d] = d.head + '\n{\n}'

    # Scratchpad symbols in the survey only. The 60 scores end just before the probe saves.
    # 8001FD80 +16c/+1e4 form the same base. Both loops advance by four and stop at 60.
    literal('ai.FindBestUnitToBuild', 'float unitScore[kMaxAllowableUnitTypes];', 'extern float unitScore[kMaxAllowableUnitTypes];')
    # 8002C6C4 passes seven addresses at +f0 and +1260. Saved probe values go to f0..fc at +934..950.
    line = 's4 minorIncrement, diagonalIncrement, diagonalX, diagonalY, majorX, majorY, error;'
    literal('pathfind.FindPath', line, 'extern ' + line)
    for probe in ('right', 'left'):
        for field in ('Count', 'StartIndex'):
            saved = probe + 'ProbeSaved' + field
            assignment = saved + ' = g' + probe.title() + 'ProbePath' + field + ';'
            literal('pathfind.FindPath', 'u4 ' + assignment, 'extern u4 ' + saved + ';\n\t\t' + assignment)
    # 8004C238 stores the concrete bit, clears ownership, then inserts the side (+1d4/+1fc/+224).
    flags = 'gGameMap.map[gCellRows[y + row] + x + column].flags'
    literal('model.AddConcrete', flags + ' &= ~kMapCellConcreteSideMask;\n\t\t\t\t\t' + flags + ' |= (side << kMapCellConcreteSideShift) | CFLAGS_CONCRETE;',
            flags + ' |= CFLAGS_CONCRETE;\n\t\t\t\t\t' + flags + ' &= ~kMapCellConcreteSideMask;\n\t\t\t\t\t' + flags + ' |= side << kMapCellConcreteSideShift;')
    # ProcessOrder +1660 and +16a8 both return. No clock call or draw-state writes.
    sub('model.ProcessOrder*2', r'\t\t\tif \(gGameType == GameTypeInternet(?: && gGameEndState == eMainGameEndUnset)?\) \{\n'
        r'\t\t\t\tgGameEndState = eMainGameEndOpponentSurrender;\n\t\t\t\tgGameEndTime = GetTickCount\(\);\n\t\t\t\}\n', '')
    literal('model.ProcessOrder', '''		case eModelGameplayOrderDrawOffer:
			if (order->state) {
				if (order->side == gSideId) {
					gLocalDrawOffered = true;
					gRemoteDrawOffered = false;
				} else {
					gLocalDrawOffered = false;
					gRemoteDrawOffered = true;
				}
			} else {
				gLocalDrawOffered = false;
				gRemoteDrawOffered = false;
			}
			break;
		case eModelGameplayOrderDrawAccept:
			if (order->side == gSideId) gLocalDrawOffered = true;
			else if (gLocalDrawOffered) gRemoteDrawOffered = true;
			break;
''', '\t\tcase eModelGameplayOrderDrawOffer:\n\t\tcase eModelGameplayOrderDrawAccept:\n\t\t\tbreak;\n')
    # +940/+a70/+b3c skip formatting in non-network games. QueueMessage is still called.
    sub('model.ProcessOrder*3', r'(?m)^(\t+)\} else \{\n\1\tsprintf\(gProcessOrderBuffer, "%s %s %s", (?:gNetPlayerName|GetTextString\(GetTextID\("UI_Computer"\), true\)),\n'
        r'\1\t\tGetTextString\(GetTextID\("(?:Ally|BreakAlly)"\), true\), [^\n]+\n\1\}', r'\1}')
    # Text indices select halfword offsets into one string pool. Names use queue byte 0x31 (+980/+998).
    for key, index, n in (('Ally', 75, 1), ('BreakAlly', 76, 2), ('UnableToAlly', 179, 1)):
        literal(f'model.ProcessOrder*{n}', f'GetTextString(GetTextID("{key}"), true)', f'GetTextString({index})')
    sub('model.ProcessOrder*6', r'gScorePlayerNames\[(order->(?:side|indices\[0\]))\]', r'GetTextString(180 + gOrderQueue[\1].colourId)')
    return bodies


def original(path):
    data = path.read_bytes()
    # IDA saves can interleave four flag bytes per address, with the original byte first. A raw .text export is accepted too.
    for offset in (None, 2514253 * 4 + 1, 3005781 * 4 + 2):
        section = data if offset is None else data[offset:offset + 4*(END-BASE):4]
        if len(section) == END-BASE and hashlib.sha256(section).hexdigest() == DIGEST:
            return section
    raise ValueError('Unexpected database layout or image. Supply the verified raw DUNE.EXE .text segment.')


class Function:
    def __init__(self, name, start, code):
        self.name, self.start, self.code, self.relocs = name, start, code, {}
        self.va = None


def elf(path):
    """Functions of the object in address order. Relocations are {offset: (kind, symbol or (section, offset))}."""
    data = path.read_bytes()
    if data[:6] != b'\x7fELF\x01\x01' or struct.unpack_from('<HH', data, 16) != (1, 8):
        raise ValueError('Expected MIPS ELF32 object')
    table = struct.unpack_from('<I', data, 32)[0]
    stride, count, names = struct.unpack_from('<HHH', data, 46)
    headers = [struct.unpack_from('<10I', data, table + i * stride) for i in range(count)]

    def section(i):
        return data[headers[i][4]:headers[i][4]+headers[i][5]]

    def label(i):
        return section(names)[headers[i][0]:].split(b'\0')[0].decode()

    text = next(i for i in range(count) if label(i) == '.text')
    code = section(text)
    sym = next(i for i, h in enumerate(headers) if h[1] == 2)
    strings = section(headers[sym][6])
    entries = list(struct.iter_unpack('<IIIBBH', section(sym)))
    functions = sorted((Function(strings[n:].split(b'\0')[0].decode(), pos, code[pos:pos+size])
                        for n, pos, size, flags, _, index in entries if index == text and flags & 15 == 2 and size), key=lambda f: f.start)
    starts = [f.start for f in functions]
    for i, h in enumerate(headers):
        if h[1] != 9 or h[7] != text:
            continue
        relocs = list(struct.iter_unpack('<II', section(i)))
        for n, (pos, info) in enumerate(relocs):
            entry = entries[info >> 8]
            kind = info & 255
            at = bisect.bisect_right(starts, pos) - 1
            if at < 0 or pos >= starts[at] + len(functions[at].code):
                continue
            word = struct.unpack_from('<I', code, pos)[0]
            low = word & 0xffff if word & 0x8000 == 0 else (word & 0xffff) - 0x10000
            if kind == 4:
                addend = (word & 0x3ffffff) * 4
            elif kind == 5:
                pair = next((p for p, q in relocs[n+1:] if q == (info & ~255 | 6)), None)
                addend = (word & 0xffff) << 16
                if pair is not None:
                    tail = struct.unpack_from('<h', code, pair)[0]
                    addend += tail
            else:
                addend = low
            if entry[3] & 15 == 3:
                target, addend = (label(entry[5]), addend if kind != 6 else addend), 0
            else:
                target = strings[entry[0]:].split(b'\0')[0].decode()
            functions[at].relocs[pos - starts[at]] = (kind, target, addend)
    return functions


def words(data):
    return list(struct.unpack('<%dI' % (len(data) // 4), data))


FIELDS = {4: 0xfc000000, 5: 0xffff0000, 6: 0xffff0000, 7: 0xffff0000}


def split_sections(function):
    """Words with every relocated address field cleared."""
    result = words(function.code)
    for pos, (kind, _, _) in function.relocs.items():
        result[pos // 4] &= FIELDS[kind]
    return result


def implied(va, reference, function):
    """{symbol: address} as the reference has it, for a function whose other bits are equal."""
    found, high = [], {}
    left = words(reference)
    for pos, (kind, symbol, addend) in sorted(function.relocs.items()):
        word = left[pos // 4]
        low = (word & 0xffff) - ((word & 0x8000) << 1)
        if kind == 4:
            if isinstance(symbol, tuple) and function.start <= symbol[1] < function.start + len(function.code):
                found.append(('self', ((word & 0x3ffffff) << 2 | 0x80000000) - (symbol[1] - function.start)))
            else:
                found.append((symbol, ((word & 0x3ffffff) << 2 | 0x80000000) - (addend if isinstance(symbol, str) else 0)))
        elif kind == 7:
            found.append((symbol if isinstance(symbol, str) else (symbol[0], symbol[1]), GP + low - (addend if isinstance(symbol, str) else 0)))
        elif kind == 5:
            high[symbol if isinstance(symbol, str) else symbol[0]] = (word & 0xffff) << 16
        else:
            key = symbol if isinstance(symbol, str) else symbol[0]
            if key in high:
                base = high[key] + low
                found.append((symbol, base - (addend if isinstance(symbol, str) else 0)))
    return found


def score(function, va, reference):
    left, right = words(reference), split_sections(function)
    masks = defaultdict(lambda: 0xffffffff)
    if len(left) == len(right):
        for pos, (kind, _, _) in function.relocs.items():
            left[pos // 4] &= FIELDS[kind]
    else:
        # Lengths differ: clear the address fields that can be recognised on their own.
        masks = {(kind, words(function.code)[pos // 4] >> 26) for pos, (kind, _, _) in function.relocs.items()}
        left = [w & 0xfc000000 if w >> 26 in (2, 3) else w & 0xffff0000 if w >> 26 == 15 else w for w in left]
        right = [w & 0xfc000000 if w >> 26 in (2, 3) else w & 0xffff0000 if w >> 26 == 15 else w for w in right]
    if left == right:
        return 100.0
    return min(99.999, round(100 * difflib.SequenceMatcher(None, left, right, autojunk=False).ratio(), 3))


def current_release(text):
    """Keep the 1.06 side of the DUNE_PATCH guards. The rules see us4 as the s4 that it is there."""
    result, stack = [], []
    for line in text.split('\n'):
        word = line.strip()
        if word.startswith('#if'):
            keep = word.startswith('#if DUNE_PATCH >') if 'DUNE_PATCH' in word else None
            stack.append(keep)
            if keep is not None:
                continue
        elif stack and stack[-1] is not None and word == '#else':
            stack[-1] = not stack[-1]
            continue
        elif stack and word.startswith('#endif'):
            if stack.pop() is not None:
                continue
        if False not in stack:
            result.append(line)
    return re.sub(r'\bus4\b', 's4', '\n'.join(result))


def read(path):
    """Text of a file without the #line directives, which only set the recorded line numbers of the PC build."""
    text = re.sub(r'^#line .*\n', '', path.read_bytes().decode('latin-1').replace('\r\n', '\n'), flags=re.M)
    return current_release(text)


class Definition:
    """A function definition with its braces in the first column. START and END are line numbers."""

    def __init__(self, lines, start, brace, end):
        self.start, self.end = start, end
        self.head, self.body = '\n'.join(lines[start:brace]).split('//')[0].rstrip(), '\n'.join(lines[start:end])
        self.name = re.search(r'([\w:~]+)\s*\(', self.head)[1]
        self.static, self.inline = 'static ' in self.head, bool(re.search(r'\binline\b', self.head))
        above = []
        while start and lines[start-1].startswith('//'):
            start -= 1
            above.append(lines[start])
        above = '\n'.join(above)
        self.pc = {int(v, 16) for v in re.findall(r'0x([0-9A-Fa-f]{8})\b', above) if not v.startswith('8')}
        self.psx = {int(v, 16) for v in re.findall(r'PSX 0x(8[0-9A-Fa-f]{7})\b', above)}


def definitions(lines):
    result = []
    for brace, line in enumerate(lines):
        if line != '{' or not lines[brace-1].split('//')[0].rstrip().endswith((')', ') const')):
            continue
        start = brace - 1
        while lines[start][:1].isspace():
            start -= 1
        if '(' in lines[start] and not lines[start].startswith('#'):
            result.append(Definition(lines, start, brace, lines.index('}', brace) + 1))
    return result


def flatten(name, layouts, seen, out):
    """Project headers in the order the source includes them, each one once."""
    if name in seen or name not in KEPT_HEADERS and any(name.startswith(s) for s in SKIPPED_HEADERS):
        return
    seen.add(name)
    text = read(CODE / name)
    out.append(include_all(re.sub(r'^\s*#pragma once.*$', '', adapt(text, layouts, name), flags=re.M), name, layouts, seen))


def include_all(text, name, layouts, seen):
    def replace(match):
        out = []
        if match[1] == '"':
            flatten(match[2].replace('../', ''), layouts, seen, out)
        return '\n'.join(out) + '\n' if out else ''
    return re.sub(r'^[ \t]*#[ \t]*include[ \t]*(["<])([^">]+)[">].*$', replace, text, flags=re.M)


def translate(module, text, rows):
    """The module's source with the bodies the PlayStation program does not share left out."""
    # The AI routines that nothing calls are inline on PC. The PlayStation program has them as ordinary functions.
    lines = re.sub(r'^inline (?=.*\w::\w)', '', text, flags=re.M).split('\n')
    defs = definitions(lines)
    wanted = {int(r['pc_va'], 16) for r in rows if r['pc_va']}
    wanted_psx = {int(r['psx_va'], 16) for r in rows}
    kept = [d for d in defs if d.pc & wanted or d.psx & wanted_psx]
    found = set().union(*(d.pc | d.psx for d in kept)) if kept else set()
    missing = [r['function'] + ' ' + (r['pc_va'] or r['psx_va']) for r in rows if int(r['pc_va'] or r['psx_va'], 16) not in found]
    if missing:
        raise ValueError(f'{module}: no definition for {missing}')
    helpers = {d.name: d for d in defs if d.static and d not in kept}
    todo = list(kept)
    while todo:
        body = todo.pop().body
        for name in set(re.findall(r'\b\w+\b', body)) & set(helpers):
            helper = helpers.pop(name)
            kept.append(helper)
            todo.append(helper)
    for d in defs:
        if d not in kept:
            for n in range(d.start, d.end):
                lines[n] = ''
            if not d.static and '::' not in d.name and d.name != 'WinMain':
                lines[d.start] = re.sub(r'\s+', ' ', d.head) + ';'
    projected = console_bodies(module, kept)
    for d in reversed(defs):
        if d in kept:
            lines[d.start:d.end] = [projected[d]]
    return '\n'.join(lines), [d for d in defs if d in kept and not d.inline]


def unit(module, rows, edit=None):
    """Complete translation unit for one module. EDIT can change the module's text for an experiment."""
    text = adapt(read(CODE / (module + '.cpp')), set(), module + '.cpp')
    if edit:
        text = edit(text)
    if module == 'pathfind':
        # Two console overloads share one PC address. Derive both from the same arithmetic.
        path_defs = definitions(text.split('\n'))
        step = next((d for d in path_defs if d.name == 'AdvancePathLine'), None)
        scalar = next((d for d in path_defs if d.name == 'GetGridFacing'), None)
        if scalar is None:
            raise ValueError('pathfind: missing scalar GetGridFacing definition')
        points = checked(module, scalar.body, r'\(s4 sourceX, s4 sourceY, s4 targetX, s4 targetY\)', '(POINT start, POINT target)')
        points = checked(module, points, r'\b(source|target)([XY])\b', lambda m: ('start' if m[1] == 'source' else 'target') + '.' + m[2].lower(), 4)
        text = checked(module, text, re.escape(scalar.body), lambda m: scalar.body + '\n\n// PSX 0x8002BB24\n' + points)
    text, order = translate(module, text, rows)
    layouts = set()
    body = include_all(text, module, layouts, set())
    # The macros must follow the prototypes in the headers and stay out of the declarations.
    macros = '\n'.join(f'#define {name}(args...) ((void)(args))' for name in DEBUG_CALLS)
    first = min(re.search('^' + re.escape(d.head) + r'[^;\n]*\n\{', body, re.M).start() for d in order)
    cut = body.rfind('\n\n', 0, first)
    psx = CONSOLE + contracts(read(HERE / 'psx-compat.h'), 'psx-compat.h')
    front, back = psx.split('// After the headers.\n')
    if module == 'pathfind':
        # Two steps in BuildPathObstacleWaypoints and one in FindPath are expanded. Use the actual shared helper.
        if step is None or step.body in text or text.count('current = AdvancePathLine(') != 3:
            raise ValueError('pathfind: expected AdvancePathLine and three steps')
        back += 'inline ' + step.body + '\n'
    if module in ('map', 'unit'):
        # Both two-coordinate lookups pass three stack outputs directly to 80049CC0.
        wrapper = next((d for d in definitions(read(CODE / 'world.cpp').split('\n')) if d.head.startswith('TBuilding *GetBuildingOnTile(')), None)
        if wrapper is None or text.count('GetBuildingOnTile(column, row)') != 1:
            raise ValueError(f'{module}: expected one two-coordinate GetBuildingOnTile call and its wrapper')
        back += 'inline ' + wrapper.body + '\n'
    if module == 'side':
        # The free-list pointers are defined here, accessed at gp+118 and gp+11c.
        back += 'TObject *TSide::freeObjectTail = 0;\nTObject *TSide::freeObjectHead = 0;\n'
    prefix, rest = body[:cut], body[cut:]
    if module in ('main', 'mission'):
        back += 'extern char *psxText;\nextern unsigned short *psxTextOffsets;\n'
    if module == 'mission':
        # Resource names at 80175004/10. The callers at 80040a30, 8003f5d0 and 8003fb8c ignore the results.
        back += 'extern const char psxVarsKey[], psxTechPosKey[];\nint PsxMessageIndex(short);\nvoid PsxLoadResource(const char *, void *);\n'
        for old, new in (('bf ReadVariables(void)', 'void ReadVariables(void)'), ('bf LoadTechPos(void)', 'void LoadTechPos(void)'),
                         ('u1 CreateSide(s4 unusedIndex)', 'void CreateSide(s4 unusedIndex)')):
            prefix = checked(module, prefix, re.escape(old + ';'), new + ';')
            rest = checked(module, rest, re.escape(old + '\n{'), new + '\n{')
    if module == 'unit':
        # No volatile argument home at 8003d230.
        rest = checked(module, rest, r'UnitEndConcealment\(TUnit \* volatile unit\)', 'UnitEndConcealment(TUnit *unit)')
    if module == 'display':
        back += """struct TPsxCursor {
    char unknown00[0x24];
    s4 x, y;
    char unknown2C[0x1C];
    s2 columns, rows;
    char unknown4C[5];
    u1 placementX, placementY;
};
extern TPsxCursor psxCursor;
void PsxDrawMarker(s4, s4, s4);
"""
        # a2 is saved as the anyValid byte at +58. There is no destination image.
        old = 'HandleConcretePlacement(u4 mask, u4 newConcreteMask, TImage *image, bf anyValid)'
        new = 'HandleConcretePlacement(u4 mask, u4 newConcreteMask, bf anyValid)'
        prefix = checked(module, prefix, re.escape(old + ';'), new + ';')
        rest = checked(module, rest, re.escape(old + '\n{'), new + '\n{')
    if module in ('world', 'mission'):
        # 800485b4 ends with the byte store and no result mask. Its caller discards the result.
        prefix = checked(module, prefix, re.escape('u1 CreateSide();'), 'void CreateSide();')
    if module == 'world':
        rest = checked(module, rest, re.escape('u1 CreateSide()\n{'), 'void CreateSide()\n{')
        rest = checked(module, rest, re.escape('gSidesToProcess++;\n\treturn gSidesToProcess;'), 'gSidesToProcess++;')
    if module == 'model':
        # As in the mission text lookup, the index is a halfword. +9a0 and +9ac add 180 before scaling.
        back += 'extern u2 *gPsxTextOffsets;\nextern ch *gPsxText;\n'
        back += 'static inline const ch *GetTextString(s2 id) { return gPsxText + gPsxTextOffsets[id]; }\n'
    # These two local prototypes would expand the debug macros.
    late = {'ai': 'AIDebugPrint', 'network': 'NetLog'}
    if module in late:
        rest = checked(module, rest, r'^void ' + late[module] + r'\([^\n]*\);$', '', flags=re.M)
    if module == 'main':
        # Retain the out-of-line copy while expanding calls.
        rest = checked(module, rest, r'^u4 Random\(', 'u4 (Random)(', flags=re.M)
    return front + prefix + '\n' + back + macros + rest + '\nextern int gPsxTail[4];\nint gPsxTail[4] = {1};  // maspsx cannot leave .sdata for .eh_frame.\n', order


def compile_unit(module, rows, edit=None, tag=''):
    source, order = unit(module, rows, edit)
    WORK.mkdir(parents=True, exist_ok=True)
    stem = WORK / (module.replace('/', '_') + tag)
    source = source.encode('latin-1')
    digest = hashlib.sha256(source + (ROOT / 'toolkit/psx_probe.py').read_bytes()).hexdigest()
    cpp, obj, mark, log = (stem.with_name(stem.name + s) for s in ('.cpp', '.o', '.sha', '.log'))
    if not (obj.exists() and mark.exists() and mark.read_text() == digest):
        mark.unlink(missing_ok=True)
        cpp.write_bytes(source)
        with log.open('wb') as stream:
            result = subprocess.run([str(ROOT / 'ws.cmd'), 'run', 'dune2000', 'psx-probe', str(cpp), '-o', str(obj)], cwd=ROOT,
                                    stdout=stream, stderr=subprocess.STDOUT)
        if result.returncode:
            raise RuntimeError(f'{module}: compilation failed. See {log}')
        mark.write_text(digest)
    functions = elf(obj)
    # GCC emits the functions in source order, then the out-of-line copies of inlines.
    result, at = {}, 0
    for d in order:
        short = d.name.split('::')[-1]
        while at < len(functions) and not re.match(re.escape(short) + r'(__|$)', functions[at].name):
            at += 1
        if at == len(functions):
            raise ValueError(f'{module}: {d.name} is not in the object')
        result[id(d)] = functions[at]
        at += 1
    table = {}
    for row in rows:
        key = int(row['psx_va'], 16)
        if not any(key in d.psx for d in order):
            key = int(row['pc_va'], 16)
        table[row['psx_va']] = next(result[id(d)] for d in order if key in d.pc or key in d.psx)
    return table


def inventory():
    with (HERE / 'psx-inventory.csv').open(newline='', encoding='utf-8') as stream:
        rows = list(csv.DictReader(stream))
    if not rows or len({r['psx_va'] for r in rows}) != len(rows):
        raise ValueError('Missing inventory or duplicate PSX address')
    return rows


def survey(reference, modules=None):
    rows = inventory()
    groups = defaultdict(list)
    for row in rows:
        groups[row['module']].append(row)
    if modules:
        groups = {m: groups[m] for m in modules}

    def one(item):
        try:
            return item[0], compile_unit(*item)
        except (RuntimeError, ValueError) as error:
            return item[0], error

    with ThreadPoolExecutor(2) as pool:
        built = dict(pool.map(one, groups.items()))
    errors = [str(e) for e in built.values() if isinstance(e, Exception)]
    if errors:
        raise SystemExit('\n'.join(errors))
    results, links = [], {}
    shared = Counter(id(f) for table in built.values() for f in table.values())
    for module, table in built.items():
        for va, f in table.items():
            if shared[id(f)] == 1:
                links.setdefault(f.name, int(va, 16))
    votes = defaultdict(Counter)
    pending = []
    for module, group in groups.items():
        for row in group:
            va, size, f = int(row['psx_va'], 16), int(row['psx_bytes']), built[module][row['psx_va']]
            ref = reference[va-BASE:va-BASE+size]
            value = score(f, va, ref)
            result = dict(psx_va=row['psx_va'], pc_va=row['pc_va'], module=module, function=row['function'], psx_bytes=size,
                          rebuilt_bytes=len(f.code), similarity=value, status='different', note='')
            results.append(result)
            if value == 100:
                pending.append((result, va, f, implied(va, ref, f)))
                for symbol, address in pending[-1][3]:
                    if symbol != 'self':
                        votes[symbol if isinstance(symbol, str) else (module, symbol)][address] += 1
    for result, va, f, addresses in pending:
        wrong = []
        for symbol, address in addresses:
            if symbol == 'self':
                expected = va
            elif isinstance(symbol, str):
                expected = DATA.get(symbol, links.get(symbol))
            else:
                expected = None
            if expected is None:
                expected = votes[symbol if isinstance(symbol, str) else (result['module'], symbol)].most_common(1)[0][0]
            if expected != address:
                wrong.append(f'{symbol}={address:#x}')
        result['status'] = 'addresses differ' if wrong else 'exact'
        result['note'] = ' '.join(wrong)
    return results


def summary(results):
    exact = [r for r in results if r['status'] == 'exact']
    line = f'{len(exact)} of {len(results)} exact ({sum(r["psx_bytes"] for r in exact)} of {sum(r["psx_bytes"] for r in results)} bytes)'
    for level in (95, 90, 80):
        line += f', {sum(r["similarity"] >= level for r in results)} at {level} or more'
    return line


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('image', type=Path, help='Local DUNE.EXE.idb, .i64 or exported raw .text')
    parser.add_argument('--module', action='append', help='Only this module')
    args = parser.parse_args()
    results = survey(original(args.image), args.module)
    if not args.module:
        with (WORK / 'scores.csv').open('w', newline='', encoding='utf-8') as stream:
            writer = csv.DictWriter(stream, fieldnames=results[0])
            writer.writeheader()
            writer.writerows(sorted(results, key=lambda row: -row['similarity']))
        print(WORK / 'scores.csv')
    for module in sorted({r['module'] for r in results}):
        print(f'{module:10}', summary([r for r in results if r['module'] == module]))
    print(f'{"all":10}', summary(results))


if __name__ == '__main__':
    main()
