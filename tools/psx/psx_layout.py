"""Generate candidate PSX record declarations only in the survey translation unit."""
import re

# Rows list members in memory order. Preserve the desktop type unless overridden.
# A colon introduces a width change. Array bounds can also differ between targets.
ORDER = {
    # GameLoop +794..7d4 initializes the console prefix. Desktop mouse positions and presets have no proven slots.
    'TDisplayTacticalData': '''
        sidebarMode previousSidebarMode sidebarActionMode showRadarScores placementValid buildingScroll unitScroll
        previousBuildingScroll previousUnitScroll draggingBandBox radarFade lowMoneyWarningLatched radarOnline
    ''',
    'TModelOrderData': 'timing orderID state indexCount parameter1A parameter1C parameter1E targetIndex targetSide type side indices',
    'TMainOrderState': '''
        confirmedTiming reportedFrameRate reportedRoundTripMs orders unknown0014 lastContiguousOrderID nextOrderIDToProcess
        lastProcessedOrderID pendingOrderIDs pendingOrderSlotCount lastHeardTick quitTiming houseId colourId handicap playerActive
        networkParticipant pulseReceived quitPending
    ''',
    'TGameMapCell': 'flags tileIndex shroudIndex craterDamage',
    'TUnit': """
        x y height destinationPixelX destinationPixelY facing barrelFacing targetBarrelFacing
        targetX targetY blockFromX blockFromY blockToX blockToY stepsMin movementSteps
        savedTargetX savedTargetY cellSlotTo cellSlotFrom speed flags state:u8 oldState:u8 infantryAnimation:u8
        health:i16 enemyIndex routeLength routeDelay refineryIndex repairPadIndex damageSourceIndex
        routeX routeY type turnCountdown barrelTurnCountdown firingCountdown colourFlashCountdown
        animationFrame stateDelay enemySide smokeCountdown aiGroup behaviorData activityAge firingAge blockFromAge
        oldSide deliveryOrDeviationData destructionCountdown damageSourceSide concealmentCountdown routeCount routeMode
        infantryAnimationBank selectedGroup routeBlocked
    """,
    'TBuilding': """
        x y unknown0008 wallImage barrelFacing targetBarrelFacing targetX targetY minTileX minTileY maxTileX maxTileY
        unknown001A health flags enemyIndex state:u8 type selected barrelTurnCountdown firingCountdown colourFlashCountdown
        artFrame unknown003A destructionCountdown enemySide smokeCountdown buildupFrame animationFrame ownerSide activityAge
        objectIndex buildupStartTick addedTick smokeMask damageSourceSide damageSourceIndex
    """,
    'TBullet': """
        remainingFlightTicks flags velocityX velocityY projectileSpeed sourceIndex homingIndex type homingSide ownerSide
        unknown001B targetX targetY launchDelay x y height unknown0030 fallSpeed animationFrame facing previousFacing
    """,
    'TObject': 'unit next prev headLink tailLink index recordKind:u8',
    'TSideDelivery': 'tick x y unitTypes unknown0030 type deployAction dispatched status',
    'TSideQueueEntry': 'waitTicks unitIndex carrierIndex fromX fromY toX toY unknown0004 status resumeState:u8',
    'TSideBuildJob': 'accruedCost paidCost itemType progress previousProgress onHold specialOrderPending',
    'TSide': """
        deliveries fBuildingBuildJob fUnitBuildJobs fUpgradeBuildJob queue
        unitHead unitTail buildingHead buildingTail bulletHead bulletTail explosionHead explosionTail auxiliaryObjectHead auxiliaryObjectTail
        fLastAddedUnit spiceReal spiceCapacity cashReal cashDrip spiceDrip pendingUnitCounts stockCounts starportPrices
        fStarportPriceUpdateCountdown fStarportStockUpdateCountdown refund powerProduced powerUsed powerPercent drawnPowerPercent
        fUnknown245BC currentUnits starportTypes upgradeTypes harvested fUnitsBuilt fBuildingsBuilt unitsLost buildingsLost
        unitsKilled buildingsDestroyed buildingIconCount fPreviousBuildingIconCount buildingIcons
        unitIconCount fPreviousUnitIconCount unitIcons primaryConyard primaryLightFactory primaryHeavyFactory primaryHighTech
        primaryAtHighTech primaryBarracks primaryWor primaryStarport fPrimaryAtreidesPalace fPrimaryHarkonnenPalace fPrimaryOrdosPalace
        fStarportPurchasePending fStarportDeliveryPending baseAreaMinY baseAreaMaxY baseAreaMinX baseAreaMaxX queueCount queueMinimumCount
        active fUnknown24251 sideId fHouseID buildingUpgradeLevels harvesterCount fCarryallCount buildingCounts buildableBuildings
    """,
    'CEnemyAI': """
        fDefenceAreas fInitialBuildingPositions[100] fGroups fPlacementExclusionMinX fPlacementExclusionMinY
        fPlacementExclusionMaxX fPlacementExclusionMaxY fUnitTargetDistanceWeight fBuildingTargetDistanceWeight fStarportPriceFactor
        fSpeedWeight fHPWeight fFirePowerWeight fDefendBuildingPriority fAttackBuildingPriority fBuildingRepairThreshold
        fUnitBuildPriority fUnitRepairThreshold fUnitTargetPriority fBuildingBuildRatio fBuildingRebuildDelay fMaxBuildings
        fBuildingPickWaitCount fUnitRepairTickCount fSquishRangeSquared fSideAttackCountdown fUnknown0020 fFallbackBaseX fFallbackBaseY
        fFirstAttackBuildingDelay fTimeBetweenBuildingAttacks fBuildingAttackCountdown fFirstAttackUnitDelay fTimeBetweenUnitAttacks
        fUnitAttackCountdown fEmergencyBuildRate fMinBaseStrength fMaxBaseStrength fBaseDefenceRadiusSquared fGuardGroupStrengthScale
        fBuildDelay fUnitBuildRate fUnknown1D30 fProtectTicks fDefendTicks fBuildingRepairTicks fUnitRepairTicks
        fCashStash fSpecialWeaponStartTick fSelectedUnitIndex fBuildingPlacementAttempts fUnknown1D22
        fSide fBestTargetSide fBuildSelectionRandomRange fPlacementExclusionEnabled fSquishInfantry fBaseDefenceEnabled
        fGoBerserk fBuildingPickPending fInitialBuildingCount fFreePercentage fAttackUnitStrength fAttackBuildingStrength
        fProtectStrength fDefendStrength fGuardStrength fMaxAttackUnitGroups fMaxAttackBuildingGroups fMaxProtectGroups fMaxDefendGroups
        fMaxGuardGroups fUnknown0F46 fAttackSideRetentionThreshold fNeedsHarvesters fUnknown0F55 fGuardBuildingsEnabled fBaseX fBaseY
        fAttackBuildingRandomPercentage fBuildUnitRandomPercentage fTimingRandomPercentage fGroupSizeRandomPercentage fMorale
        fDefendAreaEnabled fAttackSidePriority fProtectUnit fHarvestersPerRefinery fCarryallsPerRefinery fRecogniseThreatEnabled
        fBaseDefenceGroup fMaxRepairUnits fRepairUnitsEnabled fRepairGuardingUnits fMoraleModifier fEmergency fMinMorale
        fAirliftPercentage fUseMaxBaseStrength _gap2 fReserveGroup fBaseGroup fIsAI fAirliftAndAttack fRebuildBuildingsEnabled
        fRepairBuildingGroup fBuildingPlacementX fBuildingPlacementY fConcrete fBuildingPlacementType fConcretePlacementMask
        fDefenceAreaCount fBaseDefenceAreaIndex fPractice fBuyUnitsFromStarportEnabled fUpgradeBuildingsEnabled fNoFundsOverride
        fSellingDisabled fDefenceOverride fBuildingCashOverride
    """,
}

