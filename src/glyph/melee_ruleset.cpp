// Ported from src/modes/MeleeLimits.cpp of CarVac's HayBox, GPL-3.0: https://github.com/CarVac/HayBox

#include "glyph/melee_ruleset.h"

#include <algorithm>
#include <stdlib.h>

namespace glyph
{
namespace
{

// Times are in units of 4 us, and most of them deliberately wrap at 16 bits.
constexpr int kSample = 125;
constexpr int kMs = 250;
constexpr int kFrame = 4167, kHalfFrame = 2083;

constexpr uint8_t kSlowTravelMs = 88;
constexpr uint8_t kCenter = 128;
constexpr int kDeadzone = 22;
constexpr int kDash = 64;
constexpr int kSdi = 56, kSdiRadius2 = 3136;
constexpr int kTapJump = 53;

enum Zone : uint8_t { ZoneUp = 1, ZoneDown = 2, ZoneLeft = 4, ZoneRight = 8, ZoneAll = 15 };

// What findSdi() returns, together with the Zone of the cardinal to keep
enum Sdi : uint8_t { SdiQuarterCircle = 0x10, SdiTapCardinal = 0x20, SdiTapDiagonal = 0x40, SdiTapBoth = 0x80 };

constexpr uint64_t bit(Function function) { return uint64_t{1} << static_cast<uint8_t>(function); }

constexpr uint64_t kShield = bit(Function::L2) | bit(Function::R2);
// Apart from L and R, the buttons that can move the stick
constexpr uint64_t kAiming = bit(Function::LeftStickUp) | bit(Function::LeftStickDown) | bit(Function::LeftStickLeft) |
    bit(Function::LeftStickRight) | bit(Function::CStickUp) | bit(Function::CStickDown) | bit(Function::CStickLeft) |
    bit(Function::CStickRight) | bit(Function::B2) | bit(Function::ModX) | bit(Function::ModY) |
    bit(Function::LightShield) | bit(Function::MidShield);

uint16_t elapsed(uint16_t from, uint16_t to) { return static_cast<uint16_t>((to - from) * kSample); }

int directions(uint8_t zone)
{
    return (zone & 1) + (zone >> 1 & 1) + (zone >> 2 & 1) + (zone >> 3 & 1);
}

uint8_t sdiZone(int x, int y)
{
    const uint8_t vertical = y > 0 ? ZoneUp : ZoneDown, horizontal = x > 0 ? ZoneRight : ZoneLeft;
    if (abs(x) <= kDeadzone)
        return abs(y) > kSdi ? vertical : 0;
    if (abs(y) > kDeadzone && x * x + y * y >= kSdiRadius2)
        return vertical | horizontal;
    return abs(x) >= kSdi ? horizontal : 0;
}

uint8_t travelMs(int x, int y)
{
    const int radius2 = x * x + y * y;
    const bool easy = x == 0 || y == 0 || abs(abs(x) - abs(y)) <= 6; // held against the rim by the gate
    if (radius2 < 6185 || !easy)
        return 12;
    return radius2 >= 8979 ? 8 : radius2 >= 6858 ? 7 : 6;
}

} // namespace

MeleeRuleset::MeleeRuleset() : rules(builtInProfile(0)) {}

Output MeleeRuleset::step(const GlyphProfile& profile, uint64_t pressed, uint64_t nowUs)
{
    if (nowUs >= nextSampleUs) {
        nextSampleUs += kSampleUs;
        if (nextSampleUs <= nowUs) // too late to catch up: time stands still meanwhile, as in that release
            nextSampleUs = nowUs + kSampleUs;
        before = limiter;
    } else if (pressed != sampled) {
        limiter = before;
    } else {
        return output;
    }

    sampled = pressed;
    rules.buttons = profile.buttons;
    rules.wavedash = profile.wavedash;
    output = limiter.sample(rules, pressed);
    return output;
}

Output MeleeLimiter::sample(const GlyphProfile& rules, uint64_t pressed)
{
    Output output = resolver.resolve(rules, pressed);

    const Position raw = {static_cast<uint8_t>(kCenter + output.leftX), static_cast<uint8_t>(kCenter + output.leftY)};
    const Position stick = limit(raw, activeFunctions(rules, pressed));
    output.leftX = static_cast<int8_t>(stick.x - kCenter);
    output.leftY = static_cast<int8_t>(stick.y - kCenter);
    return output;
}

// One pass. The order matters: each part sees what the ones before it left.
MeleeLimiter::Position MeleeLimiter::limit(Position raw, uint64_t held)
{
    now++;
    if (!started) {
        started = true;
        previousHeld = held;
        lastRaw = raw;
    }

    limitAirdodge(raw, held);
    previousHeld = held;

    const uint8_t sdi = findSdi();
    if ((sdi & SdiQuarterCircle) && (sdi & SdiTapBoth)) // circling around a diagonal
        sdiSlowdown = 4 * 16 * kMs;
    sdiSlowdown = sdiSlowdown > kSample ? sdiSlowdown - kSample : 0;
    if ((sdi & SdiTapCardinal) || sdiSlowdown > 0)
        travel.ms = std::max(travel.ms, kSlowTravelMs);

    Position stick = travelled();
    limitPivot(stick, findPivot(stick.x));
    limitCrouchUptilt(stick);
    lockSdi(stick, sdi);

    const uint8_t zone = sdiZone(raw.x - kCenter, raw.y - kCenter);
    if (sdiHistory[0].zone != zone)
        record(sdiHistory, zone, now);
    for (ZoneChange& change : sdiHistory)
        change.stale |= now - change.time > 256;

    if ((raw.x != lastRaw.x || raw.y != lastRaw.y) && !keepTravel)
        startTravel(raw, stick);
    return stick;
}

void MeleeLimiter::record(ZoneChange (&history)[kHistory], uint8_t zone, uint16_t time)
{
    for (int i = kHistory - 1; i > 0; i--)
        history[i] = history[i - 1];
    history[0] = {time, zone, false};
}

// Moves each axis that is not centered by -1, 0 or 1, with odds of 1:2:1
MeleeLimiter::Position MeleeLimiter::fuzz(Position target)
{
    if (!randomStarted) {
        randomStarted = true;
        random = now;
    }
    random = static_cast<uint16_t>(0xD9F5u * random + 1);
    uint8_t mixed = static_cast<uint8_t>(random ^ random >> 8);
    mixed ^= mixed >> 4;

    const int x = mixed & 3, y = mixed >> 2 & 3;
    if (target.x != kCenter)
        target.x += (x == 3) - (x == 0);
    if (target.y != kCenter)
        target.y += (y == 0) - (y == 3);
    return target;
}

// With L or R, a diagonal closer than 27 degrees to an axis goes to 27 degrees.
// If L or R alone moved the target, travel continues instead of starting over.
void MeleeLimiter::limitAirdodge(Position raw, uint64_t held)
{
    keepTravel = false;
    if (!(held & kShield)) {
        if ((previousHeld & kShield) && airdodgeLimited) {
            travel.to = fuzz(raw);
            airdodgeLimited = false;
        }
        return;
    }

    const int x = raw.x - kCenter, y = raw.y - kCenter;
    const int width = abs(x), height = abs(y);
    const bool shallow = x != 0 && y != 0 && (height * 157 < width * 80 || width * 157 < height * 80);
    const auto atLimit = [&](uint8_t longSide, uint8_t shortSide) {
        const uint8_t toX = width > height ? longSide : shortSide, toY = height > width ? longSide : shortSide;
        return fuzz({static_cast<uint8_t>(kCenter + (x < 0 ? -toX : toX)), static_cast<uint8_t>(kCenter + (y < 0 ? -toY : toY))});
    };

    if (travel.requested.x != raw.x || travel.requested.y != raw.y) {
        airdodgeLimited = shallow;
        if (shallow) {
            travel.to = x * x + y * y > 75 * 75 ? atLimit(70, 36) : atLimit(51, 26);
            travel.requested = raw;
        } else if (!(previousHeld & kShield) && !((previousHeld ^ held) & kAiming)) {
            travel.to = fuzz(raw);
            travel.requested = raw;
            keepTravel = true;
        }
    }
    if (shallow && !airdodgeLimited) {
        travel.to = atLimit(51, 26);
        airdodgeLimited = true;
    }
}

// Looks for inputs that would give more than one SDI in the last five zones
uint8_t MeleeLimiter::findSdi() const
{
    const auto& last = sdiHistory;
    // Unlike elapsed() this does not wrap
    const auto between = [&](int older, int newer) { return (last[newer].time - last[older].time) * kSample; };
    uint8_t found = 0;

    // Back and forth between two zones, more than once in 5.5 frames
    if (last[0].zone != last[1].zone && last[0].zone == last[2].zone && last[1].zone == last[3].zone && !last[2].stale) {
        const uint16_t age = elapsed(last[2].time, now);
        if (age < 34000 && age > 6 * kMs && elapsed(last[2].time, last[0].time) < 22000)
            found |= last[0].zone == 0 || last[1].zone == 0 ? SdiTapCardinal : SdiTapDiagonal;
    }

    // Center, a cardinal and the same diagonal twice, within 8 frames
    int centers = 0, cardinals = 0, diagonals = 0;
    uint8_t common = ZoneAll;
    for (const ZoneChange& change : last) {
        const int count = directions(change.zone);
        centers += count == 0;
        cardinals += count == 1;
        diagonals += count >= 2;
        if (count >= 2)
            common &= change.zone;
    }
    if (directions(common) == 2 && centers > 0 && cardinals > 0 && diagonals > 1 && !last[4].stale &&
        between(4, 0) < 32000 && between(1, 0) > 2 * kMs)
        found |= SdiTapBoth;

    // From the center through a cardinal to the two diagonals beside it, within 5.5 frames
    centers = cardinals = diagonals = 0;
    common = ZoneAll;
    for (const ZoneChange& change : last) {
        const int count = directions(change.zone);
        if (count == 0) {
            centers++;
            break;
        }
        cardinals += count == 1;
        diagonals += count >= 2;
        common &= change.zone;
    }
    if (directions(common) == 1 && centers > 0 && cardinals > 0 && diagonals > 1 && !last[3].stale && between(3, 0) < 22000)
        found |= SdiQuarterCircle;

    // Leaving a diagonal and returning to it
    if (found == 0 && last[0].zone == last[2].zone && directions(last[0].zone) == 2 && !last[2].stale && between(2, 0) < 22000)
        found |= SdiQuarterCircle | SdiTapBoth;

    // The cardinal pressed before the newest diagonal
    bool afterDiagonal = false;
    for (const ZoneChange& change : last) {
        const int count = directions(change.zone);
        if (count == 2)
            afterDiagonal = true;
        if (count == 1 && afterDiagonal)
            return found | change.zone;
    }
    return found;
}

// Where the stick is on its way to the target
MeleeLimiter::Position MeleeLimiter::travelled()
{
    const uint16_t time = elapsed(travel.start, now);
    if (time > travel.ms * kMs)
        travel.done = true;
    if (travel.done)
        return travel.to;
    const int part = std::min(256, time / travel.ms);
    return {static_cast<uint8_t>(travel.from.x + (travel.to.x - travel.from.x) * part / 256),
        static_cast<uint8_t>(travel.from.y + (travel.to.y - travel.from.y) * part / 256)};
}

// Crossing from one dash side to the other and staying there for 0.5 to 1.5
// frames is probably an empty pivot. It counts for 8 frames.
MeleeLimiter::Pivot MeleeLimiter::findPivot(uint8_t x)
{
    const uint8_t zone = x <= kCenter - kDash ? ZoneLeft : x >= kCenter + kDash ? ZoneRight : 0;
    auto& last = pivotHistory;
    if (last[0].zone != zone)
        record(last, zone, now);
    for (ZoneChange& change : last)
        change.stale |= (now - change.time) * (kSample / 2) > 15 * 16 * kMs / 2; // 15 frames

    const uint16_t length = elapsed(last[1].time, last[0].time);
    if (last[0].zone != 0 || length < kHalfFrame || length > kFrame + kHalfFrame || elapsed(last[0].time, now) > 8 * 16 * kMs ||
        last[0].stale || last[1].stale || last[2].stale || last[3].stale)
        return Pivot::None;
    const auto cameFrom = [&](uint8_t side) { return last[2].zone == side || last[3].zone == side; };
    if (last[1].zone == ZoneLeft && cameFrom(ZoneRight))
        return Pivot::RightToLeft;
    if (last[1].zone == ZoneRight && cameFrom(ZoneLeft))
        return Pivot::LeftToRight;
    return Pivot::None;
}

// After a pivot, tilts go to the rim. Up becomes a tap jump, or a forward tilt
// once the stick has been up too long for that.
void MeleeLimiter::limitPivot(Position& stick, Pivot pivot)
{
    samplesUp = stick.y > kCenter + kDeadzone ? std::min(samplesUp + 1, 254) : 0;

    const bool up = travel.to.y > kCenter + kDeadzone, down = travel.to.y < kCenter - kDeadzone;
    if (pivot == Pivot::None || !(up || down))
        return;

    const int x = stick.x - kCenter, y = stick.y - kCenter;
    const int longest = std::max(abs(x), abs(y));
    if (up && abs(x) > abs(y)) {
        stick = {static_cast<uint8_t>(kCenter + (x >= 0 ? 127 : -127)), kCenter + 127};
    } else if (longest > 0) {
        const int doubled = 2 * 127 / longest; // in halves, to stay close to the angle
        stick = {static_cast<uint8_t>(kCenter + x * doubled / 2), static_cast<uint8_t>(kCenter + y * doubled / 2)};
    }
    if (up && samplesUp * kSample > 4 * 16 * kMs)
        stick = {static_cast<uint8_t>(pivot == Pivot::LeftToRight ? kCenter + 56 : kCenter - 56), kCenter + 56};
}

// Up-tilt within 3 frames of a crouch becomes a tap jump for 2 frames
void MeleeLimiter::limitCrouchUptilt(Position& stick)
{
    samplesSinceCrouch = stick.y < kCenter - 50 ? 0 : std::min(samplesSinceCrouch + 1, 100);
    samplesSinceJump = std::min(samplesSinceJump + 1, 100);

    if (!forcingJump && samplesSinceCrouch * kSample < 3 * 16 * kMs && stick.y > kCenter + kDeadzone &&
        stick.y < kCenter + kTapJump && abs(stick.x - kCenter) < 44) {
        forcingJump = true;
        samplesSinceJump = 0;
    }
    forcingJump = forcingJump && samplesSinceJump * kSample < 2 * 16 * kMs;
    if (forcingJump) {
        stick.y = 255;
        samplesSinceCrouch = 100;
    }
}

// Keeps only the cardinal while SDI that uses a diagonal is found
void MeleeLimiter::lockSdi(Position& stick, uint8_t sdi)
{
    if (sdi & (SdiTapDiagonal | SdiTapBoth | SdiQuarterCircle)) {
        if (sdi & (ZoneLeft | ZoneRight)) {
            stick.y = travel.to.y = kCenter;
            sdiLocked = true;
        } else if (sdi & (ZoneUp | ZoneDown)) {
            stick.x = travel.to.x = kCenter;
            sdiLocked = true;
        }
    } else if (sdiLocked) {
        travel.to = travel.requested;
        if (stick.x == kCenter && stick.y == kCenter)
            sdiLocked = false;
    }
}

void MeleeLimiter::startTravel(Position raw, Position stick)
{
    lastRaw = raw;
    travel.done = false;
    travel.start = now;
    travel.requested = raw;
    travel.to = fuzz(raw);
    travel.from = stick;
    // Already there: begin with the fuzzing applied
    if (stick.x == raw.x)
        travel.from.x = travel.to.x;
    if (stick.y == raw.y)
        travel.from.y = travel.to.y;
    travel.ms = travelMs(raw.x - kCenter, raw.y - kCenter);
}

} // namespace glyph