# The two traces and FindPath compare against 0x1c2, independent of the desktop path buffers.
LIMITS = {'network.h': ('kMaxOrderIndices', 40), 'pathfind.h': ('kMaxPathPoints', 450), 'side.h': ('kMaxUnitsPerSide', 1200)}

# Owners and counts include forward declarations. Width changes apply to both sides of each call.
CONTRACTS = (
    # All four calls to 80023B6C pass group and zero, leaving a3 unset.
    ('ai.h ai.cpp', 'GroupStable(u1 group, s4 unusedX, s4 unusedY)', 'GroupStable(u1 group, s4 unusedX)'),
    # DoSpecialWeapons reloads the job index with lb at five sites, including +384 and +5f0.
    ('ai.h ai.cpp', 'ItemReady(u1 behavior, ch *jobSlot)', 'ItemReady(u1 behavior, s1 *jobSlot)'),
    ('ai.cpp', 'ch jobSlot;', 's1 jobSlot;'),
    ('pathfind.h pathfind.cpp', 's4 CanUnitUseSquare(', 'u1 CanUnitUseSquare('),  # All 28 calls mask v0 with 255.
    ('unit.h unit.cpp', 'UnitCanMove(TUnit *unit, s4 allowAwaitingPickup', 'UnitCanMove(TUnit *unit, u1 allowAwaitingPickup'),
    ('pathfind.cpp*2', 'RotateFacing45(s4 angle, s4 clockwise', 'RotateFacing45(s4 angle, u1 clockwise'),
    ('psx-compat.h', 'extern int gGameType;', 'extern unsigned char gGameType;'),
    ('uimanager.h', 'extern s4 gGameType;', 'extern u1 gGameType;'),
    ('main.h', 'extern u1 gPlayerCheatReportFlags[];', 'extern u1 gPlayerCheatReportFlags[8];'),
    ('map.h map.cpp', 's4 gCellRows[128]', 'u2 gCellRows[128]'),
    ('world.cpp', 'u1 gSideHouseIDs[kMaxSides] = {0};', ''),  # Scratchpad at 1f800320, never addressed from gp.
)

# One-byte values on PSX, probably short enumerations. Both shooting routines load argument eight with lbu.
SHORT_ENUMS = (
    ('main', 's4 gGameState'), ('unit', 'UnitAdjustState(TUnit *unit, s4 state'), ('unit', 'SetBuildingState(TBuilding *building, s4 state'),
    ('side', 'u1 attribute, s4 resumeState'), ('side', 'AddThingToLists(TObject *slot, u4 kind'), ('unit', 'UnitSetInfantryAnimation(TUnit *unit, s4 animation'),
    ('unit', 'u1 targetSide, s2 targetIndex, u4 targetKind'),
)

RECORDS = {
    'main.h': ('TDisplayTacticalData',),
    'network.h': ('TModelOrderData', 'TMainOrderState'), 'map.h': ('TGameMapCell',), 'unit.h': ('TUnit', 'TBuilding', 'TBullet', 'TObject'),
    'side.h': ('TSideDelivery', 'TSideQueueEntry', 'TSideBuildJob', 'TSide'), 'ai.h': ('CEnemyAI',),
}


def checked(owner, text, pattern, replacement, expected=1, flags=0):
    """Fail on missing, duplicate or unchanged matches, even with Python assertions disabled."""
    def apply(m):
        new = replacement(m) if callable(replacement) else m.expand(replacement)
        if new == m[0]:
            raise ValueError(f'{owner}: PSX rule left {m[0][:100]!r} unchanged')
        return new

    result, count = re.subn(pattern, apply, text, flags=flags)
    if count != expected:
        raise ValueError(f'{owner}: PSX rule expected {expected} matches, found {count} for {pattern[:120]!r}')
    return result


def contracts(text, name):
    for sites, old, new in CONTRACTS:
        for site in sites.split():
            owner, _, count = site.partition('*')
            if owner == name:
                text = checked(name, text, re.escape(old), lambda m: new, int(count or 1))
    for module, old in SHORT_ENUMS:
        if name in (module + '.cpp', module + '.h'):
            new = re.sub(r'\b[su]4 (\w+)$', r'u1 \1', old)
            text = checked(name, text, re.escape(old), lambda m: new, 2 if old.endswith('targetKind') else 1)
    return text


# The object pool and free list are shared. The console clears and updates aggregate statistics only.
EXTERNAL = ('freeObjectHead', 'freeObjectTail', 'objectArray')
DESKTOP_SIDE = """
    fUnitsBuiltByType fBuildingsBuiltByType fUnitsLostByType fBuildingsLostByType
    fUnitsKilledByTypeAndSide fBuildingsDestroyedByTypeAndSide fUnknown26890
""".split()

# Expected sizes and anchor offsets checked by the target compiler.
CHECKS = {
    'TDisplayTacticalData': (44, dict(draggingBandBox=32, radarFade=36, lowMoneyWarningLatched=40, radarOnline=41)),
    'TModelOrderData': (108, dict(indexCount=12, type=23, side=24, indices=26)),
    'TMainOrderState': (56, dict(colourId=49, handicap=50, nextOrderIDToProcess=24)),
    'TGameMapCell': (8, dict(flags=0, tileIndex=4, shroudIndex=6)),
    'TUnit': (112, dict(x=0, facing=20, speed=36, flags=40, state=44, health=48, routeX=62, type=86, aiGroup=95, selectedGroup=108)),
    'TBuilding': (80, dict(barrelFacing=21, health=36, state=46, type=47, enemySide=55)),
    'TBullet': (60, dict(x=36, animationFrame=56)),
    'TObject': (132, dict(next=112, index=128, recordKind=130)),
    'TSideDelivery': (56, dict(tick=0, unitTypes=6, type=51, deployAction=52, dispatched=53, status=54)),
    'TSideBuildJob': (16, dict(itemType=8)),
    'TSideQueueEntry': (16, dict(unitIndex=4, status=13)),
    'TSide': (0xcac, dict(queue=0x2f0, unitHead=0x4f0, spiceReal=0x51c, powerPercent=0x814, primaryConyard=0xb5c, sideId=0xb7c)),
    'CEnemyAI': (0x1a84, dict(fGroups=0x6a4, fSpeedWeight=0xc40, fMaxBaseStrength=0x1990, fSide=0x19ea, fUseMaxBaseStrength=0x1a6c)),
}


def adapt(header, seen, filename):
    """Reorder member declarations without changing any function body."""
    for record in RECORDS.get(filename, ()):
        order = ORDER[record]
        matches = list(re.finditer(r'^(?:struct|class) ' + record + r'\s*\{\s*(?:public:\s*)?(.*?)^\};', header, re.M | re.S))
        if len(matches) != 1:
            raise ValueError(f'{filename}: expected one {record} definition, found {len(matches)}')
        match = matches[0]
        seen.add(record)
        block = match[1]
        declarations, methods = block, ''
        if record == 'TSide':
            at = block.index('\tvoid Init(')
            declarations, methods = block[:at], block[at:]
        if record == 'CEnemyAI':
            declarations, methods = block.split('public:', 1)
        declarations = re.sub(r'//[^\n]*|^\s*#.*$', '', declarations, flags=re.M)
        fields = {}
        for decl in re.findall(r'union\s*\{[^}]+\};|[^;{}]+;', declarations):
            decl = decl.strip()
            key = re.search(r'(\w+)\s*(?:\[[^;]+)?;', decl)[1]
            if key in fields:
                raise ValueError(f'{filename}: duplicate member {record}.{key}')
            fields[key] = decl

        def take(key):
            if key not in fields:
                raise ValueError(f'{filename}: PSX layout expected member {record}.{key}')
            return fields.pop(key)

        result = []
        for field in order.split():
            if field == '_gap2':
                result.append('unsigned char gap1A6D[2];')
                continue
            name = re.match(r'\w+', field)[0]
            decl = take(name)
            if ':' in field:
                kind = {'u8': 'unsigned char', 'i16': 'short'}[field.split(':')[1]]
                decl = kind + ' ' + name + ';'
            if '[' in field:
                decl = decl[:decl.index(name)] + field + ';'
            result.append(decl)
        if record == 'TDisplayTacticalData':
            result.extend('static ' + take(key) for key in ('bandBoxStartX', 'bandBoxStartY', 'viewportPresets'))
        if record == 'TSide':
            # Init at 0x800446b4 iterates over 1,200 shared slots of 132 bytes.
            result.extend('static ' + take(key) for key in EXTERNAL)
            for key in DESKTOP_SIDE:
                take(key)
        if record == 'TModelOrderData':
            result[-1] = checked(record, result[-1], r'chatText\[kOrderChatBytes\]', 'chatText[80]')
            result.extend('static ' + take(key) for key in ('sequence', 'packetType', 'senderID'))
        if record == 'TMainOrderState':
            result.append('static ' + take('playerID'))
        if set(fields) != {'TBullet': {'unknown0038'}, 'CEnemyAI': {'fUnknown1D24'}}.get(record, set()):
            raise ValueError((record, fields))
        header = header[:match.start(1)] + '\n'.join(result) + '\n' + methods + header[match.end(1):]
        size, offsets = CHECKS[record]
        header += f'\ntypedef char size_{record}[sizeof({record}) == {size} ? 1 : -1];\n'
        for key, offset in offsets.items():
            header += f'typedef char offset_{record}_{key}[offsetof({record}, {key}) == {offset} ? 1 : -1];\n'
    if filename in LIMITS:
        key, limit = LIMITS[filename]
        header = checked(filename, header, rf'^#define {key} \d+$', f'#define {key} {limit}', flags=re.M)
    return contracts(header, filename)
